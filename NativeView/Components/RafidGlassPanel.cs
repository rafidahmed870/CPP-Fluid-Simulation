using System;
using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace NativeView.Components
{
    public partial class RafidGlassPanel : UserControl
    {
        private bool _enableBlur = true;
        private int _blurRadius = 14;
        private int _glassOpacity = 175;
        private int _cornerRadius = 12;
        private bool _useCyanBorder = true;
        private bool _autoVerticalScroll = true;
        private Color _glassTintColor = Color.FromArgb(14, 15, 20);
        private Color _accentColor = Color.FromArgb(6, 182, 212);
        private Color _accentHoverColor = Color.FromArgb(34, 211, 238);

        private Bitmap _cachedBlur;
        private bool _isCapturing = false;

        // Right-side vertical scrolling state
        private int _scrollY = 0;
        private int _maxScrollY = 0;
        private int _contentHeight = 0;
        private bool _isThumbHovered = false;
        private bool _isDraggingThumb = false;
        private int _dragStartMouseY = 0;
        private int _dragStartScrollY = 0;

        public event EventHandler ScrollPositionChanged;

        public RafidGlassPanel()
        {
            InitializeComponent();
            SetStyle(
                ControlStyles.AllPaintingInWmPaint |
                ControlStyles.OptimizedDoubleBuffer |
                ControlStyles.ResizeRedraw |
                ControlStyles.UserPaint |
                ControlStyles.SupportsTransparentBackColor,
                true);

            DoubleBuffered = true;
            BackColor = Color.Transparent;
            ForeColor = Color.FromArgb(244, 244, 245);
            Padding = new Padding(16, 16, 22, 16);
            Size = new Size(380, 240);
        }

        [Category("NativeView")]
        [DefaultValue(true)]
        public bool EnableBlur
        {
            get { return _enableBlur; }
            set { _enableBlur = value; InvalidateBackdrop(); }
        }

        [Category("NativeView")]
        [DefaultValue(14)]
        public int BlurRadius
        {
            get { return _blurRadius; }
            set { _blurRadius = Math.Max(0, Math.Min(32, value)); InvalidateBackdrop(); }
        }

        [Category("NativeView")]
        [DefaultValue(175)]
        public int GlassOpacity
        {
            get { return _glassOpacity; }
            set { _glassOpacity = Math.Max(0, Math.Min(255, value)); Invalidate(); }
        }

        [Category("NativeView")]
        [DefaultValue(12)]
        public int CornerRadius
        {
            get { return _cornerRadius; }
            set { _cornerRadius = Math.Max(0, Math.Min(28, value)); Invalidate(); }
        }

        [Category("NativeView")]
        [DefaultValue(true)]
        public bool UseCyanBorder
        {
            get { return _useCyanBorder; }
            set { _useCyanBorder = value; Invalidate(); }
        }

        [Category("NativeView")]
        [DefaultValue(true)]
        public bool AutoVerticalScroll
        {
            get { return _autoVerticalScroll; }
            set
            {
                _autoVerticalScroll = value;
                if (!value) ScrollY = 0;
                RecalculateScrollBounds();
                Invalidate();
            }
        }

        [Browsable(false)]
        public int ScrollY
        {
            get { return _scrollY; }
            set
            {
                int target = Math.Max(0, Math.Min(_maxScrollY, value));
                if (target != _scrollY)
                {
                    int delta = target - _scrollY;
                    _scrollY = target;
                    ShiftChildControls(-delta);
                    Invalidate();
                    EventHandler handler = ScrollPositionChanged;
                    if (handler != null) handler(this, EventArgs.Empty);
                }
            }
        }

        [Browsable(false)]
        public int MaxScrollY
        {
            get { return _maxScrollY; }
        }

        [Category("NativeView")]
        public Color GlassTintColor
        {
            get { return _glassTintColor; }
            set { _glassTintColor = value; Invalidate(); }
        }

        [Category("NativeView")]
        public Color AccentColor
        {
            get { return _accentColor; }
            set { _accentColor = value; Invalidate(); }
        }

        public void RefreshBlur()
        {
            InvalidateBackdrop();
        }

        // Paints this panel's glass surface into an external Graphics, clipped to
        // regionInPanel. Used by transparent child labels so they render the real
        // backdrop instead of stale double-buffer pixels.
        public void PaintGlassInto(Graphics g, Rectangle regionInPanel)
        {
            using (PaintEventArgs pe = new PaintEventArgs(g, regionInPanel))
            {
                InvokePaintBackground(this, pe);
                InvokePaint(this, pe);
            }
        }

        private void ShiftChildControls(int offsetY)
        {
            if (offsetY == 0 || Controls.Count == 0) return;
            SuspendLayout();
            for (int i = 0; i < Controls.Count; i++)
            {
                Controls[i].Top += offsetY;
            }
            ResumeLayout(false);
        }

        public void RecalculateScrollBounds()
        {
            if (!_autoVerticalScroll)
            {
                _contentHeight = Height;
                _maxScrollY = 0;
                return;
            }

            int maxBottom = 0;
            for (int i = 0; i < Controls.Count; i++)
            {
                Control c = Controls[i];
                if (!c.Visible) continue;
                int unshiftedBottom = c.Bottom + _scrollY;
                if (unshiftedBottom > maxBottom) maxBottom = unshiftedBottom;
            }

            _contentHeight = maxBottom + Padding.Bottom;
            _maxScrollY = Math.Max(0, _contentHeight - Height);

            if (_scrollY > _maxScrollY)
            {
                ScrollY = _maxScrollY;
            }
        }

        private void InvalidateBackdrop()
        {
            if (_cachedBlur != null)
            {
                _cachedBlur.Dispose();
                _cachedBlur = null;
            }
            Invalidate();
        }

        protected override void OnControlAdded(ControlEventArgs e)
        {
            base.OnControlAdded(e);
            RecalculateScrollBounds();
            Invalidate();
        }

        protected override void OnControlRemoved(ControlEventArgs e)
        {
            base.OnControlRemoved(e);
            RecalculateScrollBounds();
            Invalidate();
        }

        protected override void OnLayout(LayoutEventArgs e)
        {
            base.OnLayout(e);
            RecalculateScrollBounds();
        }

        protected override void OnParentChanged(EventArgs e)
        {
            base.OnParentChanged(e);
            InvalidateBackdrop();
        }

        protected override void OnMove(EventArgs e)
        {
            base.OnMove(e);
            InvalidateBackdrop();
        }

        protected override void OnResize(EventArgs e)
        {
            base.OnResize(e);
            RecalculateScrollBounds();
            InvalidateBackdrop();
        }

        // Right-side vertical scrollbar track
        private RectangleF GetScrollTrackRect()
        {
            float padY = 14f;
            return new RectangleF(Width - 13f, padY, 6f, Math.Max(20f, Height - padY * 2f));
        }

        private RectangleF GetScrollThumbRect()
        {
            RectangleF track = GetScrollTrackRect();
            if (_contentHeight <= Height || _maxScrollY <= 0) return RectangleF.Empty;

            float visibleRatio = (float)Height / _contentHeight;
            float thumbH = Math.Max(32f, track.Height * visibleRatio);
            float scrollRatio = (float)_scrollY / _maxScrollY;
            float thumbY = track.Top + scrollRatio * (track.Height - thumbH);
            return new RectangleF(track.X, thumbY, track.Width, thumbH);
        }

        protected override void OnMouseWheel(MouseEventArgs e)
        {
            base.OnMouseWheel(e);
            if (_autoVerticalScroll && _maxScrollY > 0)
            {
                int step = -(e.Delta / 120) * 36;
                ScrollY += step;
            }
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            if (_isDraggingThumb && _maxScrollY > 0)
            {
                RectangleF track = GetScrollTrackRect();
                RectangleF thumb = GetScrollThumbRect();
                float travel = Math.Max(1f, track.Height - thumb.Height);
                float dy = e.Y - _dragStartMouseY;
                int nextScroll = _dragStartScrollY + (int)Math.Round((dy / travel) * _maxScrollY);
                ScrollY = nextScroll;
                return;
            }

            if (_autoVerticalScroll && _maxScrollY > 0)
            {
                RectangleF hitTrack = GetScrollTrackRect();
                hitTrack.Inflate(6, 0);
                bool hovered = hitTrack.Contains(e.Location);
                if (_isThumbHovered != hovered)
                {
                    _isThumbHovered = hovered;
                    Cursor = hovered ? Cursors.Hand : Cursors.Default;
                    Invalidate();
                }
            }
        }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            if (e.Button != MouseButtons.Left || !_autoVerticalScroll || _maxScrollY <= 0)
                return;

            RectangleF thumb = GetScrollThumbRect();
            RectangleF hitThumb = thumb;
            hitThumb.Inflate(6, 2);

            if (hitThumb.Contains(e.Location))
            {
                _isDraggingThumb = true;
                _dragStartMouseY = e.Y;
                _dragStartScrollY = _scrollY;
                Capture = true;
                Invalidate();
                return;
            }

            RectangleF hitTrack = GetScrollTrackRect();
            hitTrack.Inflate(6, 0);
            if (hitTrack.Contains(e.Location))
            {
                float ratio = (e.Y - hitTrack.Top - thumb.Height / 2f) / Math.Max(1f, hitTrack.Height - thumb.Height);
                ScrollY = (int)Math.Round(Math.Max(0f, Math.Min(1f, ratio)) * _maxScrollY);
            }
        }

        protected override void OnMouseUp(MouseEventArgs e)
        {
            base.OnMouseUp(e);
            if (_isDraggingThumb)
            {
                _isDraggingThumb = false;
                Capture = false;
                Invalidate();
            }
        }

        protected override void OnMouseLeave(EventArgs e)
        {
            base.OnMouseLeave(e);
            if (_isThumbHovered && !_isDraggingThumb)
            {
                _isThumbHovered = false;
                Cursor = Cursors.Default;
                Invalidate();
            }
        }

        protected override void OnPaintBackground(PaintEventArgs e)
        {
            if (Parent == null)
            {
                base.OnPaintBackground(e);
                return;
            }

            // Paint parent solid background around rounded corners
            using (SolidBrush parentBrush = new SolidBrush(Parent.BackColor))
            {
                e.Graphics.FillRectangle(parentBrush, ClientRectangle);
            }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            g.InterpolationMode = InterpolationMode.HighQualityBicubic;

            RectangleF rect = new RectangleF(0.5f, 0.5f, Width - 1f, Height - 1f);
            if (rect.Width <= 2 || rect.Height <= 2) return;

            float radius = Math.Min(_cornerRadius, Math.Min(rect.Width, rect.Height) / 2f);

            using (GraphicsPath cardPath = CreateRoundedPath(rect, radius))
            {
                GraphicsState clipState = g.Save();
                g.SetClip(cardPath);

                // 1. Draw blurred backdrop captured from parent & underlying sibling controls
                if (_enableBlur && _blurRadius > 0 && Parent != null && !DesignMode)
                {
                    EnsureBackdropBitmap();
                    if (_cachedBlur != null)
                    {
                        g.DrawImage(_cachedBlur, new Rectangle(0, 0, Width, Height));
                    }
                }

                // 2. Translucent frosted dark glass fill
                using (SolidBrush tintBrush = new SolidBrush(Color.FromArgb(_glassOpacity, _glassTintColor)))
                {
                    g.FillPath(tintBrush, cardPath);
                }

                // 3. Subtle diagonal glass sheen & cyan ambient tint
                Color sheenStart = Color.FromArgb(26, 255, 255, 255);
                Color sheenEnd = _useCyanBorder
                    ? Color.FromArgb(14, _accentColor.R, _accentColor.G, _accentColor.B)
                    : Color.FromArgb(6, 255, 255, 255);

                using (LinearGradientBrush sheenBrush = new LinearGradientBrush(
                    rect, sheenStart, sheenEnd, 45f))
                {
                    g.FillPath(sheenBrush, cardPath);
                }

                // 4. coss UI top specular highlight inside glass edge
                using (Pen topSheenPen = new Pen(Color.FromArgb(58, 255, 255, 255), 1f))
                {
                    g.DrawLine(topSheenPen, rect.Left + 2, rect.Top + 1f, rect.Right - 2, rect.Top + 1f);
                }

                // 5. Sleek dark/cyan right-side vertical scrollbar when child controls overflow
                if (_autoVerticalScroll && _maxScrollY > 0)
                {
                    RectangleF track = GetScrollTrackRect();
                    RectangleF thumb = GetScrollThumbRect();

                    using (GraphicsPath trackPath = CreateVerticalCapsulePath(track))
                    using (SolidBrush trackBrush = new SolidBrush(Color.FromArgb(110, 24, 24, 28)))
                    {
                        g.FillPath(trackBrush, trackPath);
                    }

                    Color thumbColor = (_isDraggingThumb || _isThumbHovered)
                        ? _accentHoverColor
                        : Color.FromArgb(190, _accentColor);

                    using (GraphicsPath thumbPath = CreateVerticalCapsulePath(thumb))
                    using (SolidBrush thumbBrush = new SolidBrush(thumbColor))
                    {
                        g.FillPath(thumbBrush, thumbPath);
                    }
                }

                g.Restore(clipState);

                // 6. Crisp frosted glass rim border
                Color borderCol = _useCyanBorder
                    ? Color.FromArgb(72, _accentColor.R, _accentColor.G, _accentColor.B)
                    : Color.FromArgb(46, 255, 255, 255);

                using (Pen borderPen = new Pen(borderCol, 1f))
                {
                    g.DrawPath(borderPen, cardPath);
                }
            }

            base.OnPaint(e);
        }

        private void EnsureBackdropBitmap()
        {
            if (_cachedBlur != null || _isCapturing || Parent == null || Width <= 0 || Height <= 0)
                return;

            _isCapturing = true;
            try
            {
                using (Bitmap raw = new Bitmap(Width, Height, PixelFormat.Format32bppArgb))
                using (Graphics bg = Graphics.FromImage(raw))
                {
                    bg.Clear(Parent.BackColor);

                    if (Parent.BackgroundImage != null)
                    {
                        bg.DrawImage(
                            Parent.BackgroundImage,
                            new Rectangle(0, 0, Width, Height),
                            new Rectangle(Left, Top, Width, Height),
                            GraphicsUnit.Pixel);
                    }

                    // Render sibling controls positioned behind this panel in Z-order
                    int myIndex = Parent.Controls.GetChildIndex(this);
                    for (int i = Parent.Controls.Count - 1; i > myIndex; i--)
                    {
                        Control sibling = Parent.Controls[i];
                        if (!sibling.Visible || !sibling.Bounds.IntersectsWith(Bounds))
                            continue;

                        using (Bitmap sibBmp = new Bitmap(sibling.Width, sibling.Height, PixelFormat.Format32bppArgb))
                        {
                            sibling.DrawToBitmap(sibBmp, new Rectangle(0, 0, sibling.Width, sibling.Height));
                            bg.DrawImageUnscaled(sibBmp, sibling.Left - Left, sibling.Top - Top);
                        }
                    }

                    _cachedBlur = CreateBlurredCopy(raw, _blurRadius);
                }
            }
            catch
            {
                _cachedBlur = null;
            }
            finally
            {
                _isCapturing = false;
            }
        }

        private static Bitmap CreateBlurredCopy(Bitmap source, int radius)
        {
            int scale = radius >= 12 ? 4 : 3;
            int w = Math.Max(4, source.Width / scale);
            int h = Math.Max(4, source.Height / scale);

            Bitmap small = new Bitmap(w, h, PixelFormat.Format32bppArgb);
            using (Graphics g = Graphics.FromImage(small))
            {
                g.InterpolationMode = InterpolationMode.HighQualityBilinear;
                g.DrawImage(source, new Rectangle(0, 0, w, h));
            }

            int scaledRadius = Math.Max(1, radius / scale);
            ApplyBoxBlur(small, scaledRadius);
            ApplyBoxBlur(small, scaledRadius);
            return small;
        }

        private static void ApplyBoxBlur(Bitmap bmp, int radius)
        {
            int w = bmp.Width;
            int h = bmp.Height;
            Rectangle rect = new Rectangle(0, 0, w, h);
            BitmapData data = bmp.LockBits(rect, ImageLockMode.ReadWrite, PixelFormat.Format32bppArgb);

            int stride = data.Stride;
            int byteCount = stride * h;
            byte[] src = new byte[byteCount];
            byte[] dst = new byte[byteCount];
            Marshal.Copy(data.Scan0, src, 0, byteCount);

            int div = radius * 2 + 1;

            // Horizontal pass
            for (int y = 0; y < h; y++)
            {
                int rowOffset = y * stride;
                for (int x = 0; x < w; x++)
                {
                    int b = 0, g = 0, r = 0, a = 0;
                    for (int k = -radius; k <= radius; k++)
                    {
                        int px = Math.Max(0, Math.Min(w - 1, x + k));
                        int idx = rowOffset + px * 4;
                        b += src[idx];
                        g += src[idx + 1];
                        r += src[idx + 2];
                        a += src[idx + 3];
                    }
                    int outIdx = rowOffset + x * 4;
                    dst[outIdx] = (byte)(b / div);
                    dst[outIdx + 1] = (byte)(g / div);
                    dst[outIdx + 2] = (byte)(r / div);
                    dst[outIdx + 3] = (byte)(a / div);
                }
            }

            // Vertical pass
            for (int x = 0; x < w; x++)
            {
                for (int y = 0; y < h; y++)
                {
                    int b = 0, g = 0, r = 0, a = 0;
                    for (int k = -radius; k <= radius; k++)
                    {
                        int py = Math.Max(0, Math.Min(h - 1, y + k));
                        int idx = py * stride + x * 4;
                        b += dst[idx];
                        g += dst[idx + 1];
                        r += dst[idx + 2];
                        a += dst[idx + 3];
                    }
                    int outIdx = y * stride + x * 4;
                    src[outIdx] = (byte)(b / div);
                    src[outIdx + 1] = (byte)(g / div);
                    src[outIdx + 2] = (byte)(r / div);
                    src[outIdx + 3] = (byte)(a / div);
                }
            }

            Marshal.Copy(src, 0, data.Scan0, byteCount);
            bmp.UnlockBits(data);
        }

        private static GraphicsPath CreateVerticalCapsulePath(RectangleF rect)
        {
            GraphicsPath path = new GraphicsPath();
            float d = rect.Width;
            if (rect.Height <= d)
            {
                path.AddEllipse(rect);
                return path;
            }
            path.AddArc(rect.X, rect.Y, d, d, 180, 180);
            path.AddArc(rect.X, rect.Bottom - d, d, d, 0, 180);
            path.CloseFigure();
            return path;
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
                if (_cachedBlur != null)
                {
                    _cachedBlur.Dispose();
                    _cachedBlur = null;
                }
                if (components != null) components.Dispose();
            }
            base.Dispose(disposing);
        }
    }
}
