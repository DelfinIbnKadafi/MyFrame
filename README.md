# MyFrame

A lightweight native Windows performance-monitoring overlay inspired by MSI Afterburner and RivaTuner Statistics Server.

## Project status

Core overlay implemented; not yet verified on real hardware.

- **Target:** Windows 10 and Windows 11
- **Language:** C11
- **Graphics:** Direct2D + DirectWrite
- **Build:** CMake
- **Installer:** Inno Setup 6

## Planned features

- Compact, always-on-top in-game overlay
- Global `Alt + R` visibility hotkey
- FPS and frametime monitoring
- CPU/GPU utilization and supported temperatures
- RAM usage and available clock readings
- NVIDIA, AMD, and Intel backend architecture
- Configurable position, opacity, and visible metrics

## Requirements

- Windows 10 or Windows 11
- Visual Studio 2022 with Desktop development with C++
- CMake 3.20+
- Windows SDK
- Inno Setup 6 for packaging

## Build

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

## Usage

- `Alt + R` shows or hides the overlay, `Ctrl + Alt + Q` quits, drag to move.
- Settings are in `myframe.ini` next to the executable (written on exit; edit while closed): `x`, `y`, `opacity` (20-100), `click_through`, `show_fps`, `show_cpu`, `show_gpu`, `show_ram`, `interval_ms`.
- FPS needs administrator rights (ETW) and covers DXGI and D3D9 apps only, not Vulkan or OpenGL.
- GPU temperature and clock are NVIDIA only. CPU temperature is not implemented.
- Use borderless or windowed mode; exclusive fullscreen can hide the overlay.

## Layout

- `src/`: application source
- `include/`: headers
- `docs/`: architecture and development documentation
- `resources/`: application assets
- `installer/`: Inno Setup definition
- `tests/`: test plans and future tests
- `scripts/`: build and packaging helpers
- `external/`: third-party SDKs and dependencies

## Design principles

1. Keep hardware polling separate from rendering.
2. Never block the render loop on sensor reads.
3. Represent unsupported readings as unavailable, not guessed values.
4. Hide vendor-specific APIs behind a common backend interface.
5. Keep the overlay readable and low-overhead.

## License

MIT. See [LICENSE](LICENSE).
