#include "app.h"
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

static SRWLOCK lock = SRWLOCK_INIT;
static Snapshot shared;
static HANDLE stop_event, thread;
static DWORD interval;

static ULONGLONG ticks(FILETIME f) {
    return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime;
}

static bool contains_name(const wchar_t *text, const wchar_t *part) {
    if (!text || !part) return false;
    for (const wchar_t *start = text; *start; start++) {
        size_t i = 0;
        while (part[i] && start[i] &&
               towlower(start[i]) == towlower(part[i])) i++;
        if (!part[i]) return true;
    }
    return false;
}

static bool sensor_name_matches(const wchar_t *adapter, const wchar_t *sensor) {
    return _wcsicmp(adapter, sensor) == 0 ||
        contains_name(adapter, sensor) || contains_name(sensor, adapter);
}

static void apply_sensor_snapshot(Snapshot *snapshot, const SensorSnapshot *sensors) {
    bool assigned[MAX_GPU_ADAPTERS] = {0};
    snapshot->cpu_temp = sensors->cpu_temp;

    for (unsigned sensor_index = 0; sensor_index < sensors->gpu_count; sensor_index++) {
        const SensorGpu *sensor = &sensors->gpus[sensor_index];
        int match = -1;

        for (unsigned i = 0; i < snapshot->gpu_count; i++) {
            if (!assigned[i] && snapshot->gpus[i].vendor_id == sensor->vendor_id &&
                _wcsicmp(snapshot->gpus[i].name, sensor->name) == 0) {
                match = (int)i;
                break;
            }
        }
        if (match < 0) {
            for (unsigned i = 0; i < snapshot->gpu_count; i++) {
                if (!assigned[i] && snapshot->gpus[i].vendor_id == sensor->vendor_id &&
                    sensor_name_matches(snapshot->gpus[i].name, sensor->name)) {
                    match = (int)i;
                    break;
                }
            }
        }
        if (match < 0) {
            for (unsigned i = 0; i < snapshot->gpu_count; i++) {
                if (!assigned[i] && snapshot->gpus[i].vendor_id == sensor->vendor_id) {
                    match = (int)i;
                    break;
                }
            }
        }
        if (match < 0 && snapshot->gpu_count < MAX_GPU_ADAPTERS) {
            match = (int)snapshot->gpu_count++;
            GpuSnapshot *gpu = &snapshot->gpus[match];
            gpu->vendor_id = sensor->vendor_id;
            gpu->kind = GPU_KIND_UNKNOWN;
            wcsncpy_s(gpu->name, GPU_NAME_CAPACITY, sensor->name, _TRUNCATE);
        }
        if (match >= 0) {
            snapshot->gpus[match].usage = sensor->usage;
            snapshot->gpus[match].temperature = sensor->temperature;
            assigned[match] = true;
        }
    }
}

static DWORD WINAPI poll(void *unused) {
    (void)unused;
    sensor_bridge_start();
    fps_start();

    FILETIME idle, kernel, user;
    ULONGLONG last_idle = 0, last_total = 0, next_adapter_refresh = 0;
    GpuSnapshot adapters[MAX_GPU_ADAPTERS] = {0};
    unsigned adapter_count = 0;

    do {
        ULONGLONG now = GetTickCount64();
        if (now >= next_adapter_refresh) {
            adapter_count = adapters_enumerate(adapters, MAX_GPU_ADAPTERS);
            next_adapter_refresh = now + 5000;
        }

        Snapshot s = {0};
        s.gpu_count = adapter_count;
        CopyMemory(s.gpus, adapters, adapter_count * sizeof(adapters[0]));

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

        SensorSnapshot sensors;
        sensor_bridge_read(&sensors);
        apply_sensor_snapshot(&s, &sensors);

        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        fps_sample(pid, &s.fps, &s.frametime);

        AcquireSRWLockExclusive(&lock);
        shared = s;
        ReleaseSRWLockExclusive(&lock);
    } while (WaitForSingleObject(stop_event, interval) == WAIT_TIMEOUT);

    fps_stop();
    sensor_bridge_stop();
    return 0;
}

bool metrics_start(int interval_ms) {
    interval = (DWORD)interval_ms;
    stop_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!stop_event) return false;
    thread = CreateThread(NULL, 0, poll, NULL, 0, NULL);
    if (!thread) {
        CloseHandle(stop_event);
        stop_event = NULL;
        return false;
    }
    return true;
}

void metrics_stop(void) {
    if (thread) {
        SetEvent(stop_event);
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
        thread = NULL;
    }
    if (stop_event) {
        CloseHandle(stop_event);
        stop_event = NULL;
    }
}

void metrics_get(Snapshot *out) {
    AcquireSRWLockShared(&lock);
    *out = shared;
    ReleaseSRWLockShared(&lock);
}
