using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

namespace NativeView.Components
{
    [DefaultEvent("SelectedIndexChanged")]
    public partial class RafidComboBox : UserControl
    {
        private readonly List<string> _items = new List<string>();
        private int _selectedIndex = -1;
        private string _placeholder = "Select option...";
        private int _cornerRadius = 8;
        private Color _accentColor = Color.FromArgb(6, 182, 212);
        private Color _accentHoverColor = Color.FromArgb(34, 211, 238);

        private bool _isHovered = false;
        private bool _isOpen = false;
        private ToolStripDropDown _dropDown;
        private ComboPopupPanel _popupPanel;

        public event EventHandler SelectedIndexChanged;

        public RafidComboBox()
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
            Size = new Size(220, 38);
            Cursor = Cursors.Hand;

            _items.AddRange(new string[]
            {
                "Cyan Accent (.NET 4.7.2)",
                "Slate Elevated",
                "High Contrast Zinc",
                "Minimal Outline"
            });
            _selectedIndex = 0;
        }

        [Category("NativeView")]
        [DesignerSerializationVisibility(DesignerSerializationVisibility.Content)]
        public List<string> Items
        {
            get { return _items; }
        }

        [Category("NativeView")]
        [DefaultValue(-1)]
        public int SelectedIndex
        {
            get { return _selectedIndex; }
            set
            {
                int clamped = (value >= -1 && value < _items.Count) ? value : -1;
                if (_selectedIndex != clamped)
                {
                    _selectedIndex = clamped;
                    Invalidate();
                    OnSelectedIndexChanged(EventArgs.Empty);
                }
            }
        }

        [Browsable(false)]
        public string SelectedItem
        {
            get
            {
                if (_selectedIndex >= 0 && _selectedIndex < _items.Count)
                    return _items[_selectedIndex];
                return null;
            }
        }

        [Category("NativeView")]
        [DefaultValue("Select option...")]
        public string Placeholder
        {
            get { return _placeholder; }
            set { _placeholder = value ?? string.Empty; Invalidate(); }
        }

        [Category("NativeView")]
        [DefaultValue(8)]
        public int CornerRadius
        {
            get { return _cornerRadius; }
            set { _cornerRadius = Math.Max(0, Math.Min(16, value)); Invalidate(); }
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
            if (e.Button == MouseButtons.Left && Enabled)
            {
                Focus();
                ToggleDropDown();
            }
        }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            base.OnKeyDown(e);
            if (!Enabled) return;

            if (e.KeyCode == Keys.Down)
            {
                if (_items.Count > 0)
                    SelectedIndex = Math.Min(_items.Count - 1, Math.Max(0, _selectedIndex + 1));
                e.Handled = true;
            }
            else if (e.KeyCode == Keys.Up)
            {
                if (_items.Count > 0)
                    SelectedIndex = Math.Max(0, _selectedIndex - 1);
                e.Handled = true;
            }
            else if (e.KeyCode == Keys.Enter || e.KeyCode == Keys.Space)
            {
                ToggleDropDown();
                e.Handled = true;
            }
        }

        private void ToggleDropDown()
        {
            if (_isOpen)
            {
                if (_dropDown != null) _dropDown.Close();
                return;
            }
            OpenDropDown();
        }

        private void OpenDropDown()
        {
            if (_items.Count == 0) return;

            _popupPanel = new ComboPopupPanel(_items, _selectedIndex, _accentColor, _accentHoverColor, _cornerRadius, Font);
            _popupPanel.Width = Width;
            _popupPanel.ItemChosen += delegate (int index)
            {
                SelectedIndex = index;
                if (_dropDown != null) _dropDown.Close();
            };

            ToolStripControlHost host = new ToolStripControlHost(_popupPanel);
            host.Margin = Padding.Empty;
            host.Padding = Padding.Empty;
            host.AutoSize = false;
            host.Size = _popupPanel.Size;

            _dropDown = new ToolStripDropDown();
            _dropDown.Padding = Padding.Empty;
            _dropDown.Margin = Padding.Empty;
            _dropDown.BackColor = Color.FromArgb(17, 17, 20);
            _dropDown.DropShadowEnabled = true;
            _dropDown.Items.Add(host);
            _dropDown.Closed += delegate
            {
                _isOpen = false;
                Invalidate();
            };

            _isOpen = true;
            Invalidate();
            _dropDown.Show(this, new Point(0, Height + 4));
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;

            RectangleF rect = new RectangleF(1.5f, 1.5f, Width - 3f, Height - 3f);
            float radius = Math.Min(_cornerRadius, Math.Min(rect.Width, rect.Height) / 2f);

            Color bgTop = _isHovered || _isOpen ? Color.FromArgb(28, 28, 33) : Color.FromArgb(20, 20, 24);
            Color bgBot = Color.FromArgb(17, 17, 20);
            Color border = (_isOpen || Focused)
                ? _accentColor
                : (_isHovered ? Color.FromArgb(63, 63, 70) : Color.FromArgb(39, 39, 42));

            if (!Enabled)
            {
                bgTop = Color.FromArgb(20, 20, 23);
                bgBot = bgTop;
                border = Color.FromArgb(35, 35, 38);
            }

            if ((_isOpen || Focused) && Enabled)
            {
                RectangleF haloRect = new RectangleF(0.5f, 0.5f, Width - 1f, Height - 1f);
                using (GraphicsPath haloPath = CreateRoundedPath(haloRect, radius + 1.5f))
                using (Pen haloPen = new Pen(Color.FromArgb(75, _accentColor), 1.5f))
                {
                    g.DrawPath(haloPen, haloPath);
                }
            }

            using (GraphicsPath path = CreateRoundedPath(rect, radius))
            using (LinearGradientBrush fill = new LinearGradientBrush(rect, bgTop, bgBot, LinearGradientMode.Vertical))
            {
                g.FillPath(fill, path);

                GraphicsState state = g.Save();
                g.SetClip(path);
                using (Pen hiPen = new Pen(Color.FromArgb(16, 255, 255, 255), 1f))
                {
                    g.DrawLine(hiPen, rect.Left + 2, rect.Top + 1f, rect.Right - 2, rect.Top + 1f);
                }
                g.Restore(state);

                using (Pen borderPen = new Pen(border, 1f))
                {
                    g.DrawPath(borderPen, path);
                }
            }

            string displayText = SelectedItem ?? _placeholder;
            Color textColor = !Enabled
                ? Color.FromArgb(82, 82, 91)
                : (SelectedItem != null ? ForeColor : Color.FromArgb(113, 113, 122));

            Rectangle textRect = new Rectangle(12, 0, Math.Max(10, Width - 38), Height);
            TextRenderer.DrawText(
                g,
                displayText,
                Font,
                textRect,
                textColor,
                TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);

            // Draw crisp chevron icon
            float cx = Width - 18f;
            float cy = Height / 2f;
            Color chevronColor = _isOpen ? _accentHoverColor : Color.FromArgb(161, 161, 170);
            if (!Enabled) chevronColor = Color.FromArgb(82, 82, 91);

            using (Pen chevPen = new Pen(chevronColor, 1.6f))
            {
                chevPen.StartCap = LineCap.Round;
                chevPen.EndCap = LineCap.Round;
                chevPen.LineJoin = LineJoin.Round;
                if (_isOpen)
                {
                    g.DrawLines(chevPen, new PointF[]
                    {
                        new PointF(cx - 4f, cy + 2f),
                        new PointF(cx, cy - 2f),
                        new PointF(cx + 4f, cy + 2f)
                    });
                }
                else
                {
                    g.DrawLines(chevPen, new PointF[]
                    {
                        new PointF(cx - 4f, cy - 2f),
                        new PointF(cx, cy + 2f),
                        new PointF(cx + 4f, cy - 2f)
                    });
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

        private sealed class ComboPopupPanel : Control
        {
            private readonly List<string> _items;
            private readonly int _selectedIndex;
            private readonly Color _accent;
            private readonly Color _accentHover;
            private readonly int _radius;
            private int _hoverIndex = -1;
            private const int RowHeight = 32;
            private const int PaddingV = 5;

            public event Action<int> ItemChosen;

            public ComboPopupPanel(
                List<string> items,
                int selectedIndex,
                Color accent,
                Color accentHover,
                int radius,
                Font font)
            {
                _items = items;
                _selectedIndex = selectedIndex;
                _accent = accent;
                _accentHover = accentHover;
                _radius = radius;
                Font = font;
                DoubleBuffered = true;
                BackColor = Color.FromArgb(17, 17, 20);
                Height = Math.Min(220, items.Count * RowHeight + PaddingV * 2);
                Cursor = Cursors.Hand;
            }

            protected override void OnMouseMove(MouseEventArgs e)
            {
                base.OnMouseMove(e);
                int idx = (e.Y - PaddingV) / RowHeight;
                if (idx < 0 || idx >= _items.Count) idx = -1;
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
                int idx = (e.Y - PaddingV) / RowHeight;
                if (idx >= 0 && idx < _items.Count)
                {
                    Action<int> handler = ItemChosen;
                    if (handler != null) handler(idx);
                }
            }

            protected override void OnPaint(PaintEventArgs e)
            {
                Graphics g = e.Graphics;
                g.SmoothingMode = SmoothingMode.AntiAlias;
                g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;

                RectangleF borderRect = new RectangleF(0.5f, 0.5f, Width - 1f, Height - 1f);
                using (SolidBrush bg = new SolidBrush(Color.FromArgb(17, 17, 20)))
                {
                    g.FillRectangle(bg, ClientRectangle);
                }

                for (int i = 0; i < _items.Count; i++)
                {
                    Rectangle itemRect = new Rectangle(5, PaddingV + i * RowHeight, Width - 10, RowHeight - 2);
                    bool isSelected = i == _selectedIndex;
                    bool isHovered = i == _hoverIndex;

                    if (isSelected || isHovered)
                    {
                        Color rowFill = isSelected
                            ? Color.FromArgb(32, _accent.R, _accent.G, _accent.B)
                            : Color.FromArgb(32, 32, 37);

                        using (GraphicsPath rowPath = CreateRoundedPath(itemRect, Math.Max(4, _radius - 2)))
                        using (SolidBrush rowBrush = new SolidBrush(rowFill))
                        {
                            g.FillPath(rowBrush, rowPath);
                        }
                    }

                    Color txtColor = isSelected ? _accentHover : Color.FromArgb(228, 228, 231);
                    Rectangle txtRect = new Rectangle(itemRect.X + 10, itemRect.Y, itemRect.Width - 30, itemRect.Height);
                    TextRenderer.DrawText(
                        g,
                        _items[i],
                        Font,
                        txtRect,
                        txtColor,
                        TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);

                    if (isSelected)
                    {
                        float cx = itemRect.Right - 14f;
                        float cy = itemRect.Y + itemRect.Height / 2f;
                        using (Pen chkPen = new Pen(_accentHover, 1.75f))
                        {
                            chkPen.StartCap = LineCap.Round;
                            chkPen.EndCap = LineCap.Round;
                            chkPen.LineJoin = LineJoin.Round;
                            g.DrawLines(chkPen, new PointF[]
                            {
                                new PointF(cx - 4f, cy),
                                new PointF(cx - 1f, cy + 3f),
                                new PointF(cx + 4.5f, cy - 3f)
                            });
                        }
                    }
                }

                using (Pen borderPen = new Pen(Color.FromArgb(46, 46, 52), 1f))
                {
                    g.DrawRectangle(borderPen, 0, 0, Width - 1, Height - 1);
                }
            }
        }
    }
}
