// FluidSimulationGL.cpp
// Exported C API — OpenGL 3.3 Core backend.
// GLFW statically linked (vcpkg x64-windows-static). Zero extra runtime deps.

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

// IFluidSimulation.h must come BEFORE gl_core.hpp (which pulls GLFW/windows.h)
// so FluidHandle and FLUID_API are defined before the GL headers redeclare them.
#include "IFluidSimulation.h"

// gl_core.hpp includes GLFW which includes windows.h — keep it after IFluidSimulation.h
#include "gl_core.hpp"
#include "FluidSimulation.hpp"

#include <windows.h>
#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Extra GL 3.0+ constants / types not in gl_core.hpp
// ---------------------------------------------------------------------------
#ifndef GL_PIXEL_PACK_BUFFER
#  define GL_PIXEL_PACK_BUFFER 0x88EB
#endif
#ifndef GL_STREAM_READ
#  define GL_STREAM_READ 0x88E1
#endif
#ifndef GL_MAP_READ_BIT
#  define GL_MAP_READ_BIT 0x0001
#endif
#ifndef GL_BGRA_EXT
#  define GL_BGRA_EXT 0x80E1
#endif

using PFNGLMAPBUFFERRANGEPROC = void* (__stdcall*)(GLenum, ptrdiff_t, ptrdiff_t, GLbitfield);
using PFNGLUNMAPBUFFERPROC    = GLboolean(__stdcall*)(GLenum);

static PFNGLMAPBUFFERRANGEPROC  s_glMapBufferRange = nullptr;
static PFNGLUNMAPBUFFERPROC     s_glUnmapBuffer    = nullptr;

// ---------------------------------------------------------------------------
// Context state
// ---------------------------------------------------------------------------
struct FluidGLCtx
{
    HWND        hwnd      = nullptr;
    HDC         hostDC    = nullptr;
    int         width     = 1;
    int         height    = 1;

    GLFWwindow* window    = nullptr;

    GLuint      pbo       = 0;
    std::vector<uint8_t> pixels;

    std::unique_ptr<FluidSimulation> sim;
};

static FluidGLCtx* ctx(FluidHandle h) { return static_cast<FluidGLCtx*>(h); }

// ---------------------------------------------------------------------------
// GLFW one-time init
// ---------------------------------------------------------------------------
static bool s_glfwInited = false;
static bool ensureGLFW()
{
    if (s_glfwInited) return true;
    glfwSetErrorCallback([](int code, const char* msg) {
        OutputDebugStringA(("GLFW " + std::to_string(code) + ": " + msg + "\n").c_str());
    });
    s_glfwInited = (glfwInit() == GLFW_TRUE);
    return s_glfwInited;
}

// ---------------------------------------------------------------------------
// PBO helpers
// ---------------------------------------------------------------------------
static void allocPBO(FluidGLCtx* c)
{
    int sz = c->width * c->height * 4;
    c->pixels.assign(static_cast<size_t>(sz), 0);
    if (c->pbo) { glDeleteBuffers(1, &c->pbo); c->pbo = 0; }
    glGenBuffers(1, &c->pbo);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, c->pbo);
    glBufferData(GL_PIXEL_PACK_BUFFER, sz, nullptr, GL_STREAM_READ);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
}

static void blitToHwnd(FluidGLCtx* c)
{
    if (!c->hostDC || !c->pbo) return;

    // Kick off async read into PBO
    glBindBuffer(GL_PIXEL_PACK_BUFFER, c->pbo);
    glReadPixels(0, 0, c->width, c->height, GL_BGRA_EXT, GL_UNSIGNED_BYTE, nullptr);

    void* ptr = s_glMapBufferRange
        ? s_glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, c->width * c->height * 4, GL_MAP_READ_BIT)
        : nullptr;

    if (ptr)
    {
        // Flip vertically: GL origin = bottom-left, GDI = top-left
        int stride = c->width * 4;
        uint8_t* src = static_cast<uint8_t*>(ptr);
        for (int row = 0; row < c->height; ++row)
            memcpy(c->pixels.data() + row * stride,
                   src + (c->height - 1 - row) * stride,
                   stride);
        if (s_glUnmapBuffer) s_glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
    }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

    // GDI blit (DIB, bottom-up height already corrected)
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = c->width;
    bmi.bmiHeader.biHeight      = c->height;
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    SetDIBitsToDevice(c->hostDC,
        0, 0, c->width, c->height,
        0, 0, 0, c->height,
        c->pixels.data(), &bmi, DIB_RGB_COLORS);
}

// ---------------------------------------------------------------------------
// Exports
// ---------------------------------------------------------------------------
extern "C" {

FLUID_API FluidHandle fluidCreate(HWND hwnd, int width, int height)
{
    if (!hwnd || !ensureGLFW()) return nullptr;

    RECT rc{};
    GetClientRect(hwnd, &rc);
    int w = (rc.right  > rc.left) ? (int)(rc.right  - rc.left) : std::max(1, width);
    int h = (rc.bottom > rc.top)  ? (int)(rc.bottom - rc.top)  : std::max(1, height);

    auto* c = new (std::nothrow) FluidGLCtx();
    if (!c) return nullptr;
    c->hwnd   = hwnd;
    c->width  = w;
    c->height = h;
    c->hostDC = GetDC(hwnd);

    // Hidden GLFW window (off-screen) owns the GL context
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE,      GLFW_FALSE);
    glfwWindowHint(GLFW_FOCUSED,      GLFW_FALSE);
    glfwWindowHint(GLFW_DOUBLEBUFFER, GLFW_TRUE);

    c->window = glfwCreateWindow(w, h, "FluidGL_Offscreen", nullptr, nullptr);
    if (!c->window) {
        ReleaseDC(hwnd, c->hostDC);
        delete c;
        return nullptr;
    }

    glfwMakeContextCurrent(c->window);
    glfwSwapInterval(0);

    if (!initOpenGL33()) {
        glfwDestroyWindow(c->window);
        ReleaseDC(hwnd, c->hostDC);
        delete c;
        return nullptr;
    }

    // Load extra procs (PBO map/unmap — core 3.0)
    s_glMapBufferRange = reinterpret_cast<PFNGLMAPBUFFERRANGEPROC>(
        glfwGetProcAddress("glMapBufferRange"));
    s_glUnmapBuffer    = reinterpret_cast<PFNGLUNMAPBUFFERPROC>(
        glfwGetProcAddress("glUnmapBuffer"));

    allocPBO(c);

    try { c->sim = std::make_unique<FluidSimulation>(w, h); }
    catch (...) {
        glfwDestroyWindow(c->window);
        ReleaseDC(hwnd, c->hostDC);
        delete c;
        return nullptr;
    }

    return c;
}

FLUID_API void fluidDestroy(FluidHandle h)
{
    auto* c = ctx(h); if (!c) return;
    if (c->window) {
        glfwMakeContextCurrent(c->window);
        if (c->pbo) glDeleteBuffers(1, &c->pbo);
        c->sim.reset();
        glfwDestroyWindow(c->window);
    }
    if (c->hostDC) ReleaseDC(c->hwnd, c->hostDC);
    delete c;
}

FLUID_API void fluidResize(FluidHandle h, int w, int h2)
{
    auto* c = ctx(h); if (!c) return;
    w  = std::max(1, w);
    h2 = std::max(1, h2);
    if (c->width == w && c->height == h2) return;
    c->width = w; c->height = h2;
    if (c->window) {
        glfwMakeContextCurrent(c->window);
        glfwSetWindowSize(c->window, w, h2);
        allocPBO(c);
        c->sim->resize(w, h2);
    }
}

FLUID_API void fluidFrame(FluidHandle h, float dt)
{
    auto* c = ctx(h); if (!c || !c->window) return;
    glfwMakeContextCurrent(c->window);

    glViewport(0, 0, (GLsizei)c->width, (GLsizei)c->height);
    c->sim->update(dt);
    c->sim->render();
    glfwSwapBuffers(c->window);

    blitToHwnd(c);
    glfwPollEvents();
}

FLUID_API void fluidPointerDown(FluidHandle h, float nx, float ny)
{
    auto* c = ctx(h); if (!c) return;
    // GL solver expects pixel coords; ny is normalised top-down so flip y
    c->sim->onPointerDown(nx * c->width, (1.0 - ny) * c->height);
}
FLUID_API void fluidPointerMove(FluidHandle h, float nx, float ny)
{
    auto* c = ctx(h); if (!c) return;
    c->sim->onPointerMove(nx * c->width, (1.0 - ny) * c->height);
}
FLUID_API void fluidPointerUp(FluidHandle h)
{
    auto* c = ctx(h); if (!c) return;
    c->sim->onPointerUp();
}
FLUID_API void fluidSplats(FluidHandle h, int count)
{
    auto* c = ctx(h); if (!c) return;
    if (c->window) glfwMakeContextCurrent(c->window);
    c->sim->multipleSplats(count);
}
FLUID_API void fluidClear(FluidHandle h)
{
    auto* c = ctx(h); if (!c) return;
    if (c->window) glfwMakeContextCurrent(c->window);
    c->sim->clear();
}
FLUID_API void fluidPause(FluidHandle h, int pause)
{
    auto* c = ctx(h); if (!c) return;
    if (pause == -1) c->sim->togglePause();
    else             c->sim->config().paused = (pause != 0);
}
FLUID_API FluidConfig* fluidConfig(FluidHandle h)
{
    auto* c = ctx(h); if (!c) return nullptr;
    return &c->sim->config();
}

} // extern "C"
