#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>

#include "diagnostics.h"
#include "obj_loader.h"
#include "renderer.h"
#include "resource.h"

#include <memory>
#include <string>

class AppWindow {
private:
    static constexpr wchar_t kClassName[] = L"RGR_3DViewer_WindowClass";

    HINSTANCE hInst = nullptr;
    HWND hWnd = nullptr;

    Scene scene;
    Renderer3D renderer;

    UINT activeShapeId = ID_SHAPE_CUBE;
    UINT activeColorId = ID_COLOR_BLUE;

    bool draggingLeft = false;
    bool draggingRight = false;
    POINT lastMouse = { 0, 0 };

    void Redraw() const {
        if (hWnd) {
            InvalidateRect(hWnd, nullptr, FALSE);
        }
    }

    void ToggleAutoRotate() {
        bool next = !scene.GetAutoRotate();
        scene.SetAutoRotate(next);
        if (next) {
            SetTimer(hWnd, IDT_AUTOROTATE, 16, nullptr);
        } else {
            KillTimer(hWnd, IDT_AUTOROTATE);
        }
        Redraw();
    }

    void OpenObjDialog() {
        wchar_t fileBuf[MAX_PATH] = {};
        OPENFILENAMEW ofn = {};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hWnd;
        ofn.lpstrFilter = L"Wavefront OBJ (*.obj)\0*.obj\0Усі файли (*.*)\0*.*\0";
        ofn.lpstrFile = fileBuf;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

        if (!GetOpenFileNameW(&ofn)) return;

        std::wstring err;
        auto loaded = ObjLoader::LoadFromFile(fileBuf, err);
        if (!loaded) {
            MessageBoxW(hWnd, err.c_str(), L"Помилка завантаження OBJ", MB_OK | MB_ICONERROR);
            return;
        }

        scene.SetMesh(std::move(loaded));
        activeShapeId = 0;
        Redraw();
    }

    void SaveObjDialog() {
        const Mesh3D* mesh = scene.GetMesh();
        if (!mesh) return;

        wchar_t fileBuf[MAX_PATH] = L"model.obj";
        OPENFILENAMEW ofn = {};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hWnd;
        ofn.lpstrFilter = L"Wavefront OBJ (*.obj)\0*.obj\0Усі файли (*.*)\0*.*\0";
        ofn.lpstrFile = fileBuf;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrDefExt = L"obj";
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

        if (!GetSaveFileNameW(&ofn)) return;

        std::wstring err;
        if (!ObjLoader::SaveToFile(*mesh, fileBuf, err)) {
            MessageBoxW(hWnd, err.c_str(), L"Помилка збереження OBJ", MB_OK | MB_ICONERROR);
            return;
        }
        MessageBoxW(hWnd, L"Модель успішно збережено у формат Wavefront (.obj).",
                    L"Збереження", MB_OK | MB_ICONINFORMATION);
    }

    void UpdateMenuChecks() const {
        HMENU hMenu = GetMenu(hWnd);
        if (!hMenu) return;

        auto setCheck = [hMenu](UINT id, bool checked) {
            CheckMenuItem(hMenu, id, MF_BYCOMMAND | (checked ? MF_CHECKED : MF_UNCHECKED));
        };

        // Фігури
        setCheck(ID_SHAPE_CUBE,       activeShapeId == ID_SHAPE_CUBE);
        setCheck(ID_SHAPE_PYRAMID,    activeShapeId == ID_SHAPE_PYRAMID);
        setCheck(ID_SHAPE_OCTAHEDRON, activeShapeId == ID_SHAPE_OCTAHEDRON);
        setCheck(ID_SHAPE_SPHERE,     activeShapeId == ID_SHAPE_SPHERE);
        setCheck(ID_SHAPE_TORUS,      activeShapeId == ID_SHAPE_TORUS);

        // Режими відображення
        RenderMode mode = scene.GetRenderMode();
        setCheck(ID_VIEW_WIREFRAME,  mode == RenderMode::Wireframe);
        setCheck(ID_VIEW_SOLID,      mode == RenderMode::Solid);
        setCheck(ID_VIEW_SOLID_WIRE, mode == RenderMode::SolidWireframe);
        setCheck(ID_VIEW_AXES,       scene.GetShowAxes());
        setCheck(ID_VIEW_GRID,       scene.GetShowGrid());
        setCheck(ID_VIEW_BACKFACE,   scene.GetBackfaceCulling());
        setCheck(ID_VIEW_AUTOROTATE, scene.GetAutoRotate());

        // Проєкція
        ProjectionMode proj = scene.GetCamera().GetProjection();
        setCheck(ID_PROJ_PERSPECTIVE,  proj == ProjectionMode::Perspective);
        setCheck(ID_PROJ_ORTHOGRAPHIC, proj == ProjectionMode::Orthographic);

        // Колір
        setCheck(ID_COLOR_BLUE,   activeColorId == ID_COLOR_BLUE);
        setCheck(ID_COLOR_ORANGE, activeColorId == ID_COLOR_ORANGE);
        setCheck(ID_COLOR_GREEN,  activeColorId == ID_COLOR_GREEN);
        setCheck(ID_COLOR_STEEL,  activeColorId == ID_COLOR_STEEL);
    }

    void OnCommand(UINT cmdId) {
        switch (cmdId) {
            case ID_FILE_OPEN_OBJ:
                OpenObjDialog();
                break;
            case ID_FILE_SAVE_OBJ:
                SaveObjDialog();
                break;
            case ID_FILE_EXIT:
                DestroyWindow(hWnd);
                break;

            case ID_SHAPE_CUBE:
                scene.SetMesh(std::make_unique<CubeMesh>(2.0));
                activeShapeId = ID_SHAPE_CUBE;
                Redraw();
                break;
            case ID_SHAPE_PYRAMID:
                scene.SetMesh(std::make_unique<PyramidMesh>(2.2, 2.0));
                activeShapeId = ID_SHAPE_PYRAMID;
                Redraw();
                break;
            case ID_SHAPE_OCTAHEDRON:
                scene.SetMesh(std::make_unique<OctahedronMesh>(1.6));
                activeShapeId = ID_SHAPE_OCTAHEDRON;
                Redraw();
                break;
            case ID_SHAPE_SPHERE:
                scene.SetMesh(std::make_unique<SphereMesh>(1.45, 16, 24));
                activeShapeId = ID_SHAPE_SPHERE;
                Redraw();
                break;
            case ID_SHAPE_TORUS:
                scene.SetMesh(std::make_unique<TorusMesh>(1.25, 0.45, 28, 16));
                activeShapeId = ID_SHAPE_TORUS;
                Redraw();
                break;

            case ID_VIEW_WIREFRAME:
                scene.SetRenderMode(RenderMode::Wireframe);
                Redraw();
                break;
            case ID_VIEW_SOLID:
                scene.SetRenderMode(RenderMode::Solid);
                Redraw();
                break;
            case ID_VIEW_SOLID_WIRE:
                scene.SetRenderMode(RenderMode::SolidWireframe);
                Redraw();
                break;
            case ID_VIEW_AXES:
                scene.SetShowAxes(!scene.GetShowAxes());
                Redraw();
                break;
            case ID_VIEW_GRID:
                scene.SetShowGrid(!scene.GetShowGrid());
                Redraw();
                break;
            case ID_VIEW_BACKFACE:
                scene.SetBackfaceCulling(!scene.GetBackfaceCulling());
                Redraw();
                break;
            case ID_VIEW_AUTOROTATE:
                ToggleAutoRotate();
                break;
            case ID_VIEW_RESET_CAMERA:
                scene.GetCamera().Reset();
                scene.ResetModelRotation();
                Redraw();
                break;

            case ID_PROJ_PERSPECTIVE:
                scene.GetCamera().SetProjection(ProjectionMode::Perspective);
                Redraw();
                break;
            case ID_PROJ_ORTHOGRAPHIC:
                scene.GetCamera().SetProjection(ProjectionMode::Orthographic);
                Redraw();
                break;

            case ID_COLOR_BLUE:
                scene.SetBaseColor({ 70, 145, 235 });
                activeColorId = ID_COLOR_BLUE;
                Redraw();
                break;
            case ID_COLOR_ORANGE:
                scene.SetBaseColor({ 235, 145, 55 });
                activeColorId = ID_COLOR_ORANGE;
                Redraw();
                break;
            case ID_COLOR_GREEN:
                scene.SetBaseColor({ 65, 190, 130 });
                activeColorId = ID_COLOR_GREEN;
                Redraw();
                break;
            case ID_COLOR_STEEL:
                scene.SetBaseColor({ 155, 175, 200 });
                activeColorId = ID_COLOR_STEEL;
                Redraw();
                break;

            case ID_TESTS_RUN: {
                TestSummary summary = EngineTests::RunAll();
                UINT icon = (summary.passed == summary.total) ? MB_ICONINFORMATION : MB_ICONWARNING;
                MessageBoxW(hWnd, summary.report.c_str(), L"Автотести 3D-рушія", MB_OK | icon);
                break;
            }
            case ID_HELP_CONTROLS:
                MessageBoxW(
                    hWnd,
                    L"Керування мишею:\n"
                    L"• Ліва кнопка + рух — обертання камери навколо фігури\n"
                    L"• Права кнопка + рух — зсув (панорамування) сцени\n"
                    L"• Коліщатко миші — наближення / віддалення\n\n"
                    L"Гарячі клавіші:\n"
                    L"• 1..5 — швидкий вибір фігури (Куб, Піраміда, Октаедр, Сфера, Тор)\n"
                    L"• W / S / E — режими Каркас / Заповнений / Грані + ребра\n"
                    L"• P — перемикання Перспективної та Ортогональної проєкцій\n"
                    L"• Стрілки — обертання камери з клавіатури\n"
                    L"• Space — увімкнути / зупинити автообертання\n"
                    L"• R — скинути камеру у початкове положення",
                    L"Керування", MB_OK | MB_ICONINFORMATION);
                break;
            case ID_HELP_ABOUT:
                MessageBoxW(
                    hWnd,
                    L"Розрахунково-графічна робота з ООП (Варіант 15)\n"
                    L"Тема: Програма для показу тривимірної графіки\n\n"
                    L"Виконав: студент групи ІМ-55 Матвіїв Р. С.\n"
                    L"Стек: C++17, Win32 API (GDI + подвійна буферизація)\n"
                    L"Реалізовано: афінні матриці 4x4, орбітальна камера,\n"
                    L"алгоритм художника, Back-Face Culling, Flat Shading,\n"
                    L"імпорт/експорт Wavefront (.obj) та автотести.",
                    L"Про програму", MB_OK | MB_ICONINFORMATION);
                break;
            default:
                break;
        }
    }

    void OnKeyDown(WPARAM vk) {
        switch (vk) {
            case '1': OnCommand(ID_SHAPE_CUBE); break;
            case '2': OnCommand(ID_SHAPE_PYRAMID); break;
            case '3': OnCommand(ID_SHAPE_OCTAHEDRON); break;
            case '4': OnCommand(ID_SHAPE_SPHERE); break;
            case '5': OnCommand(ID_SHAPE_TORUS); break;
            case 'W': OnCommand(ID_VIEW_WIREFRAME); break;
            case 'S': OnCommand(ID_VIEW_SOLID); break;
            case 'E': OnCommand(ID_VIEW_SOLID_WIRE); break;
            case 'P': {
                auto next = (scene.GetCamera().GetProjection() == ProjectionMode::Perspective)
                    ? ProjectionMode::Orthographic : ProjectionMode::Perspective;
                scene.GetCamera().SetProjection(next);
                Redraw();
                break;
            }
            case 'R':
                OnCommand(ID_VIEW_RESET_CAMERA);
                break;
            case VK_SPACE:
                ToggleAutoRotate();
                break;
            case VK_LEFT:
                scene.GetCamera().Orbit(-6.0, 0.0);
                Redraw();
                break;
            case VK_RIGHT:
                scene.GetCamera().Orbit(6.0, 0.0);
                Redraw();
                break;
            case VK_UP:
                scene.GetCamera().Orbit(0.0, 6.0);
                Redraw();
                break;
            case VK_DOWN:
                scene.GetCamera().Orbit(0.0, -6.0);
                Redraw();
                break;
            default:
                break;
        }
    }

    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_INITMENUPOPUP:
                UpdateMenuChecks();
                return 0;

            case WM_COMMAND:
                OnCommand(LOWORD(wParam));
                return 0;

            case WM_LBUTTONDOWN:
                draggingLeft = true;
                lastMouse = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                SetCapture(hWnd);
                return 0;

            case WM_LBUTTONUP:
                draggingLeft = false;
                if (!draggingRight) ReleaseCapture();
                return 0;

            case WM_RBUTTONDOWN:
                draggingRight = true;
                lastMouse = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                SetCapture(hWnd);
                return 0;

            case WM_RBUTTONUP:
                draggingRight = false;
                if (!draggingLeft) ReleaseCapture();
                return 0;

            case WM_MOUSEMOVE: {
                POINT cur = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                int dx = cur.x - lastMouse.x;
                int dy = cur.y - lastMouse.y;
                lastMouse = cur;

                if (draggingLeft) {
                    scene.GetCamera().Orbit(dx * 0.5, dy * 0.5);
                    Redraw();
                } else if (draggingRight) {
                    scene.GetCamera().Pan(dx, dy);
                    Redraw();
                }
                return 0;
            }

            case WM_MOUSEWHEEL: {
                int delta = GET_WHEEL_DELTA_WPARAM(wParam);
                double factor = (delta > 0) ? 0.90 : 1.11;
                scene.GetCamera().Zoom(factor);
                Redraw();
                return 0;
            }

            case WM_KEYDOWN:
                OnKeyDown(wParam);
                return 0;

            case WM_TIMER:
                if (wParam == IDT_AUTOROTATE) {
                    scene.UpdateAutoRotate(0.8);
                    Redraw();
                }
                return 0;

            case WM_ERASEBKGND:
                return 1;

            case WM_PAINT: {
                PAINTSTRUCT ps;
                HDC hdc = BeginPaint(hWnd, &ps);
                RECT rc = {};
                GetClientRect(hWnd, &rc);
                renderer.Render(hdc, rc.right - rc.left, rc.bottom - rc.top, scene);
                EndPaint(hWnd, &ps);
                return 0;
            }

            case WM_DESTROY:
                KillTimer(hWnd, IDT_AUTOROTATE);
                PostQuitMessage(0);
                return 0;

            default:
                return DefWindowProcW(hWnd, msg, wParam, lParam);
        }
    }

    static LRESULT CALLBACK StaticWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        AppWindow* self = nullptr;
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            self = static_cast<AppWindow*>(cs->lpCreateParams);
            SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            self->hWnd = hWnd;
        } else {
            self = reinterpret_cast<AppWindow*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
        }

        if (self) {
            return self->HandleMessage(msg, wParam, lParam);
        }
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }

public:
    explicit AppWindow(HINSTANCE hInstance) : hInst(hInstance) {}

    bool Create(int nCmdShow) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = StaticWndProc;
        wc.hInstance = hInst;
        wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;
        wc.lpszMenuName = MAKEINTRESOURCEW(IDR_MAINMENU);
        wc.lpszClassName = kClassName;
        wc.hIconSm = wc.hIcon;

        if (!RegisterClassExW(&wc)) return false;

        hWnd = CreateWindowExW(
            0, kClassName,
            L"РГР з ООП — 3D-графіка (Варіант 15, ІМ-55)",
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 1024, 680,
            nullptr, nullptr, hInst, this);

        if (!hWnd) return false;

        ShowWindow(hWnd, nCmdShow);
        UpdateWindow(hWnd);
        return true;
    }

    int Run() const {
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return static_cast<int>(msg.wParam);
    }
};

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    AppWindow app(hInstance);
    if (!app.Create(nCmdShow)) {
        MessageBoxW(nullptr, L"Не вдалося створити головне вікно.", L"Помилка", MB_ICONERROR);
        return 1;
    }
    return app.Run();
}