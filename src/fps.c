/* FPS from ETW Present events (DXGI and D3D9) of the foreground process.
   Needs administrator rights or the "Performance Log Users" group. */
#include "app.h"
#include <evntrace.h>
#include <evntcons.h>
#include <string.h>

#define SESSION L"MyFrameFPS"

static const GUID dxgi = {0xCA11C036,0x0102,0x4A2D,{0xA6,0xAD,0xF0,0x3C,0xFE,0xD5,0xD3,0xC9}};
static const GUID d3d9 = {0x783ACA0A,0x790E,0x4D7F,{0x84,0x51,0xAA,0x85,0x05,0x11,0xC6,0xB9}};

static struct { EVENT_TRACE_PROPERTIES p; wchar_t name[32]; } props;
static TRACEHANDLE session, consumer;
static HANDLE thread;
static SRWLOCK lock = SRWLOCK_INIT;
static DWORD target;
static LONGLONG first, last, frequency;
static unsigned frames;

static void WINAPI on_event(PEVENT_RECORD e) {
    USHORT id = e->EventHeader.EventDescriptor.Id;
    bool present = (IsEqualGUID(&e->EventHeader.ProviderId, &dxgi) && (id == 42 || id == 55)) ||
                   (IsEqualGUID(&e->EventHeader.ProviderId, &d3d9) && id == 1);
    if (!present) return;
    AcquireSRWLockExclusive(&lock);
    if (e->EventHeader.ProcessId == target) {
        last = e->EventHeader.TimeStamp.QuadPart;
        if (!frames++) first = last;
    }
    ReleaseSRWLockExclusive(&lock);
}

static DWORD WINAPI consume(void *unused) {
    (void)unused;
    ProcessTrace(&consumer, 1, NULL, NULL);
    return 0;
}

static void reset_props(void) {
    memset(&props, 0, sizeof props);
    props.p.Wnode.BufferSize = sizeof props;
    props.p.Wnode.Flags = WNODE_FLAG_TRACED_GUID;
    props.p.Wnode.ClientContext = 1; /* QPC timestamps */
    props.p.LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
    props.p.FlushTimer = 1;
    props.p.LoggerNameOffset = (ULONG)((char *)props.name - (char *)&props);
}

void fps_start(void) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    frequency = f.QuadPart;
    consumer = INVALID_PROCESSTRACE_HANDLE;

    reset_props(); /* clear a session left over from a crash */
    ControlTraceW(0, SESSION, &props.p, EVENT_TRACE_CONTROL_STOP);
    reset_props();
    if (StartTraceW(&session, SESSION, &props.p) != ERROR_SUCCESS) { session = 0; return; }
    EnableTraceEx2(session, &dxgi, EVENT_CONTROL_CODE_ENABLE_PROVIDER, TRACE_LEVEL_INFORMATION, 0, 0, 0, NULL);
    EnableTraceEx2(session, &d3d9, EVENT_CONTROL_CODE_ENABLE_PROVIDER, TRACE_LEVEL_INFORMATION, 0, 0, 0, NULL);

    EVENT_TRACE_LOGFILEW log = {0};
    log.LoggerName = (LPWSTR)SESSION;
    log.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD | PROCESS_TRACE_MODE_RAW_TIMESTAMP;
    log.EventRecordCallback = on_event;
    consumer = OpenTraceW(&log);
    if (consumer != INVALID_PROCESSTRACE_HANDLE) thread = CreateThread(NULL, 0, consume, NULL, 0, NULL);
}

void fps_stop(void) {
    if (session) {
        reset_props();
        ControlTraceW(session, NULL, &props.p, EVENT_TRACE_CONTROL_STOP);
    }
    if (consumer != INVALID_PROCESSTRACE_HANDLE) CloseTrace(consumer);
    if (thread) {
        WaitForSingleObject(thread, 3000);
        CloseHandle(thread);
    }
}

void fps_sample(DWORD pid, Metric *fps, Metric *frametime) {
    static double ms;
    static ULONGLONG updated;
    AcquireSRWLockExclusive(&lock);
    if (pid != target) {
        target = pid;
        frames = 0;
        updated = 0;
    } else if (frames > 1 && last > first) {
        ms = (double)(last - first) * 1000.0 / (double)frequency / (frames - 1);
        updated = GetTickCount64();
        first = last;
        frames = 1;
    }
    ReleaseSRWLockExclusive(&lock);
    if (updated && GetTickCount64() - updated < 2500 && ms > 0) {
        *fps = (Metric){ true, 1000.0 / ms };
        *frametime = (Metric){ true, ms };
    }
}
