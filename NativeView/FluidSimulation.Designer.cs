namespace NativeView
{
    partial class FluidSimulation
    {
        /// <summary>
        /// Required designer variable.
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// Clean up any resources being used.
        /// </summary>
        /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        /// <summary>
        /// Required method for Designer support - do not modify
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            this.settingsPanel = new NativeView.Components.RafidGlassPanel();
            this.SuspendLayout();
            // 
            // settingsPanel — DockStyle.Right so it always fills the full form height
            // 
            this.settingsPanel.AccentColor      = System.Drawing.Color.FromArgb(6, 182, 212);
            this.settingsPanel.BackColor        = System.Drawing.Color.Transparent;
            this.settingsPanel.CornerRadius     = 0;
            this.settingsPanel.ForeColor        = System.Drawing.Color.FromArgb(244, 244, 245);
            this.settingsPanel.GlassOpacity     = 160;
            this.settingsPanel.GlassTintColor   = System.Drawing.Color.FromArgb(10, 11, 16);
            this.settingsPanel.Dock             = System.Windows.Forms.DockStyle.Right;
            this.settingsPanel.Width            = 285;
            this.settingsPanel.Name             = "settingsPanel";
            this.settingsPanel.Padding          = new System.Windows.Forms.Padding(0, 0, 0, 0);
            this.settingsPanel.ScrollY          = 0;
            this.settingsPanel.TabIndex         = 0;
            this.settingsPanel.UseCyanBorder    = false;
            this.settingsPanel.EnableBlur       = false;
            // 
            // FluidSimulation
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode       = System.Windows.Forms.AutoScaleMode.Font;
            this.BackColor           = System.Drawing.Color.FromArgb(9, 9, 11);
            this.ClientSize          = new System.Drawing.Size(1280, 780);
            this.MinimumSize         = new System.Drawing.Size(960, 600);
            this.Controls.Add(this.settingsPanel);
            this.Name          = "FluidSimulation";
            this.StartPosition = System.Windows.Forms.FormStartPosition.CenterScreen;
            this.Text          = "Fluid Simulation";
            this.Load         += new System.EventHandler(this.FluidSimulation_Load);
            this.ResumeLayout(false);
        }

        #endregion

        private Components.RafidGlassPanel settingsPanel;
    }
}