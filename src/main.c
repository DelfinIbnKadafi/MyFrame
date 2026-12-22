#include "app.h"
#include <wchar.h>

#define OVERLAY_WIDTH 230
#define HOTKEY_TOGGLE 1
#define HOTKEY_QUIT 2

static Config config;
static wchar_t ini_path[MAX_PATH];

static int read_int(const wchar_t *key, int fallback, int low, int high) {
    int v = (int)GetPrivateProfileIntW(L"overlay", key, fallback, ini_path);
    return v < low ? low : v > high ? high : v;
}

static void write_int(const wchar_t *key, int v) {
    wchar_t text[16];
    swprintf(text, 16, L"%d", v);
    WritePrivateProfileStringW(L"overlay", key, text, ini_path);
}

static void load_config(void) {
    DWORD n = GetModuleFileNameW(NULL, ini_path, MAX_PATH);
    wchar_t *slash = n && n < MAX_PATH ? wcsrchr(ini_path, L'\\') : NULL;
    if (slash && (size_t)(slash - ini_path) + 14 < MAX_PATH) wcscpy(slash + 1, L"myframe.ini");
    else wcscpy(ini_path, L".\\myframe.ini");

    config.x = (int)GetPrivateProfileIntW(L"overlay", L"x", 16, ini_path);
    config.y = (int)GetPrivateProfileIntW(L"overlay", L"y", 16, ini_path);
    config.opacity = read_int(L"opacity", 85, 20, 100);
    config.click_through = read_int(L"click_through", 0, 0, 1);
    config.show_fps = read_int(L"show_fps", 1, 0, 1);
    config.show_cpu = read_int(L"show_cpu", 1, 0, 1);
    config.show_gpu = read_int(L"show_gpu", 1, 0, 1);
    config.show_ram = read_int(L"show_ram", 1, 0, 1);
    config.interval_ms = read_int(L"interval_ms", 500, 100, 5000);
}

static void save_config(void) {
    write_int(L"x", config.x);
    write_int(L"y", config.y);
    write_int(L"opacity", config.opacity);
    write_int(L"click_through", config.click_through);
    write_int(L"show_fps", config.show_fps);
    write_int(L"show_cpu", config.show_cpu);
    write_int(L"show_gpu", config.show_gpu);
    write_int(L"show_ram", config.show_ram);
    write_int(L"interval_ms", config.interval_ms);
}

static void fit_window(HWND window) {
    Snapshot snapshot;
    metrics_get(&snapshot);
    int dpi = (int)GetDpiForWindow(window);
    int width = MulDiv(OVERLAY_WIDTH, dpi, 96);
    int height = MulDiv(render_height(&config, &snapshot), dpi, 96);
    RECT current;
    if (GetWindowRect(window, &current) &&
        current.right - current.left == width && current.bottom - current.top == height)
        return;
    SetWindowPos(window, HWND_TOPMOST, 0, 0, width, height, SWP_NOMOVE | SWP_NOACTIVATE);
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wp, LPARAM lp) {
    switch (message) {
    case WM_TIMER:
        if (IsWindowVisible(window)) {
            SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            fit_window(window);
            InvalidateRect(window, NULL, FALSE);
        }
        return 0;
    case WM_PAINT: {
        Snapshot snapshot;
        PAINTSTRUCT paint;
        metrics_get(&snapshot);
        BeginPaint(window, &paint);
        render_draw(window, &snapshot, &config);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_HOTKEY:
        if (wp == HOTKEY_TOGGLE) ShowWindow(window, IsWindowVisible(window) ? SW_HIDE : SW_SHOWNOACTIVATE);
        else DestroyWindow(window);
        return 0;
    case WM_NCHITTEST:
        return HTCAPTION; /* drag anywhere */
    case WM_EXITSIZEMOVE: {
        RECT r;
        GetWindowRect(window, &r);
        config.x = r.left;
        config.y = r.top;
        return 0;
    }
    case WM_DPICHANGED:
    case WM_SIZE:
        render_reset();
        if (message == WM_DPICHANGED) fit_window(window);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(window, message, wp, lp);
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show) {
    (void)previous;
    (void)command_line;
    (void)show;

    HANDLE mutex = CreateMutexW(NULL, TRUE, L"Local\\MyFrameOverlay");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    load_config();

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.lpszClassName = L"MyFrameOverlay";
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    RegisterClassW(&wc);

    /* Drop a saved position that is no longer on any monitor. */
    POINT saved = { config.x, config.y };
    if (!MonitorFromPoint(saved, MONITOR_DEFAULTTONULL)) config.x = config.y = 16;

    DWORD style = WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    if (config.click_through) style |= WS_EX_TRANSPARENT;
    HWND window = CreateWindowExW(style, wc.lpszClassName, L"MyFrame", WS_POPUP,
        config.x, config.y, OVERLAY_WIDTH, render_height(&config, NULL), NULL, NULL, instance, NULL);

    if (!window || !render_init() || !metrics_start(config.interval_ms)) {
        MessageBoxW(NULL, L"MyFrame failed to start.", L"MyFrame", MB_ICONERROR);
        return 1;
    }

    SetLayeredWindowAttributes(window, 0, (BYTE)(config.opacity * 255 / 100), LWA_ALPHA);
    fit_window(window);
    if (!RegisterHotKey(window, HOTKEY_TOGGLE, MOD_ALT | MOD_NOREPEAT, 'R') ||
        !RegisterHotKey(window, HOTKEY_QUIT, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'Q')) {
        MessageBoxW(NULL, L"Alt+R or Ctrl+Alt+Q is already used by another app.", L"MyFrame", MB_ICONWARNING);
    }
    ShowWindow(window, SW_SHOWNOACTIVATE);
    SetTimer(window, 1, (UINT)config.interval_ms, NULL);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    metrics_stop();
    render_shutdown();
    save_config();
    if (mutex) CloseHandle(mutex);
    return 0;
}
