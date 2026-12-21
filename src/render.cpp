// Direct2D + DirectWrite renderer. C++ because dwrite.h has no C interface.
#include "app.h"
#include <d2d1.h>
#include <dwrite.h>
#include <cwchar>

#define ROW 22.0f
#define GRAPH 36.0f
#define HISTORY 100

static ID2D1Factory *factory;
static IDWriteFactory *writer;
static IDWriteTextFormat *left_text, *right_text;
static ID2D1HwndRenderTarget *target;
static ID2D1SolidColorBrush *brush;
static float history[HISTORY];
static int head;

template <class T> static void release(T *&p) { if (p) { p->Release(); p = nullptr; } }

int render_height(const Config *c) {
    int rows = c->show_fps * 2 + c->show_cpu + c->show_gpu * 3 + c->show_ram;
    return (int)(16 + rows * ROW + (c->show_fps ? GRAPH : 0));
}

bool render_init(void) {
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory))) return false;
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                   reinterpret_cast<IUnknown **>(&writer)))) return false;
    IDWriteTextFormat **formats[] = { &left_text, &right_text };
    for (auto format : formats) {
        if (FAILED(writer->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_BOLD,
                DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 14.0f, L"en-us", format))) return false;
    }
    right_text->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
    return true;
}

static void color(UINT32 rgb) { brush->SetColor(D2D1::ColorF(rgb)); }

static void row(float &y, const wchar_t *label, const wchar_t *value, float meter = -1) {
    D2D1_RECT_F box = D2D1::RectF(10, y, target->GetSize().width - 10, y + ROW);
    color(0x9AA4B2);
    target->DrawText(label, (UINT32)wcslen(label), left_text, box, brush);
    color(0xF5F7FA);
    target->DrawText(value, (UINT32)wcslen(value), right_text, box, brush);
    if (meter >= 0) {
        color(0x3DDC84);
        float width = (box.right - box.left) * (meter > 100 ? 100 : meter) / 100;
        target->FillRectangle(D2D1::RectF(box.left, y + 18, box.left + width, y + 20), brush);
    }
    y += ROW;
}

static const wchar_t *text(wchar_t (&out)[32], Metric m, const wchar_t *format) {
    if (!m.valid) return L"N/A";
    swprintf(out, 32, format, m.value);
    return out;
}

void render_draw(HWND window, const Snapshot *s, const Config *c) {
    if (!target) {
        RECT r;
        GetClientRect(window, &r);
        float dpi = (float)GetDpiForWindow(window);
        if (FAILED(factory->CreateHwndRenderTarget(
                D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(), dpi, dpi),
                D2D1::HwndRenderTargetProperties(window, D2D1::SizeU(r.right, r.bottom)), &target))) return;
        if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(0xFFFFFF), &brush))) {
            release(target);
            return;
        }
    }
    wchar_t a[32], b[32];
    float y = 8;
    target->BeginDraw();
    target->Clear(D2D1::ColorF(0x101418));
    if (c->show_fps) {
        row(y, L"FPS", text(a, s->fps, L"%.0f"));
        row(y, L"Frametime", text(a, s->frametime, L"%.1f ms"));
        history[head] = s->frametime.valid ? (float)s->frametime.value : 0;
        head = (head + 1) % HISTORY;
        // Bars on a fixed 0-50 ms scale.
        float step = (target->GetSize().width - 20) / HISTORY;
        color(0x4FC3F7);
        for (int i = 0; i < HISTORY; i++) {
            float ms = history[(head + i) % HISTORY];
            float h = (ms > 50 ? 50 : ms) / 50 * (GRAPH - 6);
            float x = 10 + i * step, base = y + GRAPH - 3;
            target->FillRectangle(D2D1::RectF(x, base - h, x + step, base), brush);
        }
        y += GRAPH;
    }
    if (c->show_cpu) row(y, L"CPU", text(a, s->cpu, L"%.0f %%"), s->cpu.valid ? (float)s->cpu.value : -1);
    if (c->show_gpu) {
        row(y, L"GPU", text(a, s->gpu, L"%.0f %%"), s->gpu.valid ? (float)s->gpu.value : -1);
        row(y, L"GPU temp", text(a, s->gpu_temp, L"%.0f \x00B0" L"C"));
        row(y, L"GPU clock", text(a, s->gpu_clock, L"%.0f MHz"));
    }
    if (c->show_ram) {
        wchar_t ram[64] = L"N/A";
        if (s->ram_used.valid)
            swprintf(ram, 64, L"%ls / %ls GB", text(a, s->ram_used, L"%.1f"), text(b, s->ram_total, L"%.0f"));
        row(y, L"RAM", ram);
    }
    if (target->EndDraw() == D2DERR_RECREATE_TARGET) render_reset();
}

void render_reset(void) {
    release(brush);
    release(target);
}

void render_shutdown(void) {
    render_reset();
    release(left_text);
    release(right_text);
    release(writer);
    release(factory);
}
