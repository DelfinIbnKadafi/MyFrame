# Metrics

| Metric | Source strategy | Notes |
|---|---|---|
| FPS | Present-event collection | Refresh rate is not FPS. |
| Frametime | Present-event collection | Report in milliseconds. |
| CPU usage | Windows system times | System-wide utilization. |
| CPU temperature | LibreHardwareMonitor sensor helper | Prefer package/die sensor; unavailable sensors remain `N/A`. |
| GPU inventory | DXGI adapter enumeration | Keep adapter identity and integrated/discrete classification per device. |
| GPU usage | LibreHardwareMonitor sensor helper | One reading per adapter; never merge iGPU and dGPU values. |
| GPU temperature | LibreHardwareMonitor sensor helper | Sensor and driver support varies by hardware. |
| RAM usage | Windows memory APIs | Distinguish system memory from process working set. |

## Data quality

- Include validity and availability state for optional metrics.
- Keep units explicit and record sampling timestamps.
- Avoid presenting stale readings as current.
- Never silently substitute one metric for another.

Sampling intervals should be configurable by subsystem. FPS collection, utilization polling, and temperature polling do not need identical intervals.
