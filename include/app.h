#ifndef APP_H
#define APP_H
#include <windows.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct { bool valid; double value; } Metric;
typedef struct { Metric fps, frametime, cpu, ram_used, ram_total, gpu, gpu_temp, gpu_clock; } Snapshot;
typedef struct { int x, y, opacity, click_through, show_fps, show_cpu, show_gpu, show_ram, interval_ms; } Config;

bool metrics_start(int interval_ms);
void metrics_stop(void);
void metrics_get(Snapshot *out);

void fps_start(void);
void fps_stop(void);
void fps_sample(DWORD pid, Metric *fps, Metric *frametime);

int  render_height(const Config *config);
bool render_init(void);
void render_draw(HWND window, const Snapshot *s, const Config *config);
void render_reset(void);
void render_shutdown(void);

#ifdef __cplusplus
}
#endif
#endif
