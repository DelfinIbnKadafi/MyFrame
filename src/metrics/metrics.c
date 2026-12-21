#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "metrics/metrics.h"
static ULARGE_INTEGER previous_idle, previous_kernel, previous_user;
static int have_previous_sample;
void metrics_initialize(void) {
    FILETIME idle_time, kernel_time, user_time;
    if (GetSystemTimes(&idle_time, &kernel_time, &user_time)) {
        previous_idle.LowPart=idle_time.dwLowDateTime; previous_idle.HighPart=idle_time.dwHighDateTime;
        previous_kernel.LowPart=kernel_time.dwLowDateTime; previous_kernel.HighPart=kernel_time.dwHighDateTime;
        previous_user.LowPart=user_time.dwLowDateTime; previous_user.HighPart=user_time.dwHighDateTime;
        have_previous_sample=1;
    }
}
void metrics_update(MetricsSnapshot *s) {
    MEMORYSTATUSEX memory;
    FILETIME idle_time, kernel_time, user_time;
    if (!s) return;
    s->cpu_usage_available=0; s->ram_available=0;
    s->cpu_usage_percent=0.0; s->ram_used_gb=0.0; s->ram_total_gb=0.0;
    if (GetSystemTimes(&idle_time,&kernel_time,&user_time)) {
        ULARGE_INTEGER idle,kernel,user;
        idle.LowPart=idle_time.dwLowDateTime; idle.HighPart=idle_time.dwHighDateTime;
        kernel.LowPart=kernel_time.dwLowDateTime; kernel.HighPart=kernel_time.dwHighDateTime;
        user.LowPart=user_time.dwLowDateTime; user.HighPart=user_time.dwHighDateTime;
        if (have_previous_sample) {
            ULONGLONG total=(kernel.QuadPart-previous_kernel.QuadPart)+(user.QuadPart-previous_user.QuadPart);
            ULONGLONG idle_delta=idle.QuadPart-previous_idle.QuadPart;
            if (total>0 && idle_delta<=total) {
                s->cpu_usage_percent=100.0*(double)(total-idle_delta)/(double)total;
                s->cpu_usage_available=1;
            }
        }
        previous_idle=idle; previous_kernel=kernel; previous_user=user; have_previous_sample=1;
    }
    memory.dwLength=sizeof(memory);
    if (GlobalMemoryStatusEx(&memory)) {
        const double gb=1024.0*1024.0*1024.0;
        s->ram_total_gb=(double)memory.ullTotalPhys/gb;
        s->ram_used_gb=(double)(memory.ullTotalPhys-memory.ullAvailPhys)/gb;
        s->ram_available=1;
    }
}
