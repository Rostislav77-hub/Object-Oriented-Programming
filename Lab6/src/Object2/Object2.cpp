#include "ipc_protocol.h"

#include <algorithm>
#include <cstring>
#include <iomanip>
#include <locale>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

InputParams g_params = { 0, 0.0, 0.0 };
std::vector<double> g_values;
int g_scrollY = 0;

constexpr int kHeaderHeight = 42;
constexpr int kColWidth     = 145;
constexpr int kRowHeight    = 22;
constexpr int kMarginX      = 12;

bool WriteVectorToClipboard(HWND hWnd, const std::vector<double>& values) {
    std::wostringstream ss;
    ss.imbue(std::locale::classic());
    ss << std::fixed << std::setprecision(4);
    for (size_t i = 0; i < values.size(); ++i) {
        if (i > 0) ss << L"\r\n";
        ss << values[i];
    }
    std::wstring text = ss.str();

    bool opened = false;
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (OpenClipboard(hWnd)) {
            opened = true;
            break;
        }
        Sleep(10);
    }
    if (!opened) return false;
//класична схема WinAPI для Clipboard
    EmptyClipboard();
    SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!hMem) {
        CloseClipboard();
        return false;
    }

    void* ptr = GlobalLock(hMem);
    if (ptr) {
        std::memcpy(ptr, text.c_str(), bytes);
        GlobalUnlock(hMem);
        SetClipboardData(CF_UNICODETEXT, hMem);
    } else {
        GlobalFree(hMem);
        CloseClipboard();
        return false;
    }

    CloseClipboard();
    return true;
}

void UpdateScrollBar(HWND hWnd) {
    RECT rc = {};
    GetClientRect(hWnd, &rc);
    int clientW = rc.right - rc.left;
    int clientH = rc.bottom - rc.top;

    int cols = std::max(1, (clientW - kMarginX * 2) / kColWidth);
    int n = static_cast<int>(g_values.size());
    int totalRows = (n + cols - 1) / cols;
    int contentH = totalRows * kRowHeight + 12;
    int viewH = std::max(1, clientH - kHeaderHeight);

    SCROLLINFO si = {};
    si.cbSize = sizeof(si);
    si.fMask  = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin   = 0;
    si.nMax   = std::max(0, contentH - 1);
    si.nPage  = static_cast<UINT>(viewH);
    int maxPos = std::max(0, contentH - viewH);
    g_scrollY = std::clamp(g_scrollY, 0, maxPos);
    si.nPos   = g_scrollY;
    SetScrollInfo(hWnd, SB_VERT, &si, TRUE);
}
//вектор із n 
void GenerateVector(const InputParams& params) {
    g_params = params;
    g_values.clear();
    g_values.reserve(static_cast<size_t>(params.n));

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dist(params.minVal, params.maxVal);

    for (int i = 0; i < params.n; ++i) {
        g_values.push_back(dist(gen));
    }
    g_scrollY = 0;
}
//цикл Object2
LRESULT CALLBACK Object2WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_COPYDATA: {
        auto* cds = reinterpret_cast<COPYDATASTRUCT*>(lParam);
        if (cds && cds->dwData == COPYDATA_PARAMS && cds->cbData == sizeof(InputParams)) {
            InputParams received = {};
            std::memcpy(&received, cds->lpData, sizeof(InputParams));

            GenerateVector(received);
            WriteVectorToClipboard(hWnd, g_values);
            UpdateScrollBar(hWnd);
            InvalidateRect(hWnd, nullptr, TRUE);

            HWND hLab6 = reinterpret_cast<HWND>(wParam);
            if (hLab6 && IsWindow(hLab6)) {
                PostMessageW(hLab6, WM_APP_OBJ2_READY,
                             static_cast<WPARAM>(g_values.size()), 0);
            }
            return TRUE;
        }
        return FALSE;
    }

    case WM_SIZE:
        UpdateScrollBar(hWnd);
        return 0;

    case WM_VSCROLL: {
        SCROLLINFO si = {};
        si.cbSize = sizeof(si);
        si.fMask  = SIF_ALL;
        GetScrollInfo(hWnd, SB_VERT, &si);

        int pos = si.nPos;
        switch (LOWORD(wParam)) {
        case SB_LINEUP:        pos -= kRowHeight; break;
        case SB_LINEDOWN:      pos += kRowHeight; break;
        case SB_PAGEUP:        pos -= static_cast<int>(si.nPage); break;
        case SB_PAGEDOWN:      pos += static_cast<int>(si.nPage); break;
        case SB_THUMBTRACK:    pos = si.nTrackPos; break;
        case SB_TOP:           pos = si.nMin; break;
        case SB_BOTTOM:        pos = si.nMax; break;
        }

        int maxPos = std::max(0, si.nMax - static_cast<int>(si.nPage) + 1);
        g_scrollY = std::clamp(pos, 0, maxPos);
        SetScrollPos(hWnd, SB_VERT, g_scrollY, TRUE);
        InvalidateRect(hWnd, nullptr, TRUE);
        return 0;
    }

    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        int lines = -(delta / WHEEL_DELTA) * 3;
        SCROLLINFO si = {};
        si.cbSize = sizeof(si);
        si.fMask  = SIF_ALL;
        GetScrollInfo(hWnd, SB_VERT, &si);

        int maxPos = std::max(0, si.nMax - static_cast<int>(si.nPage) + 1);
        g_scrollY = std::clamp(g_scrollY + lines * kRowHeight, 0, maxPos);
        SetScrollPos(hWnd, SB_VERT, g_scrollY, TRUE);
        InvalidateRect(hWnd, nullptr, TRUE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rc = {};
        GetClientRect(hWnd, &rc);
        int clientW = rc.right - rc.left;
        int clientH = rc.bottom - rc.top;

        HFONT hFontHeader = CreateFontW(17, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        HFONT hFontMono   = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                        CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");

        // Верхня панель заголовка
        RECT rcHeader = { 0, 0, clientW, kHeaderHeight };
        HBRUSH hHeaderBg = CreateSolidBrush(RGB(240, 245, 252));
        FillRect(hdc, &rcHeader, hHeaderBg);
        DeleteObject(hHeaderBg);

        HPEN hLinePen = CreatePen(PS_SOLID, 1, RGB(200, 210, 225));
        HPEN hOldPen  = static_cast<HPEN>(SelectObject(hdc, hLinePen));
        MoveToEx(hdc, 0, kHeaderHeight - 1, nullptr);
        LineTo(hdc, clientW, kHeaderHeight - 1);
        SelectObject(hdc, hOldPen);
        DeleteObject(hLinePen);

        SetBkMode(hdc, TRANSPARENT);
        HFONT hOldFont = static_cast<HFONT>(SelectObject(hdc, hFontHeader));
        SetTextColor(hdc, RGB(25, 50, 95));

        std::wostringstream hdr;
        hdr.imbue(std::locale::classic());
        if (g_values.empty()) {
            hdr << L"Очікування параметрів від Lab6...";
        } else {
            hdr << std::fixed << std::setprecision(2)
                << L"Вектор double: n = " << g_values.size()
                << L"  |  [" << g_params.minVal << L"; " << g_params.maxVal
                << L"]  (у Clipboard)";
        }
        std::wstring hdrText = hdr.str();
        TextOutW(hdc, kMarginX, 11, hdrText.c_str(), static_cast<int>(hdrText.size()));

        // Відображення чисел у декількох стовпчиках і рядках
        if (!g_values.empty()) {
            HRGN hClip = CreateRectRgn(0, kHeaderHeight, clientW, clientH);
            SelectClipRgn(hdc, hClip);

            SelectObject(hdc, hFontMono);
            SetTextColor(hdc, RGB(25, 25, 25));

            int cols = std::max(1, (clientW - kMarginX * 2) / kColWidth);
            int n = static_cast<int>(g_values.size());

            for (int i = 0; i < n; ++i) {
                int row = i / cols;
                int col = i % cols;
                int x = kMarginX + col * kColWidth;
                int y = kHeaderHeight + 6 + row * kRowHeight - g_scrollY;

                if (y + kRowHeight < kHeaderHeight || y > clientH) continue;

                std::wostringstream item;
                item.imbue(std::locale::classic());
                item << L"[" << std::setw(2) << i << L"] = "
                     << std::fixed << std::setprecision(2) << g_values[static_cast<size_t>(i)];
                std::wstring cell = item.str();
                TextOutW(hdc, x, y, cell.c_str(), static_cast<int>(cell.size()));
            }

            SelectClipRgn(hdc, nullptr);
            DeleteObject(hClip);
        }

        SelectObject(hdc, hOldFont);
        DeleteObject(hFontHeader);
        DeleteObject(hFontMono);

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

} // finally 

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = Object2WndProc;
    wc.hInstance     = hInst;
    wc.hIcon         = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kObject2WindowClass;
    wc.hIconSm       = wc.hIcon;

    if (!RegisterClassExW(&wc)) return 1;

    HWND hWnd = CreateWindowExW(
        0, kObject2WindowClass, L"Object2 — Вектор чисел (Варіант 3)",
        WS_OVERLAPPEDWINDOW | WS_VSCROLL,
        CW_USEDEFAULT, CW_USEDEFAULT, 520, 420,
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