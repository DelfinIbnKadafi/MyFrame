# Metrics

| Metric | Source strategy | Notes |
|---|---|---|
| FPS | PresentMon integration | Requires present-event collection; refresh rate is not FPS. |
| Frametime | PresentMon integration | Report in milliseconds. |
| CPU usage | Windows PDH/performance counters | Define system-wide vs process-specific. |
| CPU temperature | Supported sensor backend | Not universally exposed by Windows. |
| GPU usage | Windows GPU counters, vendor fallback | Select the correct adapter and engine. |
| GPU temperature | Vendor backend | Availability varies by hardware and driver. |
| RAM usage | Windows memory APIs | Distinguish system memory from process working set. |
| Clock readings | Vendor/platform backend | Display only when supported. |

## Data quality

- Include validity and availability state for optional metrics.
- Keep units explicit and record sampling timestamps.
- Avoid presenting stale readings as current.
- Never silently substitute one metric for another.

Sampling intervals should be configurable by subsystem. FPS collection, utilization polling, and temperature polling do not need identical intervals.
