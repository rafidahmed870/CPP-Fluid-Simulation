// FluidSimulationDX.cpp
// Exported C API implementation for the Direct3D 11 fluid backend.
// The DLL owns the D3D11 device, DXGI swap chain, and FluidSimulationDX11.
#include "pch.h"
#include "framework.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "IFluidSimulation.h"
#include "FluidSimulationDX11.hpp"

#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <algorithm>
#include <memory>

// ---------------------------------------------------------------------------
// Context
// ---------------------------------------------------------------------------
struct FluidDXCtx {
    HWND  hwnd    = nullptr;
    int   width   = 1;
    int   height  = 1;

    Microsoft::WRL::ComPtr<ID3D11Device>           device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext>    context;
    Microsoft::WRL::ComPtr<IDXGISwapChain>         swapChain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> backRTV;

    std::unique_ptr<FluidSimulationDX11> sim;
};

static FluidDXCtx* ctx(FluidHandle h) { return static_cast<FluidDXCtx*>(h); }

static bool rebuildRTV(FluidDXCtx* c) {
    c->backRTV.Reset();
    Microsoft::WRL::ComPtr<ID3D11Texture2D> bb;
    if (FAILED(c->swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D),
        reinterpret_cast<void**>(bb.GetAddressOf())))) return false;
    return SUCCEEDED(c->device->CreateRenderTargetView(bb.Get(), nullptr,
        c->backRTV.GetAddressOf()));
}

// ---------------------------------------------------------------------------
// Exports
// ---------------------------------------------------------------------------
extern "C" {

FLUID_API FluidHandle fluidCreate(HWND hwnd, int width, int height) {
    if (!hwnd) return nullptr;

    RECT rc{};
    GetClientRect(hwnd, &rc);
    int w = (rc.right  > rc.left) ? (int)(rc.right  - rc.left) : std::max(1, width);
    int h = (rc.bottom > rc.top)  ? (int)(rc.bottom - rc.top)  : std::max(1, height);

    auto* c = new (std::nothrow) FluidDXCtx();
    if (!c) return nullptr;
    c->hwnd = hwnd; c->width = w; c->height = h;

    // Create device
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1 };
    D3D_FEATURE_LEVEL level{};
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        levels, 2, D3D11_SDK_VERSION, c->device.GetAddressOf(), &level, c->context.GetAddressOf());
    if (FAILED(hr))
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags,
            levels, 2, D3D11_SDK_VERSION, c->device.GetAddressOf(), &level, c->context.GetAddressOf());
    if (FAILED(hr)) { delete c; return nullptr; }

    // Create swap chain
    Microsoft::WRL::ComPtr<IDXGIFactory1> factory;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1),
        reinterpret_cast<void**>(factory.GetAddressOf())))) { delete c; return nullptr; }

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount        = 2;
    sd.BufferDesc.Width   = (UINT)w;
    sd.BufferDesc.Height  = (UINT)h;
    sd.BufferDesc.Format  = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.BufferUsage        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow       = hwnd;
    sd.SampleDesc.Count   = 1;
    sd.Windowed           = TRUE;
    sd.SwapEffect         = DXGI_SWAP_EFFECT_DISCARD;

    if (FAILED(factory->CreateSwapChain(c->device.Get(), &sd, c->swapChain.GetAddressOf())))
        { delete c; return nullptr; }

    if (!rebuildRTV(c)) { delete c; return nullptr; }

    try { c->sim = std::make_unique<FluidSimulationDX11>(c->device.Get(), c->context.Get(), w, h); }
    catch (...) { delete c; return nullptr; }

    return c;
}

FLUID_API void fluidDestroy(FluidHandle h) {
    auto* c = ctx(h); if (!c) return;
    c->sim.reset();
    if (c->context) c->context->ClearState();
    c->backRTV.Reset(); c->swapChain.Reset();
    c->context.Reset(); c->device.Reset();
    delete c;
}

FLUID_API void fluidResize(FluidHandle h, int w, int h2) {
    auto* c = ctx(h); if (!c) return;
    w = std::max(1, w); h2 = std::max(1, h2);
    if (c->width == w && c->height == h2) return;
    c->width = w; c->height = h2;
    c->backRTV.Reset();
    if (SUCCEEDED(c->swapChain->ResizeBuffers(0,(UINT)w,(UINT)h2,DXGI_FORMAT_UNKNOWN,0)))
        rebuildRTV(c);
    c->sim->resize(w, h2);
}

FLUID_API void fluidFrame(FluidHandle h, float dt) {
    auto* c = ctx(h); if (!c || !c->backRTV) return;
    c->sim->update(dt);
    c->sim->render();
    // blit output SRV → backbuffer with a fullscreen copy
    c->sim->blitToBackbuffer(c->backRTV.Get(), c->width, c->height);
    c->swapChain->Present(1, 0);
}

FLUID_API void fluidPointerDown(FluidHandle h, float nx, float ny) {
    auto* c = ctx(h); if (!c) return;
    c->sim->onPointerDown(nx, ny);
}
FLUID_API void fluidPointerMove(FluidHandle h, float nx, float ny) {
    auto* c = ctx(h); if (!c) return;
    c->sim->onPointerMove(nx, ny);
}
FLUID_API void fluidPointerUp(FluidHandle h) {
    auto* c = ctx(h); if (!c) return;
    c->sim->onPointerUp();
}
FLUID_API void fluidSplats(FluidHandle h, int count) {
    auto* c = ctx(h); if (!c) return;
    c->sim->multipleSplats(count);
}
FLUID_API void fluidClear(FluidHandle h) {
    auto* c = ctx(h); if (!c) return;
    c->sim->clear();
}
FLUID_API void fluidPause(FluidHandle h, int pause) {
    auto* c = ctx(h); if (!c) return;
    if (pause == -1) c->sim->togglePause();
    else c->sim->config().paused = (pause != 0);
}
FLUID_API FluidConfig* fluidConfig(FluidHandle h) {
    auto* c = ctx(h); if (!c) return nullptr;
    return &c->sim->config();
}

} // extern "C"
