# Architecture

## Overview

MyFrame separates platform access, hardware data collection, metric aggregation, and overlay rendering.

```text
Windows APIs / PresentMon / Vendor SDKs
                 |
          Hardware backends
                 |
           Metrics manager
                 |
          Metrics snapshot
                 |
       Overlay UI and renderer
                 |
          Direct2D / DirectWrite
```

## Subsystems

- **Core:** lifecycle, configuration, logging, and timing.
- **Overlay:** Win32 window, visibility, placement, input, and render coordination.
- **UI:** text, graph, meter, separator, and sensor-row components.
- **Graphics:** Direct2D and DirectWrite resource management.
- **Metrics:** normalized FPS, frametime, CPU, GPU, memory, and temperature values.
- **Hardware:** CPU/GPU identification and vendor sensor backends.
- **Platform:** Windows performance counters, process information, and startup integration.
- **Settings:** user configuration and hotkeys.

## Threading

Sensor polling must not block the render thread. Publish a consistent metrics snapshot using an explicit synchronization strategy. Never share mutable sensor structures across threads without synchronization.

## GPU backend contract

Vendor backends expose capability detection and supported readings through a common interface. Unsupported values remain unavailable.

## Rendering

Direct2D handles shapes and graphs; DirectWrite handles text. Device-loss handling and resource recreation are required.
