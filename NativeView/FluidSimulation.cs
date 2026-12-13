// FluidSimulation.cs
// UI Components: © Rafid Ahmed — github.com/rafidahmed870
// Fluid backends: FluidSimulationDX.dll (D3D11) + FluidSimulationGL.dll (GL 3.3)

using System;
using System.Diagnostics;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using NativeView.Components;

namespace NativeView
{
    public partial class FluidSimulation : Form
    {
        // margin + usable width inside settingsPanel (285px wide, no padding)
        private const int ML = 14;
        private const int IW = 251;   // 285 - 14 left - 20 right/scrollbar
        private const int RG = 6;
        private const int SG = 14;

        private FluidBackend  _backend;
        private RafidRenderPanel   _render;
        private System.Windows.Forms.Timer _timer;
        private Stopwatch _sw = Stopwatch.StartNew();
        private long  _last;
        private float _hx = -1, _hy = -1;

        // controls
        private RafidComboBox     _cbBackend;
        private RafidDarkLabel         _lblStatus;
        private RafidTabbedButton _tabSimRes, _tabDyeRes;
        private RafidSlider  _slCurl, _slDensity, _slVelocity, _slPressure, _slPressIter;
        private RafidSlider  _slSplatR, _slSplatF, _slColorSpeed;
        private RafidToggleSwitch _tglShading, _tglColorful, _tglPaused;
        private RafidSlider  _slBgR, _slBgG, _slBgB;
        private RafidToggleSwitch _tglBloom;
        private RafidTabbedButton _tabBloomRes;
        private RafidSlider  _slBloomIter, _slBloomInt, _slBloomThresh, _slBloomKnee;
        private RafidToggleSwitch _tglSunrays;
        private RafidTabbedButton _tabSunRes;
        private RafidSlider  _slSunW;

        public FluidSimulation()
        {
            InitializeComponent();
            Text          = "Fluid Simulation";
            Icon          = SystemIcons.Application;
            MinimumSize   = new Size(960, 600);
            Size          = new Size(1280, 780);
            BackColor     = Color.FromArgb(9, 9, 11);
            StartPosition = FormStartPosition.CenterScreen;

            // Render panel fills left side behind settingsPanel
            _render = new RafidRenderPanel { Dock = DockStyle.Fill, BackColor = Color.Black, Cursor = Cursors.Cross };
            _render.MouseMove  += (s, e) =>
            {
                if (_backend == null || _render.Width <= 0) return;
                float nx = (float)e.X / _render.Width, ny = (float)e.Y / _render.Height;
                if (_hx < 0) _backend.PointerDown(nx, ny); else _backend.PointerMove(nx, ny);
                _hx = nx; _hy = ny;
            };
            _render.MouseLeave += (s, e) => { if (_hx >= 0) _backend?.PointerUp(); _hx = -1; };
            _render.Resize     += (s, e) => _backend?.Resize(_render.Width, _render.Height);
            Controls.Add(_render);
            _render.SendToBack();

            _timer = new System.Windows.Forms.Timer { Interval = 8 };
            _timer.Tick += (s, e) =>
            {
                if (_backend == null) return;
                long now = _sw.ElapsedMilliseconds;
                float dt = Math.Min((now - _last) * 0.001f, 0.05f);
                _last = now;
                PushConfig();
                _backend.Frame(dt);
            };

            KeyPreview = true;
            KeyDown   += (s, e) =>
            {
                switch (e.KeyCode)
                {
                    case Keys.Space: _backend?.AddSplats(10); break;
                    case Keys.P:     _backend?.SetPause(-1);  break;
                    case Keys.C:     _backend?.Clear();        break;
                    case Keys.R:     ResetDefaults();          break;
                }
            };

            PopulateSettings();
        }

        // ── Build settings panel ──────────────────────────────────────────
        private void PopulateSettings()
        {
            int y = 14;

            // Header
            A(L("Fluid Settings",                  11f, true,  Color.FromArgb(250,250,250), y, IW, 24)); y += 26;
            A(L("Real-time simulation & visual effects", 7.5f, false, Color.FromArgb(6,182,212), y, IW, 15)); y += 15 + 4;
            var bReset = B("↺  Reset", RafidButtonVariant.Ghost, y, IW, 30); bReset.Click += (s,e)=>ResetDefaults(); A(bReset); y += 30 + SG;

            // Backend
            Sec("Rendering Backend", ref y);
            _cbBackend = new RafidComboBox { Left=ML, Top=y, Width=IW, Height=36, CornerRadius=7 };
            _cbBackend.Items.Clear(); _cbBackend.Items.AddRange(new System.Collections.Generic.List<string>{"DirectX 11","OpenGL 3.3"});
            _cbBackend.SelectedIndex = 0;
            _cbBackend.SelectedIndexChanged += (s,e) => StartBackend(_cbBackend.SelectedIndex==0 ? FluidBackendKind.DirectX : FluidBackendKind.OpenGL);
            A(_cbBackend); y += 36 + RG;
            _lblStatus = L("Not started", 7.5f, false, Color.Gold, y, IW, 14); A(_lblStatus); y += 14 + SG;

            // Presets
            Sec("Quick Presets", ref y);
            int hw = (IW - 6) / 2;
            string[,] pre = { {"Classic Neon","Turbulent Vortex"}, {"Silk Ink","Solar Flare"} };
            for (int r = 0; r < 2; r++)
            {
                for (int c = 0; c < 2; c++)
                {
                    string nm = pre[r,c];
                    var pb = new RafidButton { Left=ML+c*(hw+6), Top=y, Width=hw, Height=30, Text=nm, Variant=RafidButtonVariant.Outline, CornerRadius=7 };
                    pb.Click += (s,e) => ApplyPreset(((RafidButton)s).Text);
                    A(pb);
                }
                y += 30 + RG;
            }
            y += SG - RG;

            // Simulation
            Div(ref y); Sec("Fluid Behavior", ref y);
            _tabSimRes = Tab("Simulation Detail", ref y, 2, "32","64","128","256");
            _tabSimRes.SelectedIndexChanged += (s,e) => WriteSimRes();
            _tabDyeRes = Tab("Color Detail",  ref y, 2, "256","512","1024","2048");
            _tabDyeRes.SelectedIndexChanged += (s,e) => WriteDyeRes();

            _slCurl       = Sl("Swirl Strength",      ref y,   0, 100,  30);
            _slDensity    = Sl("Dye Fade",            ref y,   0, 400, 100);
            _slVelocity   = Sl("Motion Fade",         ref y,   0, 100,  20);
            _slPressure   = Sl("Pressure Hold",       ref y,   0, 100,  80);
            _slPressIter  = Sl("Pressure Quality",    ref y,   1,  50,  20);
            _slSplatR     = Sl("Splat Size  ×0.01",   ref y,   1, 100,  25);
            _slSplatF     = Sl("Splat Force  ÷10",    ref y,  50,1500, 600);
            _slColorSpeed = Sl("Color Speed",         ref y,   0,  50,  10);
            y += 2;
            _tglShading  = Tgl("Shading",  ref y, true);
            _tglColorful = Tgl("Colorful", ref y, true);
            _tglPaused   = Tgl("Paused",   ref y, false);
            y += SG/2;

            // Background
            Div(ref y); Sec("Background", ref y);
            _slBgR = Sl("Red",   ref y, 0, 100, 0);
            _slBgG = Sl("Green", ref y, 0, 100, 0);
            _slBgB = Sl("Blue",  ref y, 0, 100, 0);

            // Bloom
            Div(ref y); Sec("Bloom Glow", ref y);
            _tglBloom    = Tgl("Enable Bloom", ref y, true);
            _tabBloomRes = Tab("Bloom Quality", ref y, 1, "128","256","512");
            _tabBloomRes.SelectedIndexChanged += (s,e) => WriteBloomRes();
            _slBloomIter   = Sl("Bloom Smoothness",     ref y,  1,  16,  8);
            _slBloomInt    = Sl("Bloom Intensity  ×100", ref y,  0, 300, 80);
            _slBloomThresh = Sl("Bloom Threshold  ×100", ref y,  0, 100, 60);
            _slBloomKnee   = Sl("Bloom Softness  ×100",  ref y,  0, 100, 70);

            // Sunrays
            Div(ref y); Sec("Sun Rays", ref y);
            _tglSunrays = Tgl("Enable Sunrays", ref y, true);
            _tabSunRes  = Tab("Ray Quality", ref y, 1, "96","196","384");
            _tabSunRes.SelectedIndexChanged += (s,e) => WriteSunRes();
            _slSunW = Sl("Ray Intensity  ×100", ref y, 0, 200, 100);

            // Actions
            Div(ref y); Sec("Quick Actions", ref y);
            var bS = B("✦  Random Splats  [Space]", RafidButtonVariant.Cyan,      y, IW, 32); bS.Click+=(s,e)=>_backend?.AddSplats(10); A(bS); y+=32+RG;
            var bC = B("⌫  Clear  [C]",             RafidButtonVariant.Secondary, y, IW, 32); bC.Click+=(s,e)=>_backend?.Clear();       A(bC); y+=32+RG;
            var bP = B("⏸  Pause / Resume  [P]",   RafidButtonVariant.Secondary, y, IW, 32); bP.Click+=(s,e)=>_backend?.SetPause(-1);  A(bP); y+=32+RG;

            // Credit
            Div(ref y);
            A(L("UI Components — Rafid Ahmed", 7f, false, Color.FromArgb(80,80,90),  y, IW, 13)); y += 13;
            A(L("github.com/rafidahmed870",    7f, false, Color.FromArgb(6,182,212), y, IW, 13)); y += 13 + SG;

            settingsPanel.RecalculateScrollBounds();
        }

        // ── Shorthand builders ────────────────────────────────────────────
        private void A(Control c) => settingsPanel.Controls.Add(c);

        private static RafidDarkLabel L(string text, float sz, bool bold, Color col, int y, int w, int h)
            => new RafidDarkLabel { Left=ML, Top=y, Width=w, Height=h, Text=text, ForeColor=col,
                               Font=new Font("Segoe UI", sz, bold ? FontStyle.Bold : FontStyle.Regular, GraphicsUnit.Point) };

        private static RafidButton B(string text, RafidButtonVariant v, int y, int w, int h)
            => new RafidButton { Left=ML, Top=y, Width=w, Height=h, Text=text, Variant=v, CornerRadius=7 };

        private void Sec(string text, ref int y)
        {
            var bar = new RafidDarkLabel { Left=ML, Top=y, Width=3, Height=15, BackColor=Color.FromArgb(6,182,212) }; A(bar);
            A(L(text, 8.5f, true, Color.FromArgb(212,212,216), y, IW-3, 15));
            y += 15 + RG;
        }

        private void Div(ref int y)
        {
            A(new RafidDarkLabel { Left=ML, Top=y, Width=IW, Height=1, BackColor=Color.FromArgb(39,39,42) });
            y += 1 + SG/2;
        }

        private RafidSlider Sl(string label, ref int y, int min, int max, int def)
        {
            A(L(label, 8f, false, Color.FromArgb(161,161,170), y, IW, 14)); y += 14 + 2;
            var sl = new RafidSlider { Left=ML, Top=y, Width=IW, Height=30, Minimum=min, Maximum=max, Value=def, ShowValueLabel=true };
            A(sl); y += 30 + RG;
            return sl;
        }

        private RafidTabbedButton Tab(string label, ref int y, int def, params string[] tabs)
        {
            A(L(label, 8f, false, Color.FromArgb(161,161,170), y, IW, 14)); y += 14 + 2;
            var tb = new RafidTabbedButton { Left=ML, Top=y, Width=IW, Height=32, CornerRadius=7, UseCyanIndicator=true };
            tb.Tabs.Clear(); tb.Tabs.AddRange(tabs); tb.SelectedIndex = def;
            A(tb); y += 32 + SG;
            return tb;
        }

        private RafidToggleSwitch Tgl(string label, ref int y, bool on)
        {
            var sw = new RafidToggleSwitch { Left=ML, Top=y, Width=IW, Height=28, LabelText=label, Checked=on };
            A(sw); y += 28 + RG;
            return sw;
        }

        // ── Config helpers ────────────────────────────────────────────────
        private unsafe void WriteSimRes()
        { var p=_backend?.GetConfigPtr(); if(p!=IntPtr.Zero) ((FluidConfig*)p)->simResolution=new[]{32,64,128,256}[_tabSimRes.SelectedIndex]; }
        private unsafe void WriteDyeRes()
        { var p=_backend?.GetConfigPtr(); if(p!=IntPtr.Zero) ((FluidConfig*)p)->dyeResolution=new[]{256,512,1024,2048}[_tabDyeRes.SelectedIndex]; }
        private unsafe void WriteBloomRes()
        { var p=_backend?.GetConfigPtr(); if(p!=IntPtr.Zero) ((FluidConfig*)p)->bloomResolution=new[]{128,256,512}[_tabBloomRes.SelectedIndex]; }
        private unsafe void WriteSunRes()
        { var p=_backend?.GetConfigPtr(); if(p!=IntPtr.Zero) ((FluidConfig*)p)->sunraysResolution=new[]{96,196,384}[_tabSunRes.SelectedIndex]; }

        private unsafe void PushConfig()
        {
            if (_backend == null) return;
            var ptr = _backend.GetConfigPtr();
            if (ptr == IntPtr.Zero) return;
            var c = (FluidConfig*)ptr;
            c->curl                = _slCurl.Value;
            c->densityDissipation  = _slDensity.Value  / 100f;
            c->velocityDissipation = _slVelocity.Value / 100f;
            c->pressure            = _slPressure.Value / 100f;
            c->pressureIterations  = _slPressIter.Value;
            c->splatRadius         = _slSplatR.Value   / 100f;
            c->splatForce          = _slSplatF.Value   * 10f;
            c->colorUpdateSpeed    = _slColorSpeed.Value;
            c->shading             = _tglShading.Checked;
            c->colorful            = _tglColorful.Checked;
            c->paused              = _tglPaused.Checked;
            c->backColorR          = _slBgR.Value / 100f;
            c->backColorG          = _slBgG.Value / 100f;
            c->backColorB          = _slBgB.Value / 100f;
            c->bloom               = _tglBloom.Checked;
            c->bloomIterations     = _slBloomIter.Value;
            c->bloomIntensity      = _slBloomInt.Value    / 100f;
            c->bloomThreshold      = _slBloomThresh.Value / 100f;
            c->bloomSoftKnee       = _slBloomKnee.Value   / 100f;
            c->sunrays             = _tglSunrays.Checked;
            c->sunraysWeight       = _slSunW.Value / 100f;
        }

        // ── Presets ───────────────────────────────────────────────────────
        private void ApplyPreset(string nm)
        {
            switch (nm)
            {
                case "Classic Neon":    _slCurl.Value=30;_slDensity.Value=100;_slVelocity.Value=20;_slPressure.Value=80;_slSplatR.Value=25;_slSplatF.Value=600;_slBloomInt.Value=80;_slSunW.Value=100;_tglBloom.Checked=true;_tglSunrays.Checked=true;_tglShading.Checked=true; break;
                case "Turbulent Vortex":_slCurl.Value=80;_slDensity.Value=50;_slVelocity.Value=10;_slPressure.Value=90;_slSplatR.Value=40;_slSplatF.Value=900;_slBloomInt.Value=120;_slSunW.Value=50;_tglBloom.Checked=true;_tglSunrays.Checked=false;_tglShading.Checked=true; break;
                case "Silk Ink":        _slCurl.Value=5;_slDensity.Value=200;_slVelocity.Value=40;_slPressure.Value=60;_slSplatR.Value=15;_slSplatF.Value=300;_slBloomInt.Value=30;_slSunW.Value=0;_tglBloom.Checked=false;_tglSunrays.Checked=false;_tglShading.Checked=false; break;
                case "Solar Flare":     _slCurl.Value=60;_slDensity.Value=80;_slVelocity.Value=5;_slPressure.Value=95;_slSplatR.Value=50;_slSplatF.Value=1200;_slBloomInt.Value=180;_slSunW.Value=150;_tglBloom.Checked=true;_tglSunrays.Checked=true;_tglShading.Checked=true; break;
            }
            _backend?.AddSplats(8);
        }

        private void ResetDefaults()
        {
            _slCurl.Value=30;_slDensity.Value=100;_slVelocity.Value=20;_slPressure.Value=80;_slPressIter.Value=20;
            _slSplatR.Value=25;_slSplatF.Value=600;_slColorSpeed.Value=10;
            _slBgR.Value=0;_slBgG.Value=0;_slBgB.Value=0;
            _slBloomIter.Value=8;_slBloomInt.Value=80;_slBloomThresh.Value=60;_slBloomKnee.Value=70;_slSunW.Value=100;
            _tglShading.Checked=true;_tglColorful.Checked=true;_tglPaused.Checked=false;
            _tglBloom.Checked=true;_tglSunrays.Checked=true;
            _tabSimRes.SelectedIndex=2;_tabDyeRes.SelectedIndex=2;
            _tabBloomRes.SelectedIndex=1;_tabSunRes.SelectedIndex=1;
        }

        // ── Backend ───────────────────────────────────────────────────────
        private void StartBackend(FluidBackendKind kind)
        {
            _timer?.Stop(); _backend?.Dispose(); _backend = null;
            try
            {
                _backend = new FluidBackend(kind, AppDomain.CurrentDomain.BaseDirectory);
                if (!_backend.Init(_render.Handle, _render.Width, _render.Height))
                { _lblStatus.Text="Init failed"; _lblStatus.ForeColor=Color.OrangeRed; _backend.Dispose(); _backend=null; return; }
                _lblStatus.Text=$"{kind}: running ✓"; _lblStatus.ForeColor=Color.FromArgb(74,222,128);
                _last=_sw.ElapsedMilliseconds; _timer.Start();
            }
            catch (Exception ex) { _lblStatus.Text=ex.Message; _lblStatus.ForeColor=Color.OrangeRed; _backend?.Dispose(); _backend=null; }
        }

        private void FluidSimulation_Load(object sender, EventArgs e)
            => StartBackend(FluidBackendKind.DirectX);

        protected override void OnFormClosing(FormClosingEventArgs e)
        { _timer?.Stop(); _backend?.Dispose(); base.OnFormClosing(e); }
    }
}
