# Tests

Reserved for unit and integration tests.

Planned coverage:

- Configuration parsing and defaults
- Metric validity and unit conversion
- DXGI adapter enumeration and integrated/discrete classification
- CPU and GPU sensor-helper protocol parsing
- Metrics snapshot synchronization
- Overlay layout calculations

Manual hardware checks should cover an Intel iGPU, an NVIDIA GTX 850M, and AMD/Intel/NVIDIA adapters where available. Confirm that the helper emits snapshots while its input pipe remains open, hybrid systems show both GPU classes, temperatures respond under load when supported, and unavailable sensors show `N/A` rather than a fabricated zero.
