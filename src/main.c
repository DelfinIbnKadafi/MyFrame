#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "overlay/overlay.h"

int WINAPI wWinMain(
    HINSTANCE instance,
    HINSTANCE previous_instance,
    PWSTR command_line,
    int show_command
) {
    (void)previous_instance;
    (void)command_line;
    (void)show_command;
    return overlay_run(instance);
}
