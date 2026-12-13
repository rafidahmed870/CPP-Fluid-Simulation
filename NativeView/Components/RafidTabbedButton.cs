using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

namespace NativeView.Components
{
    [DefaultEvent("SelectedIndexChanged")]
    public partial class RafidTabbedButton : UserControl
    {
        private readonly List<string> _tabs = new List<string>();
        private int _selectedIndex = 0;
        private int _hoverIndex = -1;
        private int _cornerRadius = 8;
        private bool _useCyanIndicator = true;
        private Color _accentColor = Color.FromArgb(6, 182, 212);
        private Color _accentGlowColor = Color.FromArgb(34, 211, 238);

        private float _animIndex = 0f;
        private readonly Timer _animTimer;

        public event EventHandler SelectedIndexChanged;

        public RafidTabbedButton()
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
            //Font = new Font("Segoe UI", 9f, FontStyle.Medium);
            Size = new Size(320, 38);
            Cursor = Cursors.Hand;

            _tabs.AddRange(new string[] { "Overview", "Components", "Export" });

            _animTimer = new Timer();
            _animTimer.Interval = 16;
            _animTimer.Tick += AnimTimer_Tick;
        }

        [Category("NativeView")]
        [DesignerSerializationVisibility(DesignerSerializationVisibility.Content)]
        public List<string> Tabs
        {
            get { return _tabs; }
        }

        [Category("NativeView")]
        [DefaultValue(0)]
        public int SelectedIndex
        {
            get { return _selectedIndex; }
            set
            {
                if (_tabs.Count == 0) return;
                int clamped = Math.Max(0, Math.Min(_tabs.Count - 1, value));
                if (_selectedIndex != clamped)
                {
                    _selectedIndex = clamped;
                    if (!_animTimer.Enabled) _animTimer.Start();
                    OnSelectedIndexChanged(EventArgs.Empty);
                }
            }
        }

        [Category("NativeView")]
        [DefaultValue(true)]
        public bool UseCyanIndicator
        {
            get { return _useCyanIndicator; }
            set { _useCyanIndicator = value; Invalidate(); }
        }

        [Category("NativeView")]
        [DefaultValue(8)]
        public int CornerRadius
        {
            get { return _cornerRadius; }
            set { _cornerRadius = Math.Max(2, Math.Min(16, value)); Invalidate(); }
        }

        [Category("NativeView")]
        public Color AccentColor
        {
            get { return _accentColor; }
            set { _accentColor = value; Invalidate(); }
        }

        protected virtual void OnSelectedIndexChanged(EventArgs e)
        {
            EventHandler handler = SelectedIndexChanged;
            if (handler != null) handler(this, e);
        }

        private void AnimTimer_Tick(object sender, EventArgs e)
        {
            float target = _selectedIndex;
            if (Math.Abs(_animIndex - target) > 0.005f)
            {
                _animIndex += (target - _animIndex) * 0.30f;
                Invalidate();
            }
            else
            {
                _animIndex = target;
                _animTimer.Stop();
                Invalidate();
            }
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            if (_tabs.Count == 0) return;
            float tabW = (Width - 8f) / _tabs.Count;
            int idx = (int)((e.X - 4f) / tabW);
            if (idx < 0 || idx >= _tabs.Count) idx = -1;
            if (_hoverIndex != idx)
            {
                _hoverIndex = idx;
                Invalidate();
            }
        }

        protected override void OnMouseLeave(EventArgs e)
        {
            base.OnMouseLeave(e);
            _hoverIndex = -1;
            Invalidate();
        }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            if (!Enabled || e.Button != MouseButtons.Left || _tabs.Count == 0) return;
            Focus();
            float tabW = (Width - 8f) / _tabs.Count;
            int idx = (int)((e.X - 4f) / tabW);
            if (idx >= 0 && idx < _tabs.Count)
            {
                SelectedIndex = idx;
            }
        }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            base.OnKeyDown(e);
            if (!Enabled || _tabs.Count == 0) return;
            if (e.KeyCode == Keys.Right)
            {
                SelectedIndex = (_selectedIndex + 1) % _tabs.Count;
                e.Handled = true;
            }
            else if (e.KeyCode == Keys.Left)
            {
                SelectedIndex = (_selectedIndex - 1 + _tabs.Count) % _tabs.Count;
                e.Handled = true;
            }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;

            RectangleF outerRect = new RectangleF(1f, 1f, Width - 2f, Height - 2f);
            float outerRadius = Math.Min(_cornerRadius, Math.Min(outerRect.Width, outerRect.Height) / 2f);

            using (GraphicsPath outerPath = CreateRoundedPath(outerRect, outerRadius))
            using (SolidBrush bg = new SolidBrush(Color.FromArgb(14, 14, 17)))
            using (Pen borderPen = new Pen(Color.FromArgb(39, 39, 42), 1f))
            {
                g.FillPath(bg, outerPath);
                g.DrawPath(borderPen, outerPath);
            }

            if (_tabs.Count == 0) return;

            float pad = 4f;
            float tabWidth = (Width - pad * 2f) / _tabs.Count;
            float innerRadius = Math.Max(2f, outerRadius - 2.5f);

            // Sliding active pill
            RectangleF pillRect = new RectangleF(
                pad + _animIndex * tabWidth,
                pad,
                tabWidth,
                Height - pad * 2f);

            Color pillTop, pillBot, pillBorder;
            if (!Enabled)
            {
                pillTop = Color.FromArgb(28, 28, 32);
                pillBot = pillTop;
                pillBorder = Color.FromArgb(46, 46, 52);
            }
            else if (_useCyanIndicator)
            {
                pillTop = Color.FromArgb(24, _accentColor.R, _accentColor.G, _accentColor.B);
                pillBot = Color.FromArgb(36, _accentColor.R, _accentColor.G, _accentColor.B);
                pillBorder = Color.FromArgb(140, _accentColor);
            }
            else
            {
                pillTop = Color.FromArgb(36, 36, 42);
                pillBot = Color.FromArgb(26, 26, 30);
                pillBorder = Color.FromArgb(63, 63, 70);
            }

            using (GraphicsPath pillPath = CreateRoundedPath(pillRect, innerRadius))
            using (LinearGradientBrush pillBrush = new LinearGradientBrush(
                pillRect, pillTop, pillBot, LinearGradientMode.Vertical))
            using (Pen pillPen = new Pen(pillBorder, 1f))
            {
                if (_useCyanIndicator && Enabled)
                {
                    using (SolidBrush baseDark = new SolidBrush(Color.FromArgb(22, 24, 29)))
                    {
                        g.FillPath(baseDark, pillPath);
                    }
                }
                g.FillPath(pillBrush, pillPath);

                // coss-style subtle top sheen
                GraphicsState state = g.Save();
                g.SetClip(pillPath);
                using (Pen sheen = new Pen(Color.FromArgb(28, 255, 255, 255), 1f))
                {
                    g.DrawLine(sheen, pillRect.Left + 2, pillRect.Top + 1f, pillRect.Right - 2, pillRect.Top + 1f);
                }
                g.Restore(state);

                g.DrawPath(pillPen, pillPath);
            }

            // Tab captions
            for (int i = 0; i < _tabs.Count; i++)
            {
                Rectangle tabRect = new Rectangle(
                    (int)(pad + i * tabWidth),
                    (int)pad,
                    (int)tabWidth,
                    (int)(Height - pad * 2f));

                bool isSelected = i == _selectedIndex;
                bool isHovered = i == _hoverIndex;

                Color txtColor;
                if (!Enabled)
                {
                    txtColor = Color.FromArgb(82, 82, 91);
                }
                else if (isSelected)
                {
                    txtColor = _useCyanIndicator ? _accentGlowColor : Color.FromArgb(250, 250, 250);
                }
                else if (isHovered)
                {
                    txtColor = Color.FromArgb(228, 228, 231);
                }
                else
                {
                    txtColor = Color.FromArgb(148, 148, 158);
                }

                TextRenderer.DrawText(
                    g,
                    _tabs[i],
                    Font,
                    tabRect,
                    txtColor,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
            }
        }

        private static GraphicsPath CreateRoundedPath(RectangleF rect, float radius)
        {
            GraphicsPath path = new GraphicsPath();
            if (radius <= 0.5f)
            {
                path.AddRectangle(rect);
                return path;
            }
            float d = radius * 2f;
            path.AddArc(rect.X, rect.Y, d, d, 180, 90);
            path.AddArc(rect.Right - d, rect.Y, d, d, 270, 90);
            path.AddArc(rect.Right - d, rect.Bottom - d, d, d, 0, 90);
            path.AddArc(rect.X, rect.Bottom - d, d, d, 90, 90);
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
