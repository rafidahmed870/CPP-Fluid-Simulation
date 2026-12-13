using System;
using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

namespace NativeView.Components
{
    [DefaultEvent("ValueChanged")]
    public partial class RafidSlider : UserControl
    {
        private int _minimum = 0;
        private int _maximum = 100;
        private int _value = 64;
        private int _step = 1;
        private bool _showValueLabel = true;
        private Color _accentColor = Color.FromArgb(6, 182, 212);
        private Color _accentGlowColor = Color.FromArgb(34, 211, 238);

        private bool _isHovered = false;
        private bool _isDragging = false;
        private float _haloScale = 0f;
        private readonly Timer _animTimer;

        public event EventHandler ValueChanged;

        public RafidSlider()
        {
            InitializeComponent();
            SetStyle(
                ControlStyles.AllPaintingInWmPaint |
                ControlStyles.OptimizedDoubleBuffer |
                ControlStyles.ResizeRedraw |
                ControlStyles.UserPaint |
                ControlStyles.SupportsTransparentBackColor |
                ControlStyles.Selectable,
                true);

            DoubleBuffered = true;
            BackColor = Color.Transparent;
            ForeColor = Color.FromArgb(244, 244, 245);
            Font = new Font("Consolas", 9f, FontStyle.Regular);
            Size = new Size(260, 34);
            Cursor = Cursors.Hand;

            _animTimer = new Timer();
            _animTimer.Interval = 16;
            _animTimer.Tick += AnimTimer_Tick;
        }

        [Category("NativeView")]
        [DefaultValue(0)]
        public int Minimum
        {
            get { return _minimum; }
            set
            {
                _minimum = value;
                if (_maximum <= _minimum) _maximum = _minimum + 1;
                Value = _value;
                Invalidate();
            }
        }

        [Category("NativeView")]
        [DefaultValue(100)]
        public int Maximum
        {
            get { return _maximum; }
            set
            {
                _maximum = Math.Max(_minimum + 1, value);
                Value = _value;
                Invalidate();
            }
        }

        [Category("NativeView")]
        [DefaultValue(64)]
        public int Value
        {
            get { return _value; }
            set
            {
                int clamped = Math.Max(_minimum, Math.Min(_maximum, value));
                if (_step > 1)
                {
                    clamped = _minimum + ((clamped - _minimum + _step / 2) / _step) * _step;
                    clamped = Math.Max(_minimum, Math.Min(_maximum, clamped));
                }
                if (_value != clamped)
                {
                    _value = clamped;
                    Invalidate();
                    OnValueChanged(EventArgs.Empty);
                }
            }
        }

        [Category("NativeView")]
        [DefaultValue(1)]
        public int Step
        {
            get { return _step; }
            set { _step = Math.Max(1, value); }
        }

        [Category("NativeView")]
        [DefaultValue(true)]
        public bool ShowValueLabel
        {
            get { return _showValueLabel; }
            set { _showValueLabel = value; Invalidate(); }
        }

        [Category("NativeView")]
        public Color AccentColor
        {
            get { return _accentColor; }
            set { _accentColor = value; Invalidate(); }
        }

        [Category("NativeView")]
        public Color AccentGlowColor
        {
            get { return _accentGlowColor; }
            set { _accentGlowColor = value; Invalidate(); }
        }

        protected virtual void OnValueChanged(EventArgs e)
        {
            EventHandler handler = ValueChanged;
            if (handler != null) handler(this, e);
        }

        private void AnimTimer_Tick(object sender, EventArgs e)
        {
            float target = (_isHovered || _isDragging) ? 1f : 0f;
            if (Math.Abs(_haloScale - target) > 0.01f)
            {
                _haloScale += (target - _haloScale) * 0.28f;
                Invalidate();
            }
            else
            {
                _haloScale = target;
                _animTimer.Stop();
                Invalidate();
            }
        }

        private void StartAnim()
        {
            if (!_animTimer.Enabled) _animTimer.Start();
        }

        private RectangleF GetTrackBounds()
        {
            float rightPad = _showValueLabel ? 46f : 12f;
            return new RectangleF(12f, (Height - 6f) / 2f, Math.Max(20f, Width - 12f - rightPad), 6f);
        }

        private void UpdateValueFromPoint(int mouseX)
        {
            RectangleF track = GetTrackBounds();
            float ratio = (mouseX - track.Left) / track.Width;
            ratio = Math.Max(0f, Math.Min(1f, ratio));
            Value = (int)Math.Round(_minimum + ratio * (_maximum - _minimum));
        }

        protected override void OnMouseEnter(EventArgs e)
        {
            base.OnMouseEnter(e);
            _isHovered = true;
            StartAnim();
        }

        protected override void OnMouseLeave(EventArgs e)
        {
            base.OnMouseLeave(e);
            _isHovered = false;
            if (!_isDragging) StartAnim();
        }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            if (e.Button == MouseButtons.Left && Enabled)
            {
                Focus();
                _isDragging = true;
                UpdateValueFromPoint(e.X);
                StartAnim();
            }
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            if (_isDragging && Enabled)
            {
                UpdateValueFromPoint(e.X);
            }
        }

        protected override void OnMouseUp(MouseEventArgs e)
        {
            base.OnMouseUp(e);
            if (_isDragging)
            {
                _isDragging = false;
                StartAnim();
            }
        }

        protected override void OnMouseWheel(MouseEventArgs e)
        {
            base.OnMouseWheel(e);
            if (!Enabled) return;
            int delta = e.Delta > 0 ? _step : -_step;
            Value += delta;
        }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            base.OnKeyDown(e);
            if (!Enabled) return;
            if (e.KeyCode == Keys.Right || e.KeyCode == Keys.Up)
            {
                Value += _step;
                e.Handled = true;
            }
            else if (e.KeyCode == Keys.Left || e.KeyCode == Keys.Down)
            {
                Value -= _step;
                e.Handled = true;
            }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;

            RectangleF track = GetTrackBounds();
            float ratio = (_maximum > _minimum) ? (float)(_value - _minimum) / (_maximum - _minimum) : 0f;
            float thumbX = track.Left + ratio * track.Width;
            float thumbY = track.Top + track.Height / 2f;

            // Inactive background track
            using (GraphicsPath trackPath = CreateCapsulePath(track))
            using (SolidBrush trackBrush = new SolidBrush(Color.FromArgb(39, 39, 42)))
            {
                g.FillPath(trackBrush, trackPath);
            }

            // Active cyan filled track
            float activeWidth = Math.Max(4f, thumbX - track.Left);
            if (ratio > 0f)
            {
                RectangleF activeRect = new RectangleF(track.Left, track.Top, activeWidth, track.Height);
                Color leftC = Enabled ? _accentColor : Color.FromArgb(82, 82, 91);
                Color rightC = Enabled ? _accentGlowColor : Color.FromArgb(82, 82, 91);
                using (GraphicsPath activePath = CreateCapsulePath(activeRect))
                using (LinearGradientBrush fill = new LinearGradientBrush(
                    activeRect, leftC, rightC, LinearGradientMode.Horizontal))
                {
                    g.FillPath(fill, activePath);
                }
            }

            // Expanding cyan focus/hover halo
            if (Enabled && (_haloScale > 0.02f || Focused))
            {
                float haloIntensity = Focused ? Math.Max(0.7f, _haloScale) : _haloScale;
                float haloR = 12f + (3f * haloIntensity);
                using (SolidBrush haloBrush = new SolidBrush(Color.FromArgb((int)(55 * haloIntensity), _accentGlowColor)))
                {
                    g.FillEllipse(haloBrush, thumbX - haloR, thumbY - haloR, haloR * 2f, haloR * 2f);
                }
            }

            // Crisp thumb with cyan border ring
            float thumbR = _isDragging ? 8.5f : 7.5f;
            RectangleF thumbRect = new RectangleF(thumbX - thumbR, thumbY - thumbR, thumbR * 2f, thumbR * 2f);
            Color coreColor = Enabled ? Color.FromArgb(9, 9, 11) : Color.FromArgb(39, 39, 42);
            Color ringColor = Enabled ? _accentGlowColor : Color.FromArgb(82, 82, 91);

            using (SolidBrush coreBrush = new SolidBrush(coreColor))
            using (Pen ringPen = new Pen(ringColor, 2.2f))
            {
                g.FillEllipse(coreBrush, thumbRect);
                g.DrawEllipse(ringPen, thumbRect);
            }

            // Optional tabular value readout
            if (_showValueLabel)
            {
                Rectangle valRect = new Rectangle((int)(track.Right + 10), 0, 34, Height);
                Color valColor = Enabled ? Color.FromArgb(212, 212, 216) : Color.FromArgb(82, 82, 91);
                TextRenderer.DrawText(
                    g,
                    _value.ToString(),
                    Font,
                    valRect,
                    valColor,
                    TextFormatFlags.Right | TextFormatFlags.VerticalCenter);
            }
        }

        private static GraphicsPath CreateCapsulePath(RectangleF rect)
        {
            GraphicsPath path = new GraphicsPath();
            float d = rect.Height;
            if (rect.Width <= d)
            {
                path.AddEllipse(rect);
                return path;
            }
            path.AddArc(rect.X, rect.Y, d, d, 90, 180);
            path.AddArc(rect.Right - d, rect.Y, d, d, 270, 180);
            path.CloseFigure();
            return path;
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing)
            {
                _animTimer.Stop();
                _animTimer.Dispose();
                if (components != null) components.Dispose();
            }
            base.Dispose(disposing);
        }
    }
}
