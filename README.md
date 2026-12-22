# MyFrame

A lightweight native Windows performance-monitoring overlay inspired by MSI Afterburner and RivaTuner Statistics Server.

![Image](image.png)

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
- One of:
  - Visual Studio 2022 with Desktop development with C++ and the Windows SDK
  - MSYS2 UCRT64 with GCC, CMake, and Ninja
- CMake 3.20+
- .NET 10 SDK for the hardware sensor helper
- Inno Setup 6 for packaging

## Build

### Visual Studio

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

### MSYS2 UCRT64

Open the **MSYS2 UCRT64** terminal and install the required packages:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

From the repository directory, configure and build with Ninja:

If `build` was configured with Visual Studio or another generator, clear it
before switching to Ninja:

```bash
rm -rf build
```

Then configure and build:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Both build methods output `build/MyFrame.exe`. The `build` directory is tied to
its compiler and generator, so clear it as shown above only when switching from
Visual Studio to MSYS2. This deletes the previous generated build files and
executable. The `scripts/build.bat` helper is for Visual Studio; run the
commands above in the UCRT64 terminal for MSYS2.

## Usage

- `Alt + R` shows or hides the overlay, `Ctrl + Alt + Q` quits, drag to move.
- The installer requests administrator approval, then registers and launches MyFrame through a highest-privilege scheduled task. It runs with highest privileges again when you sign in. Disable the startup option during installation to opt out. Uninstalling MyFrame removes the scheduled task.
- Settings are in `myframe.ini` next to the executable (written on exit; edit while closed): `x`, `y`, `opacity` (20-100), `click_through`, `show_fps`, `show_cpu`, `show_gpu`, `show_ram`, `interval_ms`.
- The overlay shows CPU usage and temperature, followed by separate usage and temperature rows for detected integrated and discrete GPUs. Sensor availability depends on the device and driver; unavailable values display as `N/A`.
- FPS needs administrator rights (ETW) and covers DXGI and D3D9 apps only, not Vulkan or OpenGL.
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
