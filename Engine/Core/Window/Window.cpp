#include "Window.hpp"

#ifndef UNICODE
#define UNICODE
#endif

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")


static const wchar_t* PDS_WINDOW_CLASS = L"PDS_Window";
static bool g_class_registered = false;

static LRESULT CALLBACK PDS_WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

static void PDS_RegisterWindowClass() {
    if (g_class_registered) return;

    HINSTANCE hInstance = GetModuleHandle(nullptr);

    WNDCLASSEX wc       = {};
    wc.cbSize           = sizeof(WNDCLASSEX);
    wc.style            = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc      = PDS_WindowProc;
    wc.hInstance        = hInstance;
    wc.lpszClassName    = PDS_WINDOW_CLASS;
    wc.hCursor          = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground    = reinterpret_cast<HBRUSH>(CreateSolidBrush(RGB(0,0,0)));

    RegisterClassEx(&wc);
    g_class_registered = true;
}

static LRESULT CALLBACK PDS_WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {

    auto window = reinterpret_cast<PWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    switch (uMsg) {

        case WM_NCCREATE: {
            const auto cs = reinterpret_cast<CREATESTRUCT*>(lParam);
            auto win = static_cast<PWindow*>(cs->lpCreateParams);

            SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(win));
            break;
        }

        case WM_SIZE: {
            if (window) {
                window->width = LOWORD(lParam);
                window->height = HIWORD(lParam);
            }
            return 0;
        }

        case WM_CLOSE: {
            if (window) {
                window->should_close = true;
            }
            return 0;
        }

        case WM_DESTROY: {
            return 0;
        }
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

PWindow* PWindowCreate(const PWindowCreateInfo* create_info) {
    PDS_RegisterWindowClass();

    auto window = reinterpret_cast<PWindow*>(PMemoryArenaAlloc(create_info->arena, sizeof(PWindow)));

    if (!window) return nullptr;

    window->handle          = nullptr;
    window->width           = create_info->width;
    window->height          = create_info->height;
    window->should_close    = false;

    HINSTANCE instance = GetModuleHandle(nullptr);

    RECT rect = {0, 0, create_info->width, create_info->height};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    HWND hwnd = CreateWindowEx(
        0,
        PDS_WINDOW_CLASS,
        create_info->title,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right-rect.left,
        rect.bottom-rect.top,
        nullptr,
        nullptr,
        instance,
        window
    );

    if (!hwnd) {
        return nullptr;
    }

    window->handle = hwnd;

    BOOL value = TRUE;
    DwmSetWindowAttribute(
        (HWND)window->handle,
        DWMWA_USE_IMMERSIVE_DARK_MODE,
        &value,
        sizeof(value)
    );

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    return window;
}

void PWindowDestroy(PWindow* window) {
    if (!window) return;

    if (auto hwnd = reinterpret_cast<HWND>(window->handle)) {
        DestroyWindow(hwnd);
    }
}

void PWindowPollEvents(PWindow *window) {
    MSG msg;

    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}
