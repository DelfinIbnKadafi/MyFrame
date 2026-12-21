#include "app.h"
#include <pdh.h>
#include <pdhmsg.h>
#include <stdlib.h>
#include <wchar.h>

/* Minimal NVML surface, loaded at runtime so no NVIDIA SDK is needed. */
typedef int (*NvInit)(void);
typedef int (*NvHandle)(unsigned, void **);
typedef int (*NvRead)(void *, int, unsigned *);

static SRWLOCK lock = SRWLOCK_INIT;
static Snapshot shared;
static HANDLE stop_event, thread;
static DWORD interval;

static ULONGLONG ticks(FILETIME f) {
    return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime;
}

/* 3D-engine load per adapter (summed over processes); report the busiest adapter. */
static Metric read_gpu(PDH_HCOUNTER counter) {
    Metric m = { false, 0 };
    DWORD size = 0, count = 0;
    if (PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE, &size, &count, NULL) != (PDH_STATUS)PDH_MORE_DATA) return m;
    PDH_FMT_COUNTERVALUE_ITEM_W *items = malloc(size);
    if (!items) return m;
    if (PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE, &size, &count, items) == ERROR_SUCCESS) {
        wchar_t ids[8][40];
        double sums[8] = {0};
        int used = 0;
        for (DWORD i = 0; i < count; i++) {
            const wchar_t *luid = wcsstr(items[i].szName, L"luid_");
            if (!luid || items[i].FmtValue.CStatus > PDH_CSTATUS_NEW_DATA) continue;
            const wchar_t *end = wcsstr(luid, L"_phys");
            size_t len = end ? (size_t)(end - luid) : 0;
            if (!len || len >= 40) continue;
            int a = 0;
            while (a < used && (wcslen(ids[a]) != len || wcsncmp(ids[a], luid, len))) a++;
            if (a == used) {
                if (used == 8) continue;
                wcsncpy(ids[a], luid, len);
                ids[a][len] = 0;
                used++;
            }
            sums[a] += items[i].FmtValue.doubleValue;
            m.valid = true;
            if (sums[a] > m.value) m.value = sums[a];
        }
        if (m.value > 100) m.value = 100;
    }
    free(items);
    return m;
}

static DWORD WINAPI poll(void *unused) {
    (void)unused;
    PDH_HQUERY query = NULL;
    PDH_HCOUNTER gpu = NULL;
    if (PdhOpenQueryW(NULL, 0, &query) == ERROR_SUCCESS) {
        PdhAddEnglishCounterW(query, L"\\GPU Engine(*engtype_3D)\\Utilization Percentage", 0, &gpu);
        PdhCollectQueryData(query);
    }

    HMODULE nvml = LoadLibraryExW(L"nvml.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    NvInit init = NULL, shutdown = NULL;
    NvRead temperature = NULL, clock = NULL;
    void *device = NULL;
    if (nvml) {
        init = (NvInit)(void *)GetProcAddress(nvml, "nvmlInit_v2");
        shutdown = (NvInit)(void *)GetProcAddress(nvml, "nvmlShutdown");
        NvHandle handle = (NvHandle)(void *)GetProcAddress(nvml, "nvmlDeviceGetHandleByIndex_v2");
        temperature = (NvRead)(void *)GetProcAddress(nvml, "nvmlDeviceGetTemperature");
        clock = (NvRead)(void *)GetProcAddress(nvml, "nvmlDeviceGetClockInfo");
        if (!init || !handle || init() != 0 || handle(0, &device) != 0) device = NULL;
    }

    fps_start();
    FILETIME idle, kernel, user;
    ULONGLONG last_idle = 0, last_total = 0;
    do {
        Snapshot s = {0};
        if (GetSystemTimes(&idle, &kernel, &user)) {
            ULONGLONG now_idle = ticks(idle), now_total = ticks(kernel) + ticks(user);
            if (last_total && now_total > last_total) {
                s.cpu.value = 100.0 * (1.0 - (double)(now_idle - last_idle) / (double)(now_total - last_total));
                s.cpu.valid = true;
            }
            last_idle = now_idle;
            last_total = now_total;
        }
        MEMORYSTATUSEX mem = { .dwLength = sizeof mem };
        if (GlobalMemoryStatusEx(&mem)) {
            const double gib = 1024.0 * 1024.0 * 1024.0;
            s.ram_total = (Metric){ true, (double)mem.ullTotalPhys / gib };
            s.ram_used = (Metric){ true, (double)(mem.ullTotalPhys - mem.ullAvailPhys) / gib };
        }
        if (gpu && PdhCollectQueryData(query) == ERROR_SUCCESS) s.gpu = read_gpu(gpu);
        unsigned v = 0;
        if (device && temperature && temperature(device, 0, &v) == 0) s.gpu_temp = (Metric){ true, v };
        if (device && clock && clock(device, 0, &v) == 0) s.gpu_clock = (Metric){ true, v };

        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        fps_sample(pid, &s.fps, &s.frametime);

        AcquireSRWLockExclusive(&lock);
        shared = s;
        ReleaseSRWLockExclusive(&lock);
    } while (WaitForSingleObject(stop_event, interval) == WAIT_TIMEOUT);

    fps_stop();
    if (device && shutdown) shutdown();
    if (nvml) FreeLibrary(nvml);
    if (query) PdhCloseQuery(query);
    return 0;
}

bool metrics_start(int interval_ms) {
    interval = (DWORD)interval_ms;
    stop_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (stop_event) thread = CreateThread(NULL, 0, poll, NULL, 0, NULL);
    return thread != NULL;
}

void metrics_stop(void) {
    if (thread) {
        SetEvent(stop_event);
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
    if (stop_event) CloseHandle(stop_event);
}

void metrics_get(Snapshot *out) {
    AcquireSRWLockShared(&lock);
    *out = shared;
    ReleaseSRWLockShared(&lock);
}
