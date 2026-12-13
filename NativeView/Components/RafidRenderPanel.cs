// RafidRenderPanel.cs
// A WinForms Panel that suppresses background erasing and WM_ERASEBKGND
// so the native DLL can own every pixel without flicker.

using System.Windows.Forms;

namespace NativeView.Components
{
    public sealed class RafidRenderPanel : Panel
    {
        public RafidRenderPanel()
        {
            SetStyle(
                ControlStyles.AllPaintingInWmPaint |
                ControlStyles.UserPaint            |
                ControlStyles.Opaque,
                true);
            DoubleBuffered = false;
        }

        protected override void OnPaintBackground(System.Windows.Forms.PaintEventArgs e)
        {
            // intentionally empty — the native renderer owns this surface
        }
    }
}
