# C++ Fluid Simulation

A real-time 2D fluid simulation for Windows, implemented in C++20 and available with Direct3D 11 and OpenGL 3.3 rendering backends.

The native backends expose a shared C ABI and are compiled as Windows DLLs. The included C#/.NET WinForms application is one host implementation, but the simulation can also be integrated into another Windows UI framework or language that supports calling native DLL functions and supplying a Win32 `HWND`.

<p align="center">
  <img width="400" height="225" alt="fluid-classic-neon-slow-400x225" src="https://github.com/user-attachments/assets/87c35cc2-1caf-4cbc-931c-56578407bdaa" />
</p>

<p align="center">
  <img alt="License: MIT" src="https://img.shields.io/badge/License-MIT-cyan.svg" />
  <img alt="Platform: Windows" src="https://img.shields.io/badge/Platform-Windows-0078D4.svg" />
  <img alt="C++: 20" src="https://img.shields.io/badge/C%2B%2B-20-00599C.svg" />
</p>

## Features

- Real-time fluid and dye motion with configurable simulation and color detail
- Direct3D 11 and OpenGL 3.3 backends with runtime backend switching
- Mouse/touch-style fluid interaction
- Live controls for velocity, pressure, curl, splat size, and dye behavior
- Bloom glow and sun-ray post-processing
- Quick presets, random splats, pause/resume, reset, and clear commands
- Native C ABI for integration from C-compatible languages and frameworks

## Requirements

- Windows 10 or Windows 11
- Visual Studio with:
  - Desktop development with C++
  - .NET desktop development
  - MSVC C++20 toolset
- x64 build configuration
- GLFW 3.3 for the OpenGL backend, installed as a static x64 package through vcpkg

The OpenGL project currently expects GLFW at `C:\vcpkg-master\packages\glfw3_x64-windows-static`.

## Build

1. Clone the repository.
2. Open `Fluid-Simulation.slnx` in Visual Studio.
3. Select **Release** and **x64**.
4. Install the GLFW static package if building the OpenGL backend:

   ```powershell
   vcpkg install glfw3:x64-windows-static
   ```

5. Build the solution, or build the three projects individually.
6. Set `NativeView` as the startup project and run it.

The Direct3D 11 backend uses `d3d11.lib`, `d3dcompiler.lib`, and `dxgi.lib`. The OpenGL backend uses the self-contained OpenGL 3.3 loader and a static GLFW library.

## Controls

| Action | Control |
| --- | --- |
| Add fluid/dye | Move the mouse over the render area |
| Add random splats | `Space` |
| Pause or resume | `P` |
| Clear the simulation | `C` |
| Reset configuration | `R` |

The settings panel also provides live controls for both rendering backends and all simulation effects.

## Native Integration

The native backends are designed to be host-framework-independent: they render into a Win32 window handle supplied by the host application. Both DLLs export the same functions, so a host can select Direct3D 11 or OpenGL 3.3 at runtime.

Languages such as C#, Python, and Rust can use the interface through native interop or FFI when running on Windows. Integration requires passing the host framework's underlying Win32 `HWND`, matching the exported calling convention and data layout, and loading the matching 64-bit DLL with its native dependencies.

Both native DLLs export:

- `fluidCreate`, `fluidDestroy`, and `fluidResize`
- `fluidFrame`
- `fluidPointerDown`, `fluidPointerMove`, and `fluidPointerUp`
- `fluidSplats`, `fluidClear`, and `fluidPause`
- `fluidConfig`

The interface is declared in `IFluidSimulation.h`. `FluidBackend.cs` demonstrates runtime DLL loading and interop from C#. This design makes cross-language integration possible on Windows, but it is not currently platform-independent because the API and backends use Win32 handles and Windows graphics APIs.

## License

This project is licensed under the [MIT License](LICENSE).
