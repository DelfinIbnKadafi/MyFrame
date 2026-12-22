#ifndef APP_H
#define APP_H
#include <windows.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

#define MAX_GPU_ADAPTERS 16
#define GPU_NAME_CAPACITY 128

typedef struct { bool valid; double value; } Metric;
typedef enum { GPU_KIND_UNKNOWN, GPU_KIND_INTEGRATED, GPU_KIND_DISCRETE } GpuKind;
typedef struct {
    DWORD vendor_id;
    GpuKind kind;
    wchar_t name[GPU_NAME_CAPACITY];
    Metric usage;
    Metric temperature;
} GpuSnapshot;
typedef struct {
    Metric fps, frametime, cpu, cpu_temp, ram_used, ram_total;
    GpuSnapshot gpus[MAX_GPU_ADAPTERS];
    unsigned gpu_count;
} Snapshot;
typedef struct {
    DWORD vendor_id;
    wchar_t name[GPU_NAME_CAPACITY];
    Metric usage;
    Metric temperature;
} SensorGpu;
typedef struct {
    Metric cpu_temp;
    SensorGpu gpus[MAX_GPU_ADAPTERS];
    unsigned gpu_count;
} SensorSnapshot;
typedef struct { int x, y, opacity, click_through, show_fps, show_cpu, show_gpu, show_ram, interval_ms; } Config;

bool metrics_start(int interval_ms);
void metrics_stop(void);
void metrics_get(Snapshot *out);
unsigned adapters_enumerate(GpuSnapshot *gpus, unsigned capacity);
bool sensor_bridge_start(void);
void sensor_bridge_read(SensorSnapshot *out);
void sensor_bridge_stop(void);

void fps_start(void);
void fps_stop(void);
void fps_sample(DWORD pid, Metric *fps, Metric *frametime);

int  render_height(const Config *config, const Snapshot *snapshot);
bool render_init(void);
void render_draw(HWND window, const Snapshot *s, const Config *config);
void render_reset(void);
void render_shutdown(void);

#ifdef __cplusplus
}
#endif
#endif
