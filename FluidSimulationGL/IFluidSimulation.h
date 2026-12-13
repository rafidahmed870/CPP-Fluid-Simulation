// IFluidSimulation.h
// Shared exported C API — identical signatures for both FluidSimulationDX.dll
// and FluidSimulationGL.dll so NativeView can LoadLibrary-swap backends.
#pragma once

#include "FluidConfig.hpp"
#include <windows.h>

#ifdef FLUIDSIMULATIONGL_EXPORTS
#define FLUID_API __declspec(dllexport)
#else
#define FLUID_API __declspec(dllimport)
#endif

using FluidHandle = void*;

extern "C" {
    // Lifecycle
    FLUID_API FluidHandle fluidCreate     (HWND hwnd, int width, int height);
    FLUID_API void        fluidDestroy    (FluidHandle h);
    FLUID_API void        fluidResize     (FluidHandle h, int width, int height);

    // Per-frame
    FLUID_API void        fluidFrame      (FluidHandle h, float dt);

    // Input (normalised [0,1] coords)
    FLUID_API void        fluidPointerDown(FluidHandle h, float nx, float ny);
    FLUID_API void        fluidPointerMove(FluidHandle h, float nx, float ny);
    FLUID_API void        fluidPointerUp  (FluidHandle h);

    // Commands
    FLUID_API void        fluidSplats     (FluidHandle h, int count);
    FLUID_API void        fluidClear      (FluidHandle h);
    FLUID_API void        fluidPause      (FluidHandle h, int pause); // 1=pause 0=resume -1=toggle

    // Live config (edit the returned struct between frames)
    FLUID_API FluidConfig* fluidConfig    (FluidHandle h);
}
