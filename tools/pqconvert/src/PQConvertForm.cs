// WinForms frontend. All encoding remains in pqconvert.exe (C99).
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;

internal sealed class ConverterForm : Form
{
    private readonly string encoder;
    private readonly TextBox input = new TextBox(), output = new TextBox(), log = new TextBox();
    private readonly ComboBox format = new ComboBox(), size = new ComboBox(), compression = new ComboBox(), channels = new ComboBox();
    private readonly CheckBox loop = new CheckBox(), overwrite = new CheckBox();
    private readonly Button browse = new Button(), save = new Button(), convert = new Button();
    private readonly Label status = new Label(), options = new Label();
    private readonly Panel imageOptions = new Panel(), audioOptions = new Panel();
    private bool busy, settingOutput;
    private static readonly string[] AudioExtensions = { ".wav", ".mp3", ".ogg", ".flac", ".m4a", ".aac", ".opus", ".aiff", ".wma" };

    public ConverterForm(string exe)
    {
        encoder = exe;
        Text = "PQConvert"; ClientSize = new Size(806, 390); MinimumSize = new Size(822, 429);
        string artPath = Path.Combine(Path.GetDirectoryName(encoder), "art", "morgana.png");
        if (File.Exists(artPath)) { using (Image art = Image.FromFile(artPath)) { BackgroundImage = new Bitmap(art); } }
        StartPosition = FormStartPosition.CenterScreen; Font = SystemFonts.MessageBoxFont;
        AllowDrop = true; AutoScaleMode = AutoScaleMode.Dpi; DoubleBuffered = true; ResizeRedraw = true;
        AddLabel("Input file", 12, 15); Place(input, 12, 36, 498, 23); Place(browse, 518, 34, 80, 27); browse.Text = "Browse...";
        AddLabel("Output file", 12, 70); Place(output, 12, 91, 498, 23); Place(save, 518, 89, 80, 27); save.Text = "Save as...";
        input.Anchor = output.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
        browse.Anchor = save.Anchor = AnchorStyles.Top | AnchorStyles.Right;
        AddLabel("Convert to", 12, 126); Place(format, 12, 147, 240, 24);
        Setup(format, new string[] { "CTPK texture", "ADX audio", "OBJ model" });
        Place(options, 12, 180, 580, 19); options.Text = "Texture options";
        Place(imageOptions, 12, 200, 586, 61); Place(audioOptions, 12, 200, 586, 61);
        AddPanelLabel(imageOptions, "Canvas size", 0, 0); PlaceIn(imageOptions, size, 0, 22, 170, 24);
        Setup(size, new string[] { "Auto", "128x128", "256x128", "128x256", "256x256", "512x256", "256x512", "512x512", "1024x512", "512x1024", "1024x1024" });
        size.DropDownStyle = ComboBoxStyle.DropDown; // accept any supported power-of-two size
        AddPanelLabel(imageOptions, "Compression", 184, 0); PlaceIn(imageOptions, compression, 184, 22, 170, 24);
        Setup(compression, new string[] { "Auto alpha", "ETC1", "ETC1A4" });
        AddPanelLabel(audioOptions, "Channels", 0, 0); PlaceIn(audioOptions, channels, 0, 22, 170, 24);
        Setup(channels, new string[] { "Original", "Mono", "Stereo" });
        PlaceIn(audioOptions, loop, 184, 22, 240, 24); loop.Text = "Loop entire track"; loop.Checked = true;
        Place(overwrite, 12, 264, 260, 24); overwrite.Text = "Overwrite existing output";
        Place(convert, 474, 261, 124, 30); convert.Text = "Convert"; convert.Anchor = AnchorStyles.Top | AnchorStyles.Right;
        Place(status, 12, 296, 586, 20); status.Text = "Select or drop a file."; status.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
        Place(log, 12, 320, 586, 58); log.Multiline = true; log.ReadOnly = true; log.ScrollBars = ScrollBars.Vertical;
        log.Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right;
        browse.Click += delegate { PickInput(); }; save.Click += delegate { PickOutput(); };
        input.TextChanged += delegate { if (!settingOutput) SetDefaultOutput(); };
        format.SelectedIndexChanged += delegate { UpdateFormat(); SetDefaultOutput(); };
        convert.Click += async delegate { await ConvertFile(); };
        DragEnter += delegate(object sender, DragEventArgs e) { e.Effect = !busy && e.Data.GetDataPresent(DataFormats.FileDrop) ? DragDropEffects.Copy : DragDropEffects.None; };
        DragDrop += delegate(object sender, DragEventArgs e) { string[] files = e.Data.GetData(DataFormats.FileDrop) as string[]; if (!busy && files != null && files.Length > 0) SetInput(files[0]); };
        FormClosing += delegate(object sender, FormClosingEventArgs e) { if (busy) { e.Cancel = true; status.Text = "Conversion in progress."; } };
        AcceptButton = convert; UpdateFormat();
    }
    protected override void OnPaintBackground(PaintEventArgs e) {
        e.Graphics.Clear(BackColor);
        if (BackgroundImage != null) {
            int w = 180, h = (int)((long)w * BackgroundImage.Height / BackgroundImage.Width);
            e.Graphics.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;
            e.Graphics.DrawImage(BackgroundImage, ClientSize.Width - w - 8, Math.Max(0, (ClientSize.Height - h) / 2), w, h);
        }
    }
    private void Place(Control c, int x, int y, int w, int h) { PlaceIn(this, c, x, y, w, h); }
    private static void PlaceIn(Control parent, Control c, int x, int y, int w, int h) { c.SetBounds(x,y,w,h); parent.Controls.Add(c); }
    private void AddLabel(string text, int x, int y) { AddPanelLabel(this,text,x,y); }
    private static void AddPanelLabel(Control parent, string text, int x, int y) { Label l = new Label(); l.Text = text; PlaceIn(parent,l,x,y,170,19); }
    private static void Setup(ComboBox c, string[] items) { c.DropDownStyle=ComboBoxStyle.DropDownList; c.Items.AddRange(items); c.SelectedIndex=0; }
    private bool Model { get { return format.SelectedIndex == 2; } }
    private bool Audio { get { return format.SelectedIndex == 1; } }
    private void UpdateFormat() { imageOptions.Visible = !Audio && !Model; audioOptions.Visible = Audio; options.Text = Model ? "Static model export (bind pose)" : Audio ? "Audio options (32,728 Hz)" : "Texture options"; }
    private void SetDefaultOutput() { try { output.Text = String.IsNullOrWhiteSpace(input.Text) ? "" : Path.ChangeExtension(input.Text.Trim(),Model ? ".obj" : Audio ? ".adx" : ".ctpk"); } catch (ArgumentException) { output.Text = ""; } }
    private void SetInput(string path) { settingOutput=true; input.Text=path; string ext=Path.GetExtension(path).ToLowerInvariant(); format.SelectedIndex=(ext==".bam"||ext==".bcmdl"||ext==".cgfx")?2:Array.IndexOf(AudioExtensions,ext)>=0?1:0; settingOutput=false; SetDefaultOutput(); }
    private void PickInput() { using(OpenFileDialog d=new OpenFileDialog()) { d.Filter="Supported files|*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff;*.webp;*.wav;*.mp3;*.ogg;*.flac;*.m4a;*.aac;*.opus;*.aiff;*.wma;*.bam;*.bcmdl;*.cgfx|All files|*.*"; if(d.ShowDialog(this)==DialogResult.OK)SetInput(d.FileName); } }
    private void PickOutput() { using(SaveFileDialog d=new SaveFileDialog()) { d.Filter=Model?"Wavefront OBJ|*.obj":Audio?"ADX audio|*.adx":"CTPK texture|*.ctpk"; d.DefaultExt=Model?"obj":Audio?"adx":"ctpk"; d.OverwritePrompt=false; d.FileName=Path.GetFileName(output.Text); if(d.ShowDialog(this)==DialogResult.OK)output.Text=d.FileName; } }
    // Windows command-line quoting, including trailing backslashes and literal quotes.
    private static string Quote(string s) { StringBuilder b=new StringBuilder("\""); int sl=0; foreach(char c in s) { if(c=='\\'){sl++;continue;} if(c=='\"'){b.Append('\\',sl*2+1);b.Append(c);}else{b.Append('\\',sl);b.Append(c);}sl=0;} b.Append('\\',sl*2);b.Append('"');return b.ToString(); }
    private void SetBusy(bool value) { busy=value; foreach(Control c in new Control[]{input,output,browse,save,format,imageOptions,audioOptions,overwrite,convert})c.Enabled=!value; UseWaitCursor=value; }
    private async Task ConvertFile()
    {
        if(busy)return;
        try {
            string src=Path.GetFullPath(input.Text.Trim()), dst=Path.GetFullPath(output.Text.Trim());
            if(!File.Exists(src))throw new IOException("Select an existing input file.");
            if(String.Equals(src,dst,StringComparison.OrdinalIgnoreCase))throw new IOException("Input and output must differ.");
            if(!String.Equals(Path.GetExtension(dst),Model?".obj":Audio?".adx":".ctpk",StringComparison.OrdinalIgnoreCase))throw new IOException("Use the selected output format's extension.");
            if(File.Exists(dst)&&!overwrite.Checked)throw new IOException("Output already exists. Choose another file or enable overwrite.");
            var args=new List<string>{src,"-o",dst}; if(!Model)args.Add(Audio?"--audio":"--image");
            if(overwrite.Checked)args.Add("--force");
            if(Audio){if(channels.SelectedIndex==1)args.Add("--mono");if(channels.SelectedIndex==2)args.Add("--stereo");if(!loop.Checked)args.Add("--no-loop");}
            else if(!Model) { if(!String.Equals(size.Text.Trim(),"Auto",StringComparison.OrdinalIgnoreCase)){string[] xy=size.Text.Trim().ToLowerInvariant().Split('x');int w,h;if(xy.Length!=2||!Int32.TryParse(xy[0],out w)||!Int32.TryParse(xy[1],out h)||!ValidSize(w)||!ValidSize(h))throw new IOException("Canvas dimensions must be powers of two from 8 to 1024.");args.Add("--size");args.Add(w+"x"+h);}if(compression.SelectedIndex==1)args.Add("--etc1");if(compression.SelectedIndex==2)args.Add("--etc1a4"); }
            // The CLI normally pauses on double-click. --no-pause prevents a hidden child waiting on stdin.
            args.Add("--no-pause");
            string command=String.Join(" ",args.ConvertAll(Quote).ToArray());
            log.Clear();status.Text="Converting...";SetBusy(true);
            string result=await Task.Run(delegate {
                var info=new ProcessStartInfo(encoder,command); info.UseShellExecute=false;info.CreateNoWindow=true;info.RedirectStandardOutput=true;info.RedirectStandardError=true;info.WorkingDirectory=Path.GetDirectoryName(encoder);
                using(var p=new Process()){p.StartInfo=info;var err=new StringBuilder();p.ErrorDataReceived+=delegate(object s,DataReceivedEventArgs e){if(e.Data!=null)err.AppendLine(e.Data);};p.Start();p.BeginErrorReadLine();string stdout=p.StandardOutput.ReadToEnd();p.WaitForExit();if(p.ExitCode!=0)throw new IOException((stdout+err).Trim());return stdout+err;}
            });
            log.Text=result.Trim();status.Text="Saved: "+Path.GetFileName(dst);
        } catch(Exception ex){status.Text="Conversion failed.";log.Text=ex.Message;}
        finally {SetBusy(false);}
    }
    private static bool ValidSize(int x){return x>=8&&x<=1024&&(x&(x-1))==0;}
    [STAThread] private static void Main(string[] args){Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);if(args.Length!=1||!File.Exists(args[0])){MessageBox.Show("Launch pqconvert.exe to open this window.","PQConvert");return;}Application.Run(new ConverterForm(args[0]));}
}
