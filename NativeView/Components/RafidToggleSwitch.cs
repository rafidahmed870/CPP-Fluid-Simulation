using System;
using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

namespace NativeView.Components
{
    [DefaultEvent("CheckedChanged")]
    public partial class RafidToggleSwitch : UserControl
    {
        private bool _checked = true;
        private string _labelText = "Cyan Accent Mode";
        private Color _accentColor = Color.FromArgb(6, 182, 212);
        private Color _accentGlowColor = Color.FromArgb(34, 211, 238);

        private bool _isHovered = false;
        private float _thumbProgress = 1f;
        private readonly Timer _animTimer;

        public event EventHandler CheckedChanged;

        public RafidToggleSwitch()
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
            Font = new Font("Segoe UI", 9.5f, FontStyle.Regular);
            Size = new Size(210, 30);
            Cursor = Cursors.Hand;

            _animTimer = new Timer();
            _animTimer.Interval = 16;
            _animTimer.Tick += AnimTimer_Tick;
        }

        [Category("NativeView")]
        [DefaultValue(true)]
        public bool Checked
        {
            get { return _checked; }
            set
            {
                if (_checked != value)
                {
                    _checked = value;
                    if (!_animTimer.Enabled) _animTimer.Start();
                    OnCheckedChanged(EventArgs.Empty);
                }
            }
        }

        [Category("NativeView")]
        [DefaultValue("Cyan Accent Mode")]
        public string LabelText
        {
            get { return _labelText; }
            set { _labelText = value ?? string.Empty; Invalidate(); }
        }

        [Category("NativeView")]
        public Color AccentColor
        {
            get { return _accentColor; }
            set { _accentColor = value; Invalidate(); }
        }

        protected virtual void OnCheckedChanged(EventArgs e)
        {
            EventHandler handler = CheckedChanged;
            if (handler != null) handler(this, e);
        }

        private void AnimTimer_Tick(object sender, EventArgs e)
        {
            float target = _checked ? 1f : 0f;
            if (Math.Abs(_thumbProgress - target) > 0.01f)
            {
                _thumbProgress += (target - _thumbProgress) * 0.32f;
                Invalidate();
            }
            else
            {
                _thumbProgress = target;
                _animTimer.Stop();
                Invalidate();
            }
        }

        protected override void OnMouseEnter(EventArgs e)
        {
            base.OnMouseEnter(e);
            _isHovered = true;
            Invalidate();
        }

        protected override void OnMouseLeave(EventArgs e)
        {
            base.OnMouseLeave(e);
            _isHovered = false;
            Invalidate();
        }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            if (Enabled && e.Button == MouseButtons.Left)
            {
                Focus();
                Checked = !Checked;
            }
        }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            base.OnKeyDown(e);
            if (Enabled && (e.KeyCode == Keys.Space || e.KeyCode == Keys.Enter))
            {
                Checked = !Checked;
                e.Handled = true;
            }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;

            float trackW = 44f;
            float trackH = 24f;
            float trackY = (Height - trackH) / 2f;
            RectangleF trackRect = new RectangleF(2f, trackY, trackW, trackH);

            Color offTrack = _isHovered ? Color.FromArgb(39, 39, 46) : Color.FromArgb(24, 24, 27);
            Color trackColor = Enabled
                ? LerpColor(offTrack, _accentColor, _thumbProgress)
                : Color.FromArgb(28, 28, 32);

            Color offBorder = _isHovered ? Color.FromArgb(82, 82, 91) : Color.FromArgb(63, 63, 70);
            Color borderColor = Enabled
                ? LerpColor(offBorder, _accentGlowColor, _thumbProgress)
                : Color.FromArgb(46, 46, 52);

            if (Focused && Enabled)
            {
                RectangleF haloRect = new RectangleF(0.5f, trackY - 1.5f, trackW + 3f, trackH + 3f);
                using (GraphicsPath haloPath = CreateCapsulePath(haloRect))
                using (Pen haloPen = new Pen(Color.FromArgb(90, _accentGlowColor), 1.5f))
                {
                    g.DrawPath(haloPen, haloPath);
                }
            }

            using (GraphicsPath trackPath = CreateCapsulePath(trackRect))
            using (SolidBrush trackBrush = new SolidBrush(trackColor))
            using (Pen borderPen = new Pen(borderColor, 1f))
            {
                g.FillPath(trackBrush, trackPath);
                g.DrawPath(borderPen, trackPath);
            }

            float thumbSize = 18f;
            float thumbMinX = trackRect.Left + 3f;
            float thumbMaxX = trackRect.Right - thumbSize - 3f;
            float thumbX = thumbMinX + (thumbMaxX - thumbMinX) * _thumbProgress;
            float thumbY = trackRect.Top + (trackRect.Height - thumbSize) / 2f;

            Color thumbColor = Enabled
                ? LerpColor(Color.FromArgb(161, 161, 170), Color.FromArgb(9, 9, 11), _thumbProgress)
                : Color.FromArgb(82, 82, 91);

            using (SolidBrush thumbBrush = new SolidBrush(thumbColor))
            {
                g.FillEllipse(thumbBrush, thumbX, thumbY, thumbSize, thumbSize);
            }

            if (!string.IsNullOrEmpty(_labelText))
            {
                Rectangle labelRect = new Rectangle((int)(trackRect.Right + 10), 0, Math.Max(10, Width - (int)trackRect.Right - 12), Height);
                Color labelColor = Enabled ? ForeColor : Color.FromArgb(82, 82, 91);
                TextRenderer.DrawText(
                    g,
                    _labelText,
                    Font,
                    labelRect,
                    labelColor,
                    TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
            }
        }

        private static GraphicsPath CreateCapsulePath(RectangleF rect)
        {
            GraphicsPath path = new GraphicsPath();
            float d = rect.Height;
            path.AddArc(rect.X, rect.Y, d, d, 90, 180);
            path.AddArc(rect.Right - d, rect.Y, d, d, 270, 180);
            path.CloseFigure();
            return path;
        }

        private static Color LerpColor(Color a, Color b, float t)
        {
            if (t <= 0f) return a;
            if (t >= 1f) return b;
            return Color.FromArgb(
                (int)(a.A + (b.A - a.A) * t),
                (int)(a.R + (b.R - a.R) * t),
                (int)(a.G + (b.G - a.G) * t),
                (int)(a.B + (b.B - a.B) * t));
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
