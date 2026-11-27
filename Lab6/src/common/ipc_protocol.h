#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

// Унікальні імена класів вікон для пошуку через FindWindowW
inline constexpr wchar_t kLab6WindowClass[]    = L"OOP_Lab6_Manager_Class";
inline constexpr wchar_t kObject2WindowClass[] = L"OOP_Lab6_Object2_Class";
inline constexpr wchar_t kObject3WindowClass[] = L"OOP_Lab6_Object3_Class";

// Ідентифікатор пакета для WM_COPYDATA (Lab6 -> Object2)
inline constexpr ULONG_PTR COPYDATA_PARAMS = 1001;

// Користувацькі повідомлення між незалежними процесами
inline constexpr UINT WM_APP_OBJ2_READY     = WM_APP + 1; // Object2 -> Lab6 (wParam = n)
inline constexpr UINT WM_APP_READ_CLIPBOARD = WM_APP + 2; // Lab6 -> Object3 (wParam = HWND Lab6, lParam = n)
inline constexpr UINT WM_APP_OBJ3_DONE      = WM_APP + 3; // Object3 -> Lab6 (wParam = прочитана кількість)

// Структура параметрів для Варіанту 3 (n, Min, Max)
struct InputParams {
    int n;
    double minVal;
    double maxVal;
};