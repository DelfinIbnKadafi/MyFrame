#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include "overlay/overlay.h"
#include "metrics/metrics.h"
#define HOTKEY_ID 1
#define UPDATE_TIMER_ID 1
#define WINDOW_WIDTH 238
#define WINDOW_HEIGHT 166
static MetricsSnapshot metrics;
static void draw_row(HDC dc,int y,const wchar_t *label,const wchar_t *value,HFONT font) {
    SetBkMode(dc,TRANSPARENT); SelectObject(dc,font);
    SetTextColor(dc,RGB(145,155,166)); TextOutW(dc,14,y,label,(int)lstrlenW(label));
    SetTextColor(dc,RGB(235,240,245)); TextOutW(dc,142,y,value,(int)lstrlenW(value));
}
static void paint_overlay(HWND window) {
    PAINTSTRUCT ps; HDC dc=BeginPaint(window,&ps); RECT r; GetClientRect(window,&r);
    HBRUSH bg=CreateSolidBrush(RGB(18,21,26)); FillRect(dc,&r,bg); DeleteObject(bg);
    HFONT title=CreateFontW(-15,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
    HFONT body=CreateFontW(-13,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
    SetBkMode(dc,TRANSPARENT); SelectObject(dc,title); SetTextColor(dc,RGB(235,240,245)); TextOutW(dc,14,10,L"MYFRAME",7);
    SetTextColor(dc,RGB(95,205,145)); TextOutW(dc,169,10,L"LIVE",4);
    HPEN pen=CreatePen(PS_SOLID,1,RGB(48,55,64)); HPEN old=(HPEN)SelectObject(dc,pen);
    MoveToEx(dc,14,34,NULL); LineTo(dc,224,34); SelectObject(dc,old); DeleteObject(pen);
    wchar_t cpu[32],ram[48];
    if(metrics.cpu_usage_available) swprintf_s(cpu,32,L"%.0f%%",metrics.cpu_usage_percent); else lstrcpyW(cpu,L"N/A");
    if(metrics.ram_available) swprintf_s(ram,48,L"%.1f / %.1f GB",metrics.ram_used_gb,metrics.ram_total_gb); else lstrcpyW(ram,L"N/A");
    draw_row(dc,43,L"FPS",L"N/A",body);
    draw_row(dc,66,L"CPU",cpu,body);
    draw_row(dc,89,L"CPU TEMP",L"N/A",body);
    draw_row(dc,112,L"GPU",L"N/A",body);
    draw_row(dc,135,L"RAM",ram,body);
    DeleteObject(title); DeleteObject(body); EndPaint(window,&ps);
}
static LRESULT CALLBACK window_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE:
        metrics_initialize(); metrics_update(&metrics);
        SetTimer(w,UPDATE_TIMER_ID,1000,NULL);
        if(!RegisterHotKey(w,HOTKEY_ID,MOD_ALT|MOD_SHIFT|MOD_NOREPEAT,'S'))
            OutputDebugStringW(L"MyFrame: failed to register Alt+Shift+S hotkey.\n");
        return 0;
    case WM_TIMER:
        if(wp==UPDATE_TIMER_ID) { metrics_update(&metrics); InvalidateRect(w,NULL,TRUE); }
        return 0;
    case WM_HOTKEY:
        if(wp==HOTKEY_ID) ShowWindow(w,IsWindowVisible(w)?SW_HIDE:SW_SHOW);
        return 0;
    case WM_PAINT: paint_overlay(w); return 0;
    case WM_DESTROY:
        KillTimer(w,UPDATE_TIMER_ID); UnregisterHotKey(w,HOTKEY_ID); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
int overlay_run(HINSTANCE instance) {
    const wchar_t *name=L"MyFrameOverlayWindow";
    WNDCLASSW wc={0}; wc.lpfnWndProc=window_proc; wc.hInstance=instance;
    wc.lpszClassName=name; wc.hCursor=LoadCursorW(NULL,IDC_ARROW);
    if(!RegisterClassW(&wc)) return 1;
    HWND w=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_LAYERED,name,L"MyFrame",
        WS_POPUP|WS_VISIBLE,24,24,WINDOW_WIDTH,WINDOW_HEIGHT,NULL,NULL,instance,NULL);
    if(!w) return 1;
    SetLayeredWindowAttributes(w,0,235,LWA_ALPHA);
    MSG msg; while(GetMessageW(&msg,NULL,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return (int)msg.wParam;
}
