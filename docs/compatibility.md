# Compatibility

## Operating systems

- Windows 10
- Windows 11

The project uses Win32, Direct2D, and DirectWrite. Minimum Windows build and SDK requirements must be verified during implementation and CI testing.

## GPU vendors

Intended architecture:

- NVIDIA
- AMD
- Intel

Multi-vendor support does not guarantee every sensor is available on every adapter. Availability depends on hardware, driver versions, and vendor APIs.

## Graceful degradation

If a sensor or vendor API is unavailable, MyFrame should continue running and omit the reading or show `N/A`.
