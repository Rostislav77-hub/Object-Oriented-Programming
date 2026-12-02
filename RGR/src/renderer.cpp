#include "renderer.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct DrawTriangle {
    POINT pts[3];
    double avgDepth;
    COLORREF fillColor;
};

COLORREF ScaleColor(ColorRGB base, double factor) {
    int r = std::clamp(static_cast<int>(std::lround(base.r * factor)), 0, 255);
    int g = std::clamp(static_cast<int>(std::lround(base.g * factor)), 0, 255);
    int b = std::clamp(static_cast<int>(std::lround(base.b * factor)), 0, 255);
    return RGB(r, g, b);
}

} // namespace

void Renderer3D::DrawSegment3D(HDC hdc, const Camera& cam, const Mat4& view,
                               const Vec3& a, const Vec3& b, int w, int h) {
    Vec3 va = view.TransformPoint(a);
    Vec3 vb = view.TransformPoint(b);
    ScreenPoint sa = cam.Project(va, w, h);
    ScreenPoint sb = cam.Project(vb, w, h);
    if (!sa.visible || !sb.visible) return;

    MoveToEx(hdc, static_cast<int>(std::lround(sa.x)), static_cast<int>(std::lround(sa.y)), nullptr);
    LineTo(hdc, static_cast<int>(std::lround(sb.x)), static_cast<int>(std::lround(sb.y)));
}

void Renderer3D::DrawGrid(HDC hdc, int w, int h, const Camera& cam, const Mat4& view) const {
    HPEN hGridPen = CreatePen(PS_SOLID, 1, RGB(42, 48, 60));
    HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hGridPen));

    const double y = -1.4;
    const int halfCount = 4;
    const double step = 0.75;
    const double limit = halfCount * step;

    for (int i = -halfCount; i <= halfCount; ++i) {
        double p = i * step;
        DrawSegment3D(hdc, cam, view, { -limit, y, p }, { limit, y, p }, w, h);
        DrawSegment3D(hdc, cam, view, { p, y, -limit }, { p, y, limit }, w, h);
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hGridPen);
}

void Renderer3D::DrawAxes(HDC hdc, int w, int h, const Camera& cam, const Mat4& view) const {
    struct AxisInfo {
        Vec3 dir;
        COLORREF color;
        const wchar_t* label;
    };

    const AxisInfo axes[3] = {
        { { 2.3, 0.0, 0.0 }, RGB(230, 75, 75),  L"X" },
        { { 0.0, 2.3, 0.0 }, RGB(75, 210, 115), L"Y" },
        { { 0.0, 0.0, 2.3 }, RGB(85, 160, 245), L"Z" }
    };

    HFONT hFont = CreateFontW(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HFONT hOldFont = static_cast<HFONT>(SelectObject(hdc, hFont));
    SetBkMode(hdc, TRANSPARENT);

    for (const auto& ax : axes) {
        HPEN hPen = CreatePen(PS_SOLID, 2, ax.color);
        HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hPen));
        DrawSegment3D(hdc, cam, view, { 0.0, 0.0, 0.0 }, ax.dir, w, h);
        SelectObject(hdc, hOldPen);
        DeleteObject(hPen);

        ScreenPoint tip = cam.Project(view.TransformPoint(ax.dir * 1.07), w, h);
        if (tip.visible) {
            SetTextColor(hdc, ax.color);
            TextOutW(hdc, static_cast<int>(std::lround(tip.x)) - 4,
                     static_cast<int>(std::lround(tip.y)) - 8, ax.label, 1);
        }
    }

    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

int Renderer3D::DrawMesh(HDC hdc, int w, int h, const Scene& scene, const Mat4& view) const {
    const Mesh3D* mesh = scene.GetMesh();
    if (!mesh) return 0;

    const auto& verts = mesh->GetVertices();
    const auto& faces = mesh->GetFaces();
    if (verts.empty() || faces.empty()) return 0;

    const Camera& cam = scene.GetCamera();
    Mat4 modelView = view * scene.GetModelMatrix();

    std::vector<Vec3> viewVerts(verts.size());
    std::vector<ScreenPoint> screenVerts(verts.size());
    for (size_t i = 0; i < verts.size(); ++i) {
        viewVerts[i] = modelView.TransformPoint(verts[i]);
        screenVerts[i] = cam.Project(viewVerts[i], w, h);
    }

    bool cullBack = scene.GetBackfaceCulling();
    bool isOrtho = (cam.GetProjection() == ProjectionMode::Orthographic);
    Vec3 lightDir = scene.GetLightDirView();
    ColorRGB baseColor = scene.GetBaseColor();

    std::vector<DrawTriangle> drawList;
    drawList.reserve(faces.size());

    for (const auto& f : faces) {
        const ScreenPoint& s0 = screenVerts[static_cast<size_t>(f.i0)];
        const ScreenPoint& s1 = screenVerts[static_cast<size_t>(f.i1)];
        const ScreenPoint& s2 = screenVerts[static_cast<size_t>(f.i2)];
        if (!s0.visible || !s1.visible || !s2.visible) continue;

        const Vec3& v0 = viewVerts[static_cast<size_t>(f.i0)];
        const Vec3& v1 = viewVerts[static_cast<size_t>(f.i1)];
        const Vec3& v2 = viewVerts[static_cast<size_t>(f.i2)];

        Vec3 normal = Vec3::Cross(v1 - v0, v2 - v0);
        if (normal.Length() < 1e-9) continue;

        if (cullBack) {
            double facing = isOrtho
                ? normal.z
                : Vec3::Dot(normal, -((v0 + v1 + v2) / 3.0));
            if (facing <= 0.0) continue;
        }

        Vec3 unitNormal = normal.Normalized();
        double ndotl = Vec3::Dot(unitNormal, lightDir);
        double diffuse = cullBack ? std::max(0.0, ndotl) : std::fabs(ndotl);
        double intensity = 0.22 + 0.78 * diffuse;

        DrawTriangle dt;
        dt.pts[0] = { static_cast<LONG>(std::lround(s0.x)), static_cast<LONG>(std::lround(s0.y)) };
        dt.pts[1] = { static_cast<LONG>(std::lround(s1.x)), static_cast<LONG>(std::lround(s1.y)) };
        dt.pts[2] = { static_cast<LONG>(std::lround(s2.x)), static_cast<LONG>(std::lround(s2.y)) };
        dt.avgDepth = (s0.z + s1.z + s2.z) / 3.0;
        dt.fillColor = ScaleColor(baseColor, intensity);
        drawList.push_back(dt);
    }

    // Алгоритм художника: малюємо грані від дальніх до ближніх
    std::sort(drawList.begin(), drawList.end(),
              [](const DrawTriangle& a, const DrawTriangle& b) {
                  return a.avgDepth > b.avgDepth;
              });

    RenderMode mode = scene.GetRenderMode();
    HGDIOBJ oldBrush = nullptr;
    HGDIOBJ oldPen = nullptr;

    if (mode == RenderMode::Wireframe) {
        oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
        oldPen = SelectObject(hdc, GetStockObject(DC_PEN));
        SetDCPenColor(hdc, ScaleColor(baseColor, 1.15));

        for (const auto& dt : drawList) {
            Polygon(hdc, dt.pts, 3);
        }
    } else if (mode == RenderMode::Solid) {
        oldBrush = SelectObject(hdc, GetStockObject(DC_BRUSH));
        oldPen = SelectObject(hdc, GetStockObject(DC_PEN));

        for (const auto& dt : drawList) {
            SetDCBrushColor(hdc, dt.fillColor);
            SetDCPenColor(hdc, dt.fillColor);
            Polygon(hdc, dt.pts, 3);
        }
    } else {
        oldBrush = SelectObject(hdc, GetStockObject(DC_BRUSH));
        oldPen = SelectObject(hdc, GetStockObject(DC_PEN));
        SetDCPenColor(hdc, RGB(24, 30, 42));

        for (const auto& dt : drawList) {
            SetDCBrushColor(hdc, dt.fillColor);
            Polygon(hdc, dt.pts, 3);
        }
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    return static_cast<int>(drawList.size());
}

void Renderer3D::DrawHud(HDC hdc, int w, int h, const Scene& scene, int drawnFaces) const {
    const Mesh3D* mesh = scene.GetMesh();
    const Camera& cam = scene.GetCamera();

    HFONT hFontTitle = CreateFontW(17, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HFONT hFontInfo = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

    SetBkMode(hdc, TRANSPARENT);
    HFONT hOldFont = static_cast<HFONT>(SelectObject(hdc, hFontTitle));
    SetTextColor(hdc, RGB(230, 238, 250));

    std::wstring modelTitle = L"Модель: " + (mesh ? mesh->GetName() : L"(немає)");
    TextOutW(hdc, 14, 12, modelTitle.c_str(), static_cast<int>(modelTitle.size()));

    SelectObject(hdc, hFontInfo);
    SetTextColor(hdc, RGB(175, 190, 212));

    const wchar_t* modeStr = L"Грані + ребра";
    if (scene.GetRenderMode() == RenderMode::Wireframe) modeStr = L"Каркас";
    else if (scene.GetRenderMode() == RenderMode::Solid) modeStr = L"Заповнені грані";

    const wchar_t* projStr = (cam.GetProjection() == ProjectionMode::Perspective)
        ? L"Перспективна" : L"Ортогональна";

    size_t vCount = mesh ? mesh->GetVertices().size() : 0;
    size_t fCount = mesh ? mesh->GetFaces().size() : 0;

    std::wostringstream line1;
    line1.imbue(std::locale::classic());
    line1 << L"Вершин: " << vCount
          << L"  |  Трикутників: " << drawnFaces << L" / " << fCount
          << L"  |  Режим: " << modeStr
          << L"  |  Проєкція: " << projStr;
    std::wstring s1 = line1.str();
    TextOutW(hdc, 14, 34, s1.c_str(), static_cast<int>(s1.size()));

    std::wostringstream line2;
    line2.imbue(std::locale::classic());
    line2 << std::fixed << std::setprecision(1)
          << L"Камера: Yaw=" << cam.GetYaw() << L"°  Pitch=" << cam.GetPitch()
          << L"°  Dist=" << cam.GetDistance()
          << L"  |  Culling: " << (scene.GetBackfaceCulling() ? L"ON" : L"OFF")
          << L"  |  Автообертання: " << (scene.GetAutoRotate() ? L"ON" : L"OFF");
    std::wstring s2 = line2.str();
    TextOutW(hdc, 14, 54, s2.c_str(), static_cast<int>(s2.size()));

    if (h > 110 && w > 260) {
        SetTextColor(hdc, RGB(130, 145, 168));
        std::wstring hint = L"ЛКМ: обертання  |  ПКМ: зсув  |  Коліщатко: масштаб  |  1-5: фігури  |  Space: авто  |  R: скинути";
        TextOutW(hdc, 14, h - 26, hint.c_str(), static_cast<int>(hint.size()));
    }

    SelectObject(hdc, hOldFont);
    DeleteObject(hFontTitle);
    DeleteObject(hFontInfo);
}

void Renderer3D::Render(HDC targetHdc, int width, int height, const Scene& scene) const {
    if (width <= 0 || height <= 0) return;

    // Подвійна буферизація для усунення мерехтіння
    HDC hdcMem = CreateCompatibleDC(targetHdc);
    HBITMAP hBmp = CreateCompatibleBitmap(targetHdc, width, height);
    HBITMAP hOldBmp = static_cast<HBITMAP>(SelectObject(hdcMem, hBmp));

    RECT rcFull = { 0, 0, width, height };
    HBRUSH hBgBrush = CreateSolidBrush(RGB(22, 26, 34));
    FillRect(hdcMem, &rcFull, hBgBrush);
    DeleteObject(hBgBrush);

    const Camera& cam = scene.GetCamera();
    Mat4 view = cam.GetViewMatrix();

    if (scene.GetShowGrid()) {
        DrawGrid(hdcMem, width, height, cam, view);
    }
    if (scene.GetShowAxes()) {
        DrawAxes(hdcMem, width, height, cam, view);
    }

    int drawnFaces = DrawMesh(hdcMem, width, height, scene, view);
    DrawHud(hdcMem, width, height, scene, drawnFaces);

    BitBlt(targetHdc, 0, 0, width, height, hdcMem, 0, 0, SRCCOPY);

    SelectObject(hdcMem, hOldBmp);
    DeleteObject(hBmp);
    DeleteDC(hdcMem);
}