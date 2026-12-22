#include "app.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SENSOR_LINE_CAPACITY 2048

static HANDLE helper_process;
static HANDLE helper_input;
static HANDLE helper_output;
static char line[SENSOR_LINE_CAPACITY];
static size_t line_length;
static SensorSnapshot pending;
static SensorSnapshot latest;
static bool in_snapshot;
static bool has_snapshot;
static ULONGLONG latest_tick;

static void debug_error(const wchar_t *operation, DWORD error) {
    wchar_t message[256];
    swprintf(message, sizeof(message) / sizeof(message[0]),
             L"MyFrame sensor helper: %ls failed (%lu).\n", operation, error);
    OutputDebugStringW(message);
}

bool sensor_bridge_start(void) {
    SECURITY_ATTRIBUTES security = { sizeof(security), NULL, TRUE };
    HANDLE output_read = NULL, output_write = NULL;
    HANDLE input_read = NULL, input_write = NULL;
    wchar_t module_path[MAX_PATH], application_dir[MAX_PATH];
    wchar_t helper_path[MAX_PATH * 2], command_line[MAX_PATH * 2];
    STARTUPINFOW startup = {0};
    PROCESS_INFORMATION process = {0};

    memset(&pending, 0, sizeof(pending));
    memset(&latest, 0, sizeof(latest));
    line_length = 0;
    in_snapshot = false;
    has_snapshot = false;
    latest_tick = 0;

    if (!CreatePipe(&output_read, &output_write, &security, 0) ||
        !CreatePipe(&input_read, &input_write, &security, 0)) {
        debug_error(L"CreatePipe", GetLastError());
        goto failed;
    }
    if (!SetHandleInformation(output_read, HANDLE_FLAG_INHERIT, 0) ||
        !SetHandleInformation(input_write, HANDLE_FLAG_INHERIT, 0)) {
        debug_error(L"SetHandleInformation", GetLastError());
        goto failed;
    }

    DWORD length = GetModuleFileNameW(NULL, module_path, MAX_PATH);
    if (!length || length >= MAX_PATH) {
        debug_error(L"GetModuleFileNameW", GetLastError());
        goto failed;
    }
    wchar_t *slash = wcsrchr(module_path, L'\\');
    if (!slash) {
        debug_error(L"resolve application directory", ERROR_INVALID_NAME);
        goto failed;
    }
    *slash = L'\0';
    if (wcsncpy_s(application_dir, MAX_PATH, module_path, _TRUNCATE) != 0 ||
        swprintf_s(helper_path, MAX_PATH * 2,
                   L"%ls\\sensor-helper\\MyFrame.SensorHelper.exe", application_dir) < 0 ||
        swprintf_s(command_line, MAX_PATH * 2, L"\"%ls\"", helper_path) < 0) {
        debug_error(L"build helper path", ERROR_INSUFFICIENT_BUFFER);
        goto failed;
    }

    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = input_read;
    startup.hStdOutput = output_write;
    startup.hStdError = output_write;
    if (!CreateProcessW(helper_path, command_line, NULL, NULL, TRUE,
                        CREATE_NO_WINDOW, NULL, application_dir, &startup, &process)) {
        debug_error(L"CreateProcessW", GetLastError());
        goto failed;
    }

    CloseHandle(input_read);
    CloseHandle(output_write);
    CloseHandle(process.hThread);
    helper_process = process.hProcess;
    helper_input = input_write;
    helper_output = output_read;
    return true;

failed:
    if (output_read) CloseHandle(output_read);
    if (output_write) CloseHandle(output_write);
    if (input_read) CloseHandle(input_read);
    if (input_write) CloseHandle(input_write);
    return false;
}

static Metric parse_metric(const char *text, bool temperature) {
    Metric metric = { false, 0 };
    if (!text || !*text || strcmp(text, "-") == 0) return metric;

    char *end = NULL;
    double value = strtod(text, &end);
    if (end == text || *end || !isfinite(value)) return metric;
    if (temperature ? (value <= 0 || value > 150) : (value < 0 || value > 100)) return metric;
    metric.valid = true;
    metric.value = value;
    return metric;
}

static void parse_line(char *text) {
    if (strcmp(text, "B") == 0) {
        memset(&pending, 0, sizeof(pending));
        in_snapshot = true;
        return;
    }
    if (!in_snapshot) {
        OutputDebugStringA(text);
        OutputDebugStringA("\n");
        return;
    }
    if (strcmp(text, "E") == 0) {
        latest = pending;
        has_snapshot = true;
        latest_tick = GetTickCount64();
        in_snapshot = false;
        return;
    }

    char *fields[5] = { text };
    unsigned field_count = 1;
    for (char *p = text; *p && field_count < 5; p++) {
        if (*p == '\t') {
            *p = '\0';
            fields[field_count++] = p + 1;
        }
    }
    if (strcmp(fields[0], "C") == 0 && field_count == 2) {
        pending.cpu_temp = parse_metric(fields[1], true);
        return;
    }
    if (strcmp(fields[0], "G") == 0 && field_count == 5 &&
        pending.gpu_count < MAX_GPU_ADAPTERS) {
        SensorGpu *gpu = &pending.gpus[pending.gpu_count];
        char *end = NULL;
        unsigned long vendor_id = strtoul(fields[1], &end, 16);
        if (end == fields[1] || *end || vendor_id > 0xFFFF) return;

        gpu->vendor_id = (DWORD)vendor_id;
        if (!MultiByteToWideChar(CP_UTF8, 0, fields[2], -1, gpu->name,
                                 GPU_NAME_CAPACITY))
            return;
        gpu->usage = parse_metric(fields[3], false);
        gpu->temperature = parse_metric(fields[4], true);
        pending.gpu_count++;
        return;
    }

    OutputDebugStringA(text);
    OutputDebugStringA("\n");
}

void sensor_bridge_read(SensorSnapshot *out) {
    if (!out) return;
    if (!helper_output) {
        memset(out, 0, sizeof(*out));
        return;
    }

    for (;;) {
        DWORD available = 0;
        if (!PeekNamedPipe(helper_output, NULL, 0, NULL, &available, NULL)) {
            DWORD error = GetLastError();
            if (error != ERROR_BROKEN_PIPE) debug_error(L"PeekNamedPipe", error);
            CloseHandle(helper_output);
            helper_output = NULL;
            has_snapshot = false;
            break;
        }
        if (!available) break;

        char buffer[4096];
        DWORD to_read = available < sizeof(buffer) ? available : sizeof(buffer);
        DWORD bytes_read = 0;
        if (!ReadFile(helper_output, buffer, to_read, &bytes_read, NULL)) {
            DWORD error = GetLastError();
            if (error != ERROR_BROKEN_PIPE) debug_error(L"ReadFile", error);
            CloseHandle(helper_output);
            helper_output = NULL;
            has_snapshot = false;
            break;
        }
        if (!bytes_read) break;

        for (DWORD i = 0; i < bytes_read; i++) {
            if (buffer[i] == '\n') {
                line[line_length] = '\0';
                if (line_length && line[line_length - 1] == '\r')
                    line[line_length - 1] = '\0';
                parse_line(line);
                line_length = 0;
            } else if (line_length + 1 < sizeof(line)) {
                line[line_length++] = buffer[i];
            } else {
                line_length = 0;
                OutputDebugStringA("MyFrame sensor helper: discarded oversized line.\n");
            }
        }
    }

    if (has_snapshot && GetTickCount64() - latest_tick <= 3000)
        *out = latest;
    else {
        memset(out, 0, sizeof(*out));
        has_snapshot = false;
    }
}

void sensor_bridge_stop(void) {
    if (helper_input) {
        static const char stop[] = "STOP\n";
        DWORD written = 0;
        if (!WriteFile(helper_input, stop, sizeof(stop) - 1, &written, NULL) ||
            written != sizeof(stop) - 1)
            debug_error(L"send stop request", GetLastError());
        CloseHandle(helper_input);
        helper_input = NULL;
    }
    if (helper_process) {
        if (WaitForSingleObject(helper_process, 2000) == WAIT_TIMEOUT) {
            TerminateProcess(helper_process, 1);
            WaitForSingleObject(helper_process, INFINITE);
        }
        CloseHandle(helper_process);
        helper_process = NULL;
    }
    if (helper_output) {
        CloseHandle(helper_output);
        helper_output = NULL;
    }
}
