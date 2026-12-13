using System;
using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

namespace NativeView.Components
{
    public enum RafidButtonVariant
    {
        Cyan,
        Primary,
        Secondary,
        Outline,
        Ghost,
        Destructive
    }

    [DefaultEvent("Click")]
    public partial class RafidButton : UserControl
    {
        private RafidButtonVariant _variant = RafidButtonVariant.Cyan;
        private int _cornerRadius = 8;
        private Color _accentColor = Color.FromArgb(6, 182, 212);
        private Color _accentHoverColor = Color.FromArgb(34, 211, 238);
        private DialogResult _dialogResult = DialogResult.None;

        private bool _isHovered = false;
        private bool _isPressed = false;
        private bool _isFocused = false;
        private float _hoverAmount = 0f;
        private float _pressAmount = 0f;
        private readonly Timer _animTimer;

        public RafidButton()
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
            ForeColor = Color.FromArgb(250, 250, 250);
            //Font = new Font("Segoe UI", 9.5f, FontStyle.Medium);
            Size = new Size(148, 38);
            Cursor = Cursors.Hand;
            Text = "Apply Configuration";

            _animTimer = new Timer();
            _animTimer.Interval = 16;
            _animTimer.Tick += AnimTimer_Tick;
        }

        [Category("NativeView")]
        [DefaultValue(RafidButtonVariant.Cyan)]
        public RafidButtonVariant Variant
        {
            get { return _variant; }
            set { _variant = value; Invalidate(); }
        }

        [Category("NativeView")]
        [DefaultValue(8)]
        public int CornerRadius
        {
            get { return _cornerRadius; }
            set { _cornerRadius = Math.Max(0, Math.Min(20, value)); Invalidate(); }
        }

        [Category("NativeView")]
        public Color AccentColor
        {
            get { return _accentColor; }
            set { _accentColor = value; Invalidate(); }
        }

        [Category("NativeView")]
        public Color AccentHoverColor
        {
            get { return _accentHoverColor; }
            set { _accentHoverColor = value; Invalidate(); }
        }

        [Browsable(true)]
        [DesignerSerializationVisibility(DesignerSerializationVisibility.Visible)]
        public override string Text
        {
            get { return base.Text; }
            set { base.Text = value; Invalidate(); }
        }

        [Category("Behavior")]
        [DefaultValue(DialogResult.None)]
        public DialogResult DialogResult
        {
            get { return _dialogResult; }
            set { _dialogResult = value; }
        }

        private void AnimTimer_Tick(object sender, EventArgs e)
        {
            float targetHover = _isHovered ? 1f : 0f;
            float targetPress = _isPressed ? 1f : 0f;
            bool changed = false;

            if (Math.Abs(_hoverAmount - targetHover) > 0.01f)
            {
                _hoverAmount += (targetHover - _hoverAmount) * 0.28f;
                changed = true;
            }
            else if (_hoverAmount != targetHover)
            {
                _hoverAmount = targetHover;
                changed = true;
            }

            if (Math.Abs(_pressAmount - targetPress) > 0.01f)
            {
                _pressAmount += (targetPress - _pressAmount) * 0.38f;
                changed = true;
            }
            else if (_pressAmount != targetPress)
            {
                _pressAmount = targetPress;
                changed = true;
            }

            if (changed)
            {
                Invalidate();
            }
            else
            {
                _animTimer.Stop();
            }
        }

        private void StartAnim()
        {
            if (!_animTimer.Enabled) _animTimer.Start();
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
            _isPressed = false;
            StartAnim();
        }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            if (e.Button == MouseButtons.Left && Enabled)
            {
                _isPressed = true;
                Focus();
                StartAnim();
            }
        }

        protected override void OnMouseUp(MouseEventArgs e)
        {
            base.OnMouseUp(e);
            if (_isPressed)
            {
                _isPressed = false;
                StartAnim();
                if (Enabled && ClientRectangle.Contains(e.Location))
                {
                    TriggerDialogResult();
                }
            }
        }

        protected override void OnGotFocus(EventArgs e)
        {
            base.OnGotFocus(e);
            _isFocused = true;
            Invalidate();
        }

        protected override void OnLostFocus(EventArgs e)
        {
            base.OnLostFocus(e);
            _isFocused = false;
            Invalidate();
        }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            base.OnKeyDown(e);
            if (Enabled && (e.KeyCode == Keys.Space || e.KeyCode == Keys.Enter))
            {
                _isPressed = true;
                StartAnim();
            }
        }

        protected override void OnKeyUp(KeyEventArgs e)
        {
            base.OnKeyUp(e);
            if (_isPressed && (e.KeyCode == Keys.Space || e.KeyCode == Keys.Enter))
            {
                _isPressed = false;
                StartAnim();
                if (Enabled)
                {
                    OnClick(EventArgs.Empty);
                    TriggerDialogResult();
                }
            }
        }

        private void TriggerDialogResult()
        {
            Form form = FindForm();
            if (form != null && _dialogResult != DialogResult.None)
            {
                form.DialogResult = _dialogResult;
            }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;

            RectangleF rect = new RectangleF(1.5f, 1.5f, Width - 3f, Height - 3f);
            if (rect.Width <= 2 || rect.Height <= 2) return;

            float radius = Math.Min(_cornerRadius, Math.Min(rect.Width, rect.Height) / 2f);
            Color topBg, bottomBg, borderColor, textColor, innerHighlight;
            ResolvePalette(out topBg, out bottomBg, out borderColor, out textColor, out innerHighlight);

            if (!Enabled)
            {
                topBg = Color.FromArgb(24, 24, 27);
                bottomBg = Color.FromArgb(24, 24, 27);
                borderColor = Color.FromArgb(39, 39, 42);
                textColor = Color.FromArgb(82, 82, 91);
                innerHighlight = Color.Transparent;
            }

            if (_isFocused && Enabled && ShowFocusCues)
            {
                RectangleF focusRect = new RectangleF(0.5f, 0.5f, Width - 1f, Height - 1f);
                using (GraphicsPath focusPath = CreateRoundedPath(focusRect, radius + 1.5f))
                using (Pen focusPen = new Pen(Color.FromArgb(140, _accentHoverColor), 1.5f))
                {
                    g.DrawPath(focusPen, focusPath);
                }
            }

            using (GraphicsPath path = CreateRoundedPath(rect, radius))
            {
                if (_variant != RafidButtonVariant.Ghost || _hoverAmount > 0.02f || !Enabled)
                {
                    using (LinearGradientBrush fillBrush = new LinearGradientBrush(
                        rect, topBg, bottomBg, LinearGradientMode.Vertical))
                    {
                        g.FillPath(fillBrush, path);
                    }
                }

                // coss UI signature top specular highlight inside button edge
                if (innerHighlight.A > 0)
                {
                    GraphicsState state = g.Save();
                    g.SetClip(path);
                    using (Pen hiPen = new Pen(innerHighlight, 1f))
                    {
                        g.DrawLine(hiPen, rect.Left + 2, rect.Top + 1f, rect.Right - 2, rect.Top + 1f);
                    }
                    g.Restore(state);
                }

                if (borderColor.A > 0)
                {
                    using (Pen borderPen = new Pen(borderColor, 1f))
                    {
                        g.DrawPath(borderPen, path);
                    }
                }
            }

            RectangleF textRect = new RectangleF(
                rect.X + 8,
                rect.Y + (_pressAmount * 0.75f),
                rect.Width - 16,
                rect.Height);

            TextRenderer.DrawText(
                g,
                Text,
                Font,
                Rectangle.Round(textRect),
                textColor,
                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
        }

        private void ResolvePalette(
            out Color topBg,
            out Color bottomBg,
            out Color borderColor,
            out Color textColor,
            out Color innerHighlight)
        {
            switch (_variant)
            {
                case RafidButtonVariant.Cyan:
                    {
                        Color baseTop = LerpColor(_accentColor, _accentHoverColor, _hoverAmount);
                        Color baseBot = LerpColor(Darken(_accentColor, 0.14f), _accentColor, _hoverAmount);
                        topBg = LerpColor(baseTop, Darken(baseTop, 0.12f), _pressAmount);
                        bottomBg = LerpColor(baseBot, Darken(baseBot, 0.08f), _pressAmount);
                        borderColor = LerpColor(_accentColor, _accentHoverColor, _hoverAmount);
                        textColor = Color.FromArgb(9, 9, 11);
                        innerHighlight = Color.FromArgb(95, 255, 255, 255);
                        break;
                    }
                case RafidButtonVariant.Primary:
                    {
                        Color baseTop = LerpColor(Color.FromArgb(250, 250, 250), Color.FromArgb(228, 228, 231), _hoverAmount);
                        Color baseBot = LerpColor(Color.FromArgb(228, 228, 231), Color.FromArgb(212, 212, 216), _hoverAmount);
                        topBg = LerpColor(baseTop, Color.FromArgb(212, 212, 216), _pressAmount);
                        bottomBg = LerpColor(baseBot, Color.FromArgb(196, 196, 202), _pressAmount);
                        borderColor = Color.FromArgb(255, 255, 255);
                        textColor = Color.FromArgb(9, 9, 11);
                        innerHighlight = Color.FromArgb(160, 255, 255, 255);
                        break;
                    }
                case RafidButtonVariant.Secondary:
                    {
                        Color baseTop = LerpColor(Color.FromArgb(30, 30, 35), Color.FromArgb(39, 39, 46), _hoverAmount);
                        Color baseBot = LerpColor(Color.FromArgb(24, 24, 27), Color.FromArgb(31, 31, 36), _hoverAmount);
                        topBg = LerpColor(baseTop, Color.FromArgb(20, 20, 24), _pressAmount);
                        bottomBg = LerpColor(baseBot, Color.FromArgb(18, 18, 21), _pressAmount);
                        borderColor = LerpColor(Color.FromArgb(48, 48, 54), Color.FromArgb(63, 63, 70), _hoverAmount);
                        textColor = Color.FromArgb(244, 244, 245);
                        innerHighlight = Color.FromArgb(22, 255, 255, 255);
                        break;
                    }
                case RafidButtonVariant.Outline:
                    {
                        Color fill = LerpColor(Color.FromArgb(9, 9, 11), Color.FromArgb(24, 24, 27), _hoverAmount);
                        topBg = LerpColor(fill, Color.FromArgb(16, 16, 19), _pressAmount);
                        bottomBg = topBg;
                        borderColor = LerpColor(Color.FromArgb(46, 46, 52), _accentColor, _hoverAmount * 0.85f);
                        textColor = LerpColor(Color.FromArgb(228, 228, 231), _accentHoverColor, _hoverAmount * 0.45f);
                        innerHighlight = Color.FromArgb(12, 255, 255, 255);
                        break;
                    }
                case RafidButtonVariant.Ghost:
                    {
                        int alpha = (int)(255 * Math.Max(0f, _hoverAmount));
                        topBg = Color.FromArgb(alpha, 24, 24, 27);
                        bottomBg = topBg;
                        borderColor = Color.FromArgb((int)(alpha * 0.55f), 46, 46, 52);
                        textColor = LerpColor(Color.FromArgb(161, 161, 170), Color.FromArgb(250, 250, 250), _hoverAmount);
                        innerHighlight = Color.Transparent;
                        break;
                    }
                default: // Destructive
                    {
                        Color baseTop = LerpColor(Color.FromArgb(220, 38, 38), Color.FromArgb(239, 68, 68), _hoverAmount);
                        Color baseBot = LerpColor(Color.FromArgb(185, 28, 28), Color.FromArgb(220, 38, 38), _hoverAmount);
                        topBg = LerpColor(baseTop, Color.FromArgb(153, 27, 27), _pressAmount);
                        bottomBg = LerpColor(baseBot, Color.FromArgb(140, 24, 24), _pressAmount);
                        borderColor = Color.FromArgb(239, 68, 68);
                        textColor = Color.FromArgb(250, 250, 250);
                        innerHighlight = Color.FromArgb(65, 255, 255, 255);
                        break;
                    }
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

        private static Color Darken(Color c, float amount)
        {
            float factor = 1f - Math.Max(0f, Math.Min(1f, amount));
            return Color.FromArgb(c.A, (int)(c.R * factor), (int)(c.G * factor), (int)(c.B * factor));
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
