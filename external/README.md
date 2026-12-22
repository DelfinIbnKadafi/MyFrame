# External Dependencies

The sensor helper uses the pinned NuGet dependency `LibreHardwareMonitorLib` 0.9.6 (MPL-2.0). CMake publishes it as a self-contained helper executable; no global .NET runtime is required to run the installed application.

The helper is built from `sensor-helper/` and its package is restored by `dotnet publish`. Keep its MPL license and package attribution with any redistributed installer.
