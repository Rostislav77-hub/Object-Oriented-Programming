#include "ipc_protocol.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::vector<double> g_values;

bool ReadVectorFromClipboard(HWND hWnd, std::vector<double>& out) {
    out.clear();

    bool opened = false;
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (OpenClipboard(hWnd)) {
            opened = true;
            break;
        }
        Sleep(10);
    }
    if (!opened) return false;

    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (!hData) {
        CloseClipboard();
        return false;
    }

    const wchar_t* rawText = static_cast<const wchar_t*>(GlobalLock(hData));
    if (rawText) {
        std::wstring text(rawText);
        GlobalUnlock(hData);

        std::wistringstream ss(text);
        ss.imbue(std::locale::classic());
        double val = 0.0;
        while (ss >> val) {
            out.push_back(val);
        }
    }

    CloseClipboard();
    return !out.empty();
}

std::wstring FormatTick(double val) {
    if (std::fabs(val) < 1e-9) val = 0.0;
    std::wostringstream ss;
    ss.imbue(std::locale::classic());
    ss << std::fixed << std::setprecision(2) << val;
    return ss.str();
}

void DrawGraph(HDC hdc, int clientW, int clientH) {
    RECT rcFull = { 0, 0, clientW, clientH };
    FillRect(hdc, &rcFull, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));

    HFONT hFontTitle = CreateFontW(17, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HFONT hFontAxis  = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HFONT hFontBold  = CreateFontW(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

    SetBkMode(hdc, TRANSPARENT);
    HFONT hOldFont = static_cast<HFONT>(SelectObject(hdc, hFontTitle));

    if (g_values.empty()) {
        SetTextColor(hdc, RGB(90, 90, 90));
        const wchar_t* msg = L"Очікування даних з Clipboard Windows...";
        DrawTextW(hdc, msg, -1, &rcFull, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, hOldFont);
        DeleteObject(hFontTitle);
        DeleteObject(hFontAxis);
        DeleteObject(hFontBold);
        return;
    }

    const int marginLeft   = 74;
    const int marginRight  = 34;
    const int marginTop    = 44;
    const int marginBottom = 48;

    int plotLeft   = marginLeft;
    int plotRight  = clientW - marginRight;
    int plotTop    = marginTop;
    int plotBottom = clientH - marginBottom;
    int plotW      = plotRight - plotLeft;
    int plotH      = plotBottom - plotTop;

    if (plotW < 80 || plotH < 80) {
        SelectObject(hdc, hOldFont);
        DeleteObject(hFontTitle);
        DeleteObject(hFontAxis);
        DeleteObject(hFontBold);
        return;
    }
//мінімум і максимум значення
    int n = static_cast<int>(g_values.size());
    auto [minIt, maxIt] = std::minmax_element(g_values.begin(), g_values.end());
    double dataYMin = *minIt;
    double dataYMax = *maxIt;

    // Заголовок з діапазоном значень
    std::wostringstream title;
    title.imbue(std::locale::classic());
    title << L"Графік y = f(x)   |   Точок: " << n
          << L"   |   y ∈ [" << FormatTick(dataYMin) << L"; " << FormatTick(dataYMax) << L"]";
    std::wstring titleStr = title.str();
    SetTextColor(hdc, RGB(25, 50, 95));
    TextOutW(hdc, plotLeft, 12, titleStr.c_str(), static_cast<int>(titleStr.size()));

    // Додаємо невеликий вертикальний відступ, щоб графік не торкався країв
    double spanY = dataYMax - dataYMin;
    double padY  = (spanY < 1e-6) ? 1.0 : spanY * 0.10;
    double yLow  = dataYMin - padY;
    double yHigh = dataYMax + padY;

    double xMin = 0.0;
    double xMax = (n > 1) ? static_cast<double>(n - 1) : 1.0;

    auto mapX = [&](double x) -> int {
        return plotLeft + static_cast<int>(std::lround(((x - xMin) / (xMax - xMin)) * plotW));
    };
    auto mapY = [&](double y) -> int {
        return plotBottom - static_cast<int>(std::lround(((y - yLow) / (yHigh - yLow)) * plotH));
    };

    // Світло-сіра координатна сітка та підписи осей
    HPEN hGridPen = CreatePen(PS_DOT, 1, RGB(215, 220, 228));
    HPEN hAxisPen = CreatePen(PS_SOLID, 2, RGB(35, 35, 35));
    HPEN hTickPen = CreatePen(PS_SOLID, 1, RGB(60, 60, 60));

    SelectObject(hdc, hFontAxis);
    SetTextColor(hdc, RGB(50, 50, 50));

    // Горизонтальні лінії сітки та підписи осі Y
    const int yTicks = 6;
    for (int i = 0; i <= yTicks; ++i) {
        double val = yLow + (yHigh - yLow) * i / yTicks;
        int py = mapY(val);

        HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hGridPen));
        MoveToEx(hdc, plotLeft, py, nullptr);
        LineTo(hdc, plotRight, py);

        SelectObject(hdc, hTickPen);
        MoveToEx(hdc, plotLeft - 5, py, nullptr);
        LineTo(hdc, plotLeft, py);
        SelectObject(hdc, hOldPen);

        std::wstring label = FormatTick(val);
        RECT rcLbl = { 4, py - 9, plotLeft - 9, py + 9 };
        DrawTextW(hdc, label.c_str(), -1, &rcLbl, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }

    // Вертикальні лінії сітки та підписи осі X (індекси 0 .. n-1)
    int xStep = (n <= 1) ? 1 : std::max(1, static_cast<int>(std::ceil(static_cast<double>(n - 1) / 10.0)));
    for (int idx = 0; idx < n; idx += xStep) {
        int px = mapX(static_cast<double>(idx));

        HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hGridPen));
        MoveToEx(hdc, px, plotTop, nullptr);
        LineTo(hdc, px, plotBottom);

        SelectObject(hdc, hTickPen);
        MoveToEx(hdc, px, plotBottom, nullptr);
        LineTo(hdc, px, plotBottom + 5);
        SelectObject(hdc, hOldPen);

        std::wstring label = std::to_wstring(idx);
        RECT rcLbl = { px - 22, plotBottom + 7, px + 22, plotBottom + 24 };
        DrawTextW(hdc, label.c_str(), -1, &rcLbl, DT_CENTER | DT_TOP | DT_SINGLELINE);
    }
    // Додаємо останній індекс (n - 1), якщо він не накладається на попередню мітку
    if (n > 1 && ((n - 1) % xStep != 0)) {
        int lastPx = mapX(static_cast<double>(n - 1));
        int prevPx = mapX(static_cast<double>(((n - 1) / xStep) * xStep));
        if (lastPx - prevPx >= 26) {
            HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hTickPen));
            MoveToEx(hdc, lastPx, plotBottom, nullptr);
            LineTo(hdc, lastPx, plotBottom + 5);
            SelectObject(hdc, hOldPen);

            std::wstring label = std::to_wstring(n - 1);
            RECT rcLbl = { lastPx - 22, plotBottom + 7, lastPx + 22, plotBottom + 24 };
            DrawTextW(hdc, label.c_str(), -1, &rcLbl, DT_CENTER | DT_TOP | DT_SINGLELINE);
        }
    }

    // Осі координат (вісь X на рівні y = 0, якщо 0 входить у діапазон; інакше по нижній межі)
    int xAxisY = (yLow <= 0.0 && yHigh >= 0.0) ? mapY(0.0) : plotBottom;

    HPEN hOldPen = static_cast<HPEN>(SelectObject(hdc, hAxisPen));

    // Вісь Y (зліва) + стрілка вгору
    MoveToEx(hdc, plotLeft, plotBottom, nullptr);
    LineTo(hdc, plotLeft, plotTop - 10);
    MoveToEx(hdc, plotLeft - 4, plotTop - 2, nullptr);
    LineTo(hdc, plotLeft, plotTop - 10);
    LineTo(hdc, plotLeft + 4, plotTop - 2);

    // Вісь X + стрілка вправо
    MoveToEx(hdc, plotLeft, xAxisY, nullptr);
    LineTo(hdc, plotRight + 10, xAxisY);
    MoveToEx(hdc, plotRight + 2, xAxisY - 4, nullptr);
    LineTo(hdc, plotRight + 10, xAxisY);
    LineTo(hdc, plotRight + 2, xAxisY + 4);

    // Якщо вісь X пройшла через y = 0 всередині поля, тонка рамка знизу тримає підписи X
    if (xAxisY != plotBottom) {
        SelectObject(hdc, hTickPen);
        MoveToEx(hdc, plotLeft, plotBottom, nullptr);
        LineTo(hdc, plotRight, plotBottom);
    }

    // Підписи самих осей 'x' та 'y'
    SelectObject(hdc, hFontBold);
    SetTextColor(hdc, RGB(20, 20, 20));
    TextOutW(hdc, plotLeft - 18, plotTop - 16, L"y", 1);
    TextOutW(hdc, plotRight + 14, xAxisY - 8, L"x", 1);

    // Побудова ламаної графіка y = f(x) у порядку зростання x
    HPEN hGraphPen = CreatePen(PS_SOLID, 2, RGB(0, 102, 204));
    SelectObject(hdc, hGraphPen);

    MoveToEx(hdc, mapX(0.0), mapY(g_values[0]), nullptr);
    for (int i = 1; i < n; ++i) {
        LineTo(hdc, mapX(static_cast<double>(i)), mapY(g_values[static_cast<size_t>(i)]));
    }

    // Маркери точок (для наочності, коли точок не надто багато)
    if (n <= 80) {
        HBRUSH hDotBrush = CreateSolidBrush(RGB(210, 45, 65));
        HPEN   hDotPen   = CreatePen(PS_SOLID, 1, RGB(140, 20, 35));
        HBRUSH hOldBrush = static_cast<HBRUSH>(SelectObject(hdc, hDotBrush));
        SelectObject(hdc, hDotPen);

        for (int i = 0; i < n; ++i) {
            int px = mapX(static_cast<double>(i));
            int py = mapY(g_values[static_cast<size_t>(i)]);
            Ellipse(hdc, px - 3, py - 3, px + 4, py + 4);
        }

        SelectObject(hdc, hOldBrush);
        DeleteObject(hDotBrush);
        DeleteObject(hDotPen);
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hGridPen);
    DeleteObject(hAxisPen);
    DeleteObject(hTickPen);
    DeleteObject(hGraphPen);

    SelectObject(hdc, hOldFont);
    DeleteObject(hFontTitle);
    DeleteObject(hFontAxis);
    DeleteObject(hFontBold);
}

LRESULT CALLBACK Object3WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_APP_READ_CLIPBOARD: {
        ReadVectorFromClipboard(hWnd, g_values);
        InvalidateRect(hWnd, nullptr, FALSE);

        HWND hLab6 = reinterpret_cast<HWND>(wParam);
        if (hLab6 && IsWindow(hLab6)) {
            PostMessageW(hLab6, WM_APP_OBJ3_DONE, static_cast<WPARAM>(g_values.size()), 0);
        }
        return 0;
    }

    case WM_ERASEBKGND:
        return 1; // Прибираємо мерехтіння, бо використовуємо подвійну буферизацію

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rc = {};
        GetClientRect(hWnd, &rc);
        int w = rc.right - rc.left;
        int h = rc.bottom - rc.top;

        if (w > 0 && h > 0) {
            HDC hdcMem = CreateCompatibleDC(hdc);
            HBITMAP hBmp = CreateCompatibleBitmap(hdc, w, h);
            HBITMAP hOldBmp = static_cast<HBITMAP>(SelectObject(hdcMem, hBmp));

            DrawGraph(hdcMem, w, h);
            BitBlt(hdc, 0, 0, w, h, hdcMem, 0, 0, SRCCOPY);

            SelectObject(hdcMem, hOldBmp);
            DeleteObject(hBmp);
            DeleteDC(hdcMem);
        }

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = Object3WndProc;
    wc.hInstance     = hInst;
    wc.hIcon         = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kObject3WindowClass;
    wc.hIconSm       = wc.hIcon;

    if (!RegisterClassExW(&wc)) return 1;

    HWND hWnd = CreateWindowExW(
        0, kObject3WindowClass, L"Object3 — Графік y = f(x) (Варіант 3)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 680, 460,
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