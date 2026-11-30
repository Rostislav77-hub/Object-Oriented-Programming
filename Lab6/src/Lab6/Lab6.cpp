#include "ipc_protocol.h"
#include "resource.h"

#include <algorithm>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>

namespace {

HINSTANCE g_hInst = nullptr;
InputParams g_lastParams = { 20, -10.0, 10.0 };
std::wstring g_statusLine = L"Оберіть меню «Робота -> Ввести параметри та виконати...»";
std::wstring g_paramsLine = L"Параметри ще не задані.";

bool ParseIntStrict(const std::wstring& text, int& out) {
    std::wistringstream ss(text);
    ss.imbue(std::locale::classic());
    int val = 0;
    if (!(ss >> val)) return false;
    ss >> std::ws;
    if (!ss.eof()) return false;
    out = val;
    return true;
}

bool ParseDoubleStrict(std::wstring text, double& out) {
    std::replace(text.begin(), text.end(), L',', L'.');
    std::wistringstream ss(text);
    ss.imbue(std::locale::classic());
    double val = 0.0;
    if (!(ss >> val)) return false;
    ss >> std::ws;
    if (!ss.eof()) return false;
    out = val;
    return true;
}

std::wstring FormatDouble(double val) {
    std::wostringstream ss;
    ss.imbue(std::locale::classic());
    ss << std::fixed << std::setprecision(2) << val;
    return ss.str();
}

std::wstring GetExeDirectory() {
    wchar_t path[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring fullPath(path, len);
    size_t pos = fullPath.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"" : fullPath.substr(0, pos + 1);
}

// Знаходить вже запущене вікно або автоматично запускає процес
HWND EnsureChildProgram(const wchar_t* windowClass, const wchar_t* exeName) {
    HWND hTarget = FindWindowW(windowClass, nullptr);
    if (hTarget) {
        if (IsIconic(hTarget)) {
            ShowWindow(hTarget, SW_RESTORE);
        }
        return hTarget;
    }

    std::wstring exePath = GetExeDirectory() + exeName;
    std::wstring cmdLine = L"\"" + exePath + L"\"";

    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};

    if (!CreateProcessW(
            exePath.c_str(),
            cmdLine.data(),
            nullptr,
            nullptr,
            FALSE,
            0,
            nullptr,
            nullptr,
            &si,
            &pi)) {
        return nullptr;
    }

    WaitForInputIdle(pi.hProcess, 3000);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    for (int i = 0; i < 60; ++i) {
        hTarget = FindWindowW(windowClass, nullptr);
        if (hTarget) {
            return hTarget;
        }
        Sleep(50);
    }
    return nullptr;
}

// Автоматична розкладка трьох вікон, щоб усі результати були видимі, а Lab6 залишалася активною
void ArrangeAllWindows(HWND hLab6) {
    RECT wa = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);

    int totalW = wa.right - wa.left;
    int totalH = wa.bottom - wa.top;
    int topH   = std::min(165, totalH / 4);
    int botY   = wa.top + topH;
    int botH   = totalH - topH;
    int obj2W  = (totalW * 42) / 100;
    int obj3W  = totalW - obj2W;

    HWND hObj2 = FindWindowW(kObject2WindowClass, nullptr);
    HWND hObj3 = FindWindowW(kObject3WindowClass, nullptr);

    if (hObj2) {
        if (IsIconic(hObj2)) ShowWindow(hObj2, SW_RESTORE);
        SetWindowPos(hObj2, HWND_TOP, wa.left, botY, obj2W, botH, SWP_SHOWWINDOW | SWP_NOACTIVATE);
    }
    if (hObj3) {
        if (IsIconic(hObj3)) ShowWindow(hObj3, SW_RESTORE);
        SetWindowPos(hObj3, HWND_TOP, wa.left + obj2W, botY, obj3W, botH, SWP_SHOWWINDOW | SWP_NOACTIVATE);
    }

    SetWindowPos(hLab6, HWND_TOP, wa.left, wa.top, totalW, topH, SWP_SHOWWINDOW);
    SetForegroundWindow(hLab6);
}

void UpdateStatus(HWND hWnd, const std::wstring& status) {
    g_statusLine = status;
    InvalidateRect(hWnd, nullptr, TRUE);
}

INT_PTR CALLBACK ParamsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_INITDIALOG: {
        SetWindowLongPtrW(hDlg, GWLP_USERDATA, lParam);
        auto* params = reinterpret_cast<InputParams*>(lParam);
        if (params) {
            SetDlgItemTextW(hDlg, IDC_EDIT_N, std::to_wstring(params->n).c_str());
            SetDlgItemTextW(hDlg, IDC_EDIT_MIN, FormatDouble(params->minVal).c_str());
            SetDlgItemTextW(hDlg, IDC_EDIT_MAX, FormatDouble(params->maxVal).c_str());
        }
        return TRUE;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t bufN[64] = {}, bufMin[64] = {}, bufMax[64] = {};
            GetDlgItemTextW(hDlg, IDC_EDIT_N, bufN, 64);
            GetDlgItemTextW(hDlg, IDC_EDIT_MIN, bufMin, 64);
            GetDlgItemTextW(hDlg, IDC_EDIT_MAX, bufMax, 64);

            int n = 0;
            double minV = 0.0, maxV = 0.0;
            if (!ParseIntStrict(bufN, n) || n < 1 || n > 10000) {
                MessageBoxW(hDlg, L"Введіть коректне ціле число n у діапазоні від 1 до 10000.",
                            L"Помилка вводу", MB_OK | MB_ICONWARNING);
                return TRUE;
            }
            if (!ParseDoubleStrict(bufMin, minV) || !ParseDoubleStrict(bufMax, maxV)) {
                MessageBoxW(hDlg, L"Введіть коректні дійсні числа для Min та Max.",
                            L"Помилка вводу", MB_OK | MB_ICONWARNING);
                return TRUE;
            }
            if (minV > maxV) {
                MessageBoxW(hDlg, L"Значення Min не може бути більшим за Max.",
                            L"Помилка вводу", MB_OK | MB_ICONWARNING);
                return TRUE;
            }

            auto* params = reinterpret_cast<InputParams*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));
            if (params) {
                params->n = n;
                params->minVal = minV;
                params->maxVal = maxV;
            }
            EndDialog(hDlg, IDOK);
            return TRUE;
        }
        if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void StartWorkflow(HWND hWnd) {
    InputParams params = g_lastParams;
    if (DialogBoxParamW(g_hInst, MAKEINTRESOURCEW(IDD_PARAMS_DIALOG), hWnd,
                        ParamsDlgProc, reinterpret_cast<LPARAM>(&params)) != IDOK) {
        return;
    }

    g_lastParams = params;
    g_paramsLine = L"Поточні параметри: n = " + std::to_wstring(params.n) +
                   L",  Min = " + FormatDouble(params.minVal) +
                   L",  Max = " + FormatDouble(params.maxVal);

    UpdateStatus(hWnd, L"Крок 1/3: запуск або пошук Object2.exe та передача параметрів...");

    HWND hObj2 = EnsureChildProgram(kObject2WindowClass, L"Object2.exe");
    if (!hObj2) {
        UpdateStatus(hWnd, L"Помилка: не вдалося запустити Object2.exe.");
        MessageBoxW(hWnd, L"Не вдалося запустити Object2.exe. Переконайтеся, що файл знаходиться поруч із Lab6.exe.",
                    L"Помилка", MB_OK | MB_ICONERROR);
        return;
    }

    ArrangeAllWindows(hWnd);

    COPYDATASTRUCT cds = {};
    cds.dwData = COPYDATA_PARAMS;
    cds.cbData = sizeof(InputParams);
    cds.lpData = &params;

    SendMessageW(hObj2, WM_COPYDATA, reinterpret_cast<WPARAM>(hWnd), reinterpret_cast<LPARAM>(&cds));
}

LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_WORK_RUN:
            StartWorkflow(hWnd);
            return 0;
        case ID_HELP_ABOUT:
            MessageBoxW(hWnd,
                        L"Лабораторна робота №6 (Варіант 3: Ж = 15, 15 mod 4 = 3)\n"
                        L"Взаємодія трьох незалежних програм: Lab6, Object2, Object3\n"
                        L"Автор: Матвіїв Р. С., група ІМ-55",
                        L"Про програму", MB_OK | MB_ICONINFORMATION);
            return 0;
        case ID_FILE_EXIT:
            DestroyWindow(hWnd);
            return 0;
        }
        break;
//оновлення статусу
    case WM_APP_OBJ2_READY: {
        int count = static_cast<int>(wParam);
        UpdateStatus(hWnd, L"Крок 2/3: Object2 записав " + std::to_wstring(count) +
                           L" чисел у Clipboard. Запуск/виклик Object3.exe...");

        HWND hObj3 = EnsureChildProgram(kObject3WindowClass, L"Object3.exe");
        if (!hObj3) {
            UpdateStatus(hWnd, L"Помилка: не вдалося запустити Object3.exe.");
            MessageBoxW(hWnd, L"Не вдалося запустити Object3.exe.", L"Помилка", MB_OK | MB_ICONERROR);
            return 0;
        }

        ArrangeAllWindows(hWnd);
        PostMessageW(hObj3, WM_APP_READ_CLIPBOARD, reinterpret_cast<WPARAM>(hWnd), static_cast<LPARAM>(count));
        return 0;
    }

    case WM_APP_OBJ3_DONE: {
        int count = static_cast<int>(wParam);
        UpdateStatus(hWnd, L"Готово! Object3 зчитав " + std::to_wstring(count) +
                           L" значень та побудував графік y = f(x). Можна запускати повторно.");
        ArrangeAllWindows(hWnd);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        HFONT hFontTitle = CreateFontW(18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        HFONT hFontText  = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

        SetBkMode(hdc, TRANSPARENT);
        HFONT hOldFont = static_cast<HFONT>(SelectObject(hdc, hFontTitle));
        SetTextColor(hdc, RGB(20, 45, 90));
        const wchar_t* header = L"Lab6 — Менеджер системи (Варіант 3: вектор double -> графік y = f(x))";
        TextOutW(hdc, 16, 12, header, lstrlenW(header));

        SelectObject(hdc, hFontText);
        SetTextColor(hdc, RGB(30, 30, 30));
        TextOutW(hdc, 16, 42, g_paramsLine.c_str(), static_cast<int>(g_paramsLine.size()));

        SetTextColor(hdc, RGB(0, 100, 40));
        TextOutW(hdc, 16, 68, g_statusLine.c_str(), static_cast<int>(g_statusLine.size()));

        SelectObject(hdc, hOldFont);
        DeleteObject(hFontTitle);
        DeleteObject(hFontText);

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_DESTROY: {
        // Автоматичне завершення Object2 та Object3 при закритті Lab6
        if (HWND hObj2 = FindWindowW(kObject2WindowClass, nullptr)) {
            PostMessageW(hObj2, WM_CLOSE, 0, 0);
        }
        if (HWND hObj3 = FindWindowW(kObject3WindowClass, nullptr)) {
            PostMessageW(hObj3, WM_CLOSE, 0, 0);
        }
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

} 

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    g_hInst = hInst;

    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = MainWndProc;
    wc.hInstance     = hInst;
    wc.hIcon         = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszMenuName  = MAKEINTRESOURCEW(IDR_MAINMENU);
    wc.lpszClassName = kLab6WindowClass;
    wc.hIconSm       = wc.hIcon;

    if (!RegisterClassExW(&wc)) return 1;

    RECT wa = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int initW = std::min(760, static_cast<int>(wa.right - wa.left));

    HWND hWnd = CreateWindowExW(
        0, kLab6WindowClass, L"Lab6 — Менеджер (В=3, ІМ-55)",
        WS_OVERLAPPEDWINDOW,
        wa.left + 40, wa.top + 40, initW, 175,
        nullptr, nullptr, hInst, nullptr);

    if (!hWnd) return 1;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}