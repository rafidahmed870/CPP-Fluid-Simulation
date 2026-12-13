// FluidBackend.cs
// Runtime loader for FluidSimulationDX.dll or FluidSimulationGL.dll.
// Both DLLs export the same 11 C functions; we resolve them via
// LoadLibrary + GetProcAddress so the caller can swap backends at startup
// without relinking.

using System;
using System.IO;
using System.Runtime.InteropServices;

namespace NativeView
{
    /// <summary>Which native backend DLL to load.</summary>
    public enum FluidBackendKind { DirectX, OpenGL }

    /// <summary>
    /// Thin managed wrapper around the shared fluid C API.
    /// Dispose() destroys the simulation and frees the DLL.
    /// </summary>
    public sealed class FluidBackend : IDisposable
    {
        // ------------------------------------------------------------------ //
        // Delegate types matching IFluidSimulation.h                          //
        // ------------------------------------------------------------------ //
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate IntPtr  D_Create     (IntPtr hwnd, int w, int h);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void    D_Destroy    (IntPtr h);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void    D_Resize     (IntPtr h, int w, int h2);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void    D_Frame      (IntPtr h, float dt);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void    D_PointerDown(IntPtr h, float nx, float ny);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void    D_PointerMove(IntPtr h, float nx, float ny);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void    D_PointerUp  (IntPtr h);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void    D_Splats     (IntPtr h, int count);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void    D_Clear      (IntPtr h);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void    D_Pause      (IntPtr h, int pause);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate IntPtr  D_Config     (IntPtr h);

        // ------------------------------------------------------------------ //
        // Native kernel32 helpers                                             //
        // ------------------------------------------------------------------ //
        [DllImport("kernel32", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern IntPtr LoadLibraryW(string path);
        [DllImport("kernel32", SetLastError = true)]
        private static extern bool   FreeLibrary(IntPtr hModule);
        [DllImport("kernel32", CharSet = CharSet.Ansi, ExactSpelling = true, SetLastError = true)]
        private static extern IntPtr GetProcAddress(IntPtr hModule, string procName);

        // ------------------------------------------------------------------ //
        // Fields                                                              //
        // ------------------------------------------------------------------ //
        private IntPtr _module   = IntPtr.Zero;
        private IntPtr _handle   = IntPtr.Zero;   // FluidHandle returned by fluidCreate
        private bool   _disposed = false;

        private D_Create      _create;
        private D_Destroy     _destroy;
        private D_Resize      _resize;
        private D_Frame       _frame;
        private D_PointerDown _pointerDown;
        private D_PointerMove _pointerMove;
        private D_PointerUp   _pointerUp;
        private D_Splats      _splats;
        private D_Clear       _clear;
        private D_Pause       _pause;
        private D_Config      _config;

        public FluidBackendKind Kind { get; }

        // ------------------------------------------------------------------ //
        // Constructor                                                         //
        // ------------------------------------------------------------------ //
        public FluidBackend(FluidBackendKind kind, string binDir = null)
        {
            Kind = kind;
            string dir = binDir ?? AppDomain.CurrentDomain.BaseDirectory;
            string dll = kind == FluidBackendKind.DirectX
                ? "FluidSimulationDX.dll"
                : "FluidSimulationGL.dll";

            string fullPath = Path.Combine(dir, dll);
            if (!File.Exists(fullPath))
                throw new FileNotFoundException($"Backend DLL not found: {fullPath}");

            _module = LoadLibraryW(fullPath);
            if (_module == IntPtr.Zero)
                throw new Exception($"LoadLibrary failed for {dll}: error {Marshal.GetLastWin32Error()}");

            _create      = GetProc<D_Create>     ("fluidCreate");
            _destroy     = GetProc<D_Destroy>    ("fluidDestroy");
            _resize      = GetProc<D_Resize>     ("fluidResize");
            _frame       = GetProc<D_Frame>      ("fluidFrame");
            _pointerDown = GetProc<D_PointerDown>("fluidPointerDown");
            _pointerMove = GetProc<D_PointerMove>("fluidPointerMove");
            _pointerUp   = GetProc<D_PointerUp>  ("fluidPointerUp");
            _splats      = GetProc<D_Splats>     ("fluidSplats");
            _clear       = GetProc<D_Clear>      ("fluidClear");
            _pause       = GetProc<D_Pause>      ("fluidPause");
            _config      = GetProc<D_Config>     ("fluidConfig");
        }

        private T GetProc<T>(string name) where T : Delegate
        {
            IntPtr p = GetProcAddress(_module, name);
            if (p == IntPtr.Zero)
                throw new EntryPointNotFoundException(
                    $"Could not find '{name}' in {Kind} DLL.");
            return Marshal.GetDelegateForFunctionPointer<T>(p);
        }

        // ------------------------------------------------------------------ //
        // Public API                                                          //
        // ------------------------------------------------------------------ //
        /// <summary>Initialises the renderer for the given HWND.</summary>
        public bool Init(IntPtr hwnd, int width, int height)
        {
            _handle = _create(hwnd, width, height);
            return _handle != IntPtr.Zero;
        }

        public void Resize(int w, int h)
        {
            if (_handle != IntPtr.Zero) _resize(_handle, w, h);
        }

        /// <summary>Advances the simulation and presents one frame.</summary>
        public void Frame(float dt)
        {
            if (_handle != IntPtr.Zero) _frame(_handle, dt);
        }

        public void PointerDown(float nx, float ny)
        {
            if (_handle != IntPtr.Zero) _pointerDown(_handle, nx, ny);
        }

        public void PointerMove(float nx, float ny)
        {
            if (_handle != IntPtr.Zero) _pointerMove(_handle, nx, ny);
        }

        public void PointerUp()
        {
            if (_handle != IntPtr.Zero) _pointerUp(_handle);
        }

        public void AddSplats(int count = 8)
        {
            if (_handle != IntPtr.Zero) _splats(_handle, count);
        }

        public void Clear()
        {
            if (_handle != IntPtr.Zero) _clear(_handle);
        }

        /// <summary>pause=1 pause, pause=0 resume, pause=-1 toggle.</summary>
        public void SetPause(int pause)
        {
            if (_handle != IntPtr.Zero) _pause(_handle, pause);
        }

        /// <summary>Returns a pointer to the native FluidConfig struct.</summary>
        public IntPtr GetConfigPtr()
        {
            return _handle != IntPtr.Zero ? _config(_handle) : IntPtr.Zero;
        }

        // ------------------------------------------------------------------ //
        // IDisposable                                                         //
        // ------------------------------------------------------------------ //
        public void Dispose()
        {
            if (_disposed) return;
            _disposed = true;

            if (_handle != IntPtr.Zero)
            {
                _destroy(_handle);
                _handle = IntPtr.Zero;
            }
            if (_module != IntPtr.Zero)
            {
                FreeLibrary(_module);
                _module = IntPtr.Zero;
            }
        }
    }

    // ------------------------------------------------------------------ //
    // Mirrored FluidConfig layout (matches FluidConfig.hpp)              //
    // ------------------------------------------------------------------ //
    [StructLayout(LayoutKind.Sequential)]
    public struct FluidConfig
    {
        public int   simResolution;
        public int   dyeResolution;
        public float densityDissipation;
        public float velocityDissipation;
        public float pressure;
        public int   pressureIterations;
        public float curl;
        public float splatRadius;
        public float splatForce;

        [MarshalAs(UnmanagedType.I1)] public bool shading;
        [MarshalAs(UnmanagedType.I1)] public bool colorful;
        public float colorUpdateSpeed;
        [MarshalAs(UnmanagedType.I1)] public bool paused;

        public float backColorR;
        public float backColorG;
        public float backColorB;

        [MarshalAs(UnmanagedType.I1)] public bool bloom;
        public int   bloomIterations;
        public int   bloomResolution;
        public float bloomIntensity;
        public float bloomThreshold;
        public float bloomSoftKnee;

        [MarshalAs(UnmanagedType.I1)] public bool sunrays;
        public int   sunraysResolution;
        public float sunraysWeight;
    }
}
