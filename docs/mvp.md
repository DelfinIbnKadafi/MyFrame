# Minimal Overlay MVP

## Implemented

- Native Win32 overlay window
- Always-on-top tool window
- Global `Alt + Shift + S` visibility toggle
- Compact dark monitoring layout
- System CPU utilization via `GetSystemTimes`
- Physical RAM usage via `GlobalMemoryStatusEx`
- One-second refresh interval

## Not implemented yet

- FPS and frametime
- CPU temperature
- GPU utilization and temperature
- Configurable layout controls
- Direct2D rendering

Unavailable metrics are shown as `N/A`; no placeholder values are fabricated.

## Renderer note

This bootstrap MVP uses Win32 GDI for the first functional overlay because it has no additional runtime dependency and keeps the initial implementation small. Direct2D remains the planned renderer after basic behavior and metric collection are validated.

## Limitations

- CPU utilization is system-wide.
- The first CPU sample initializes counters; a valid percentage appears after the next sample.
- Temperatures require a supported sensor backend.
- FPS requires present-event instrumentation such as PresentMon.
- GPU utilization requires a supported Windows GPU counter or vendor backend.
