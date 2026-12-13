// RafidDarkLabel.cs
// Transparent label that works on RafidGlassPanel (and any dark parent).
// Simply skips background painting entirely — the parent glass surface
// shows through, then we draw only the text.

using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Windows.Forms;

namespace NativeView.Components
{
    internal sealed class RafidDarkLabel : Label
    {
        public RafidDarkLabel()
        {
            SetStyle(
                ControlStyles.OptimizedDoubleBuffer        |
                ControlStyles.AllPaintingInWmPaint         |
                ControlStyles.ResizeRedraw                 |
                ControlStyles.UserPaint                    |
                ControlStyles.SupportsTransparentBackColor,
                true);
            BackColor = Color.Transparent;
        }

        protected override void OnPaintBackground(PaintEventArgs e)
        {
            Graphics g = e.Graphics;

            // 1. Explicit solid colour (section bar / divider) — just fill it.
            if (BackColor.A > 0)
            {
                using (var b = new SolidBrush(BackColor))
                    g.FillRectangle(b, ClientRectangle);
                return;
            }

            // 2. Transparent label — repaint the parent glass behind us. A label is
            //    a real child window; leaving its background unpainted lets it show
            //    stale pixels recycled from the double-buffer (the "overlap" bug).
            var panel = Parent as RafidGlassPanel;
            if (panel != null)
            {
                GraphicsState state = g.Save();
                g.TranslateTransform(-Left, -Top);
                g.SetClip(new Rectangle(Left, Top, Width, Height));
                panel.PaintGlassInto(g, new Rectangle(Left, Top, Width, Height));
                g.Restore(state);
                return;
            }

            // 3. Fallback — opaque parent colour.
            if (Parent != null)
            {
                using (var b = new SolidBrush(Parent.BackColor))
                    g.FillRectangle(b, ClientRectangle);
            }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
            using (var sf = new StringFormat
            {
                Alignment     = StringAlignment.Near,
                LineAlignment = StringAlignment.Center,
                FormatFlags   = StringFormatFlags.NoWrap,
                Trimming      = StringTrimming.EllipsisCharacter
            })
            using (var br = new SolidBrush(ForeColor))
                g.DrawString(Text, Font, br, ClientRectangle, sf);
        }
    }
}
