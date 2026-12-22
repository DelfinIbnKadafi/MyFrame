# Compatibility

## Operating systems

- Windows 10
- Windows 11

The project uses Win32, Direct2D, and DirectWrite. Minimum Windows build and SDK requirements must be verified during implementation and CI testing.

## GPU vendors

GPU detection uses DXGI and identifies adapters by vendor and device description. Temperature and load readings use LibreHardwareMonitor:

- NVIDIA
- AMD
- Intel

The integrated/discrete label is inferred from adapter description and dedicated video memory. It is not guaranteed to be correct for every hybrid or unusual adapter. Sensor availability also depends on the model, driver, and required hardware access; unsupported readings remain `N/A`.

CPU temperature is obtained from the CPU sensors exposed by LibreHardwareMonitor. Windows does not provide one universal CPU temperature API.
Some sensor access depends on elevated permissions; the installer-created startup task runs with highest privileges.

## Graceful degradation

If a sensor or vendor API is unavailable, MyFrame should continue running and omit the reading or show `N/A`.
