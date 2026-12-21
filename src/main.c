#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int WINAPI wWinMain(
    HINSTANCE instance,
    HINSTANCE previous_instance,
    PWSTR command_line,
    int show_command
) {
    (void)instance;
    (void)previous_instance;
    (void)command_line;
    (void)show_command;

    MessageBoxW(
        NULL,
        L"MyFrame scaffold is ready. Overlay implementation is not available yet.",
        L"MyFrame",
        MB_OK | MB_ICONINFORMATION
    );

    return 0;
}
