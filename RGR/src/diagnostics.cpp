#include "diagnostics.h"
#include "camera.h"
#include "math3d.h"
#include "mesh.h"
#include "obj_loader.h"
#include <cmath>
#include <filesystem>
#include <sstream>

namespace {

bool NearlyEqual(double a, double b, double eps = 1e-5) {
    return std::fabs(a - b) < eps;
}

} // namespace

TestSummary EngineTests::RunAll() {
    TestSummary res;
    std::wostringstream out;

    auto record = [&](const wchar_t* name, bool ok) {
        ++res.total;
        if (ok) ++res.passed;
        out << (ok ? L"[OK]   " : L"[FAIL] ") << name << L"\n";
    };

    // 1. Векторна алгебра (Dot, Cross, Normalized)
    {
        Vec3 x(1.0, 0.0, 0.0);
        Vec3 y(0.0, 1.0, 0.0);
        Vec3 z = Vec3::Cross(x, y);
        Vec3 n = Vec3(3.0, 4.0, 0.0).Normalized();
        bool ok = NearlyEqual(Vec3::Dot(x, y), 0.0) &&
                  NearlyEqual(z.x, 0.0) && NearlyEqual(z.y, 0.0) && NearlyEqual(z.z, 1.0) &&
                  NearlyEqual(n.Length(), 1.0);
        record(L"1. Векторна математика (Vec3: Dot, Cross, Normalized)", ok);
    }

    // 2. Афінні перетворення (поворот на 90° навколо Y + перенос)
    {
        Mat4 rotY = Mat4::RotationY(DegToRad(90.0));
        Vec3 p = rotY.TransformPoint({ 1.0, 0.0, 0.0 });
        Mat4 tr = Mat4::Translation(2.0, -3.0, 5.0);
        Vec3 q = tr.TransformPoint(p);
        bool ok = NearlyEqual(p.x, 0.0) && NearlyEqual(p.y, 0.0) && NearlyEqual(p.z, -1.0) &&
                  NearlyEqual(q.x, 2.0) && NearlyEqual(q.y, -3.0) && NearlyEqual(q.z, 4.0);
        record(L"2. Матриці перетворень (Mat4: RotationY, Translation)", ok);
    }

    // 3. Камера та проєкції (Перспективна й Ортогональна)
    {
        Camera cam;
        cam.Reset();
        Vec3 originView = cam.GetViewMatrix().TransformPoint({ 0.0, 0.0, 0.0 });
        ScreenPoint spPersp = cam.Project(originView, 800, 600);
        cam.SetProjection(ProjectionMode::Orthographic);
        ScreenPoint spOrtho = cam.Project(originView, 800, 600);
        bool ok = spPersp.visible && spOrtho.visible &&
                  NearlyEqual(spPersp.x, 400.0, 0.5) && NearlyEqual(spPersp.y, 300.0, 0.5) &&
                  NearlyEqual(spOrtho.x, 400.0, 0.5) && NearlyEqual(spOrtho.y, 300.0, 0.5);
        record(L"3. Камера та проєкція центру сцени (Perspective / Ortho)", ok);
    }

    // 4. Поліморфізм генераторів 3D-фігур
    {
        CubeMesh cube;
        PyramidMesh pyr;
        OctahedronMesh oct;
        SphereMesh sph;
        TorusMesh tor;
        bool ok = (cube.GetVertices().size() == 8 && cube.GetFaces().size() == 12) &&
                  (pyr.GetVertices().size() == 5 && pyr.GetFaces().size() == 6) &&
                  (oct.GetVertices().size() == 6 && oct.GetFaces().size() == 8) &&
                  (!sph.GetFaces().empty() && !tor.GetFaces().empty());
        record(L"4. Ієрархія Mesh3D (Куб, Піраміда, Октаедр, Сфера, Тор)", ok);
    }

    // 5. Зовнішня орієнтація нормалей граней (коректність Back-Face Culling)
    {
        CubeMesh cube(2.0);
        const auto& v = cube.GetVertices();
        bool allOutward = true;
        for (const auto& f : cube.GetFaces()) {
            Vec3 a = v[static_cast<size_t>(f.i0)];
            Vec3 b = v[static_cast<size_t>(f.i1)];
            Vec3 c = v[static_cast<size_t>(f.i2)];
            Vec3 normal = Vec3::Cross(b - a, c - a);
            Vec3 centroid = (a + b + c) / 3.0;
            if (Vec3::Dot(normal, centroid) <= 0.0) {
                allOutward = false;
                break;
            }
        }
        record(L"5. Орієнтація нормалей для Back-Face Culling", allOutward);
    }

    // 6. Експорт та повторне завантаження формату Wavefront (.obj)
    {
        OctahedronMesh oct(1.5);
        std::filesystem::path tmpPath = std::filesystem::temp_directory_path() / L"rgr3d_selftest.obj";
        std::wstring err;
        bool saved = ObjLoader::SaveToFile(oct, tmpPath.wstring(), err);
        auto loaded = saved ? ObjLoader::LoadFromFile(tmpPath.wstring(), err) : nullptr;
        std::error_code ec;
        std::filesystem::remove(tmpPath, ec);
        bool ok = saved && loaded &&
                  loaded->GetVertices().size() == oct.GetVertices().size() &&
                  loaded->GetFaces().size() == oct.GetFaces().size();
        record(L"6. Збереження та завантаження 3D-моделі (.obj round-trip)", ok);
    }

    out << L"\nПідсумок: пройдено " << res.passed << L" з " << res.total << L" тестів.";
    res.report = out.str();
    return res;
}