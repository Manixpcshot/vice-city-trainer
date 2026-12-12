using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Net;
using System.Reflection;
using System.Threading.Tasks;
using System.Windows.Forms;

[assembly: AssemblyTitle("Vice City Trainer Setup")]
[assembly: AssemblyProduct("Vice City Trainer")]
[assembly: AssemblyVersion("0.7.0.0")]

internal static class Program
{
    [STAThread]
    private static int Main(string[] args)
    {
        if (args.Length != 0)
        {
            try
            {
                if (args[0] == "--verify") { Console.WriteLine(Packages.Verify(Packages.Offline())); return 0; }
                if (args.Length == 2 && (args[0] == "--offline" || args[0] == "--online"))
                {
                    var path = Packages.Folder(args[1]);
                    Console.WriteLine(Packages.Install(path, args[0] == "--online" ? Packages.Online() : Packages.Offline()));
                    return 0;
                }
                return 2;
            }
            catch (Exception ex) { Console.Error.WriteLine(ex.Message); return 1; }
        }
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new SetupForm());
        return 0;
    }
}

internal sealed class SetupForm : Form
{
    private static readonly Color Ink = Color.FromArgb(20, 17, 33);
    private static readonly Color Box = Color.FromArgb(43, 35, 62);
    private static readonly Color Muted = Color.FromArgb(206, 194, 225);
    private static readonly Color Purple = Color.FromArgb(246, 115, 176);
    private static readonly Color Cyan = Color.FromArgb(124, 234, 224);
    private static readonly Dictionary<string, string[]> Copy = new Dictionary<string, string[]> {
        { "headline", new[] { "Vice City\r\nTrainer", "ترینر\r\nوایس‌سیتی" } },
        { "version", new[] { "WINDOWS SETUP  /  v", "نصب ویندوز  /  نسخهٔ " } },
        { "location", new[] { "VODKA folder", "پوشهٔ VODKA" } },
        { "hint", new[] { "Choose the folder that contains vodka.exe.", "پوشه‌ای رو انتخاب کن که فایل vodka.exe داخلشه." } },
        { "choose", new[] { "Browse", "انتخاب" } },
        { "online", new[] { "Install online", "نصب آنلاین" } },
        { "offline", new[] { "Install offline", "نصب آفلاین" } },
        { "onlineDesc", new[] { "Download the latest GitHub release", "دریافت آخرین نسخه از گیت‌هاب" } },
        { "offlineDesc", new[] { "Install the bundled version without internet", "نصب نسخهٔ داخل ستاپ، بدون اینترنت" } },
        { "ready", new[] { "Close the game before installing.", "قبل از نصب بازی رو ببند." } },
        { "fetch", new[] { "Downloading latest release…", "در حال دریافت آخرین نسخه…" } },
        { "installing", new[] { "Installing trainer…", "در حال نصب ترینر…" } },
        { "done", new[] { "Installed v{0}. Start the game and press F8.", "نسخهٔ {0} نصب شد. بازی رو اجرا کن و F8 رو بزن." } },
        { "folder", new[] { "Select the folder containing vodka.exe.", "پوشهٔ دارای vodka.exe رو انتخاب کن." } },
        { "busy", new[] { "Close VODKA and try again.", "VODKA رو ببند و دوباره امتحان کن." } },
        { "noRelease", new[] { "The latest release has no setup payload.", "بستهٔ نصب در آخرین ریلیز موجود نیست." } },
        { "network", new[] { "Download failed. Try again or use offline install.", "دانلود نشد. دوباره امتحان کن یا نصب آفلاین رو بزن." } },
        { "checksum", new[] { "Download could not be verified.", "صحت بستهٔ دانلودشده تأیید نشد." } },
        { "invalid", new[] { "The install package is invalid.", "بستهٔ نصب معتبر نیست." } },
        { "io", new[] { "Install could not write files. Close the game and check the folder.", "نوشتن فایل‌ها ممکن نشد. بازی رو ببند و پوشه رو بررسی کن." } },
        { "recovery", new[] { "The installer kept backup files in the VODKA folder.", "فایل‌های بازیابی در پوشهٔ VODKA نگه داشته شدن." } },
        { "repo", new[] { "GitHub repository ↗", "مخزن گیت‌هاب ↗" } }
    };
    private readonly Label title, tag, location, hint, onlineDesc, offlineDesc, status;
    private readonly TextBox folder;
    private readonly Button browse, english, persian, online, offline, repo;
    private readonly ProgressBar progress;
    private readonly Image hero;
    private readonly string version;
    private bool fa, busy, error;
    private string statusKey = "ready", installed;

    internal SetupForm()
    {
        version = Packages.ReadVersion();
        using (var stream = Packages.Resource("setup.hero"))
        using (var image = Image.FromStream(stream)) hero = new Bitmap(image);

        Text = "Vice City Trainer • Setup";
        StartPosition = FormStartPosition.CenterScreen;
        ClientSize = new Size(920, 580);
        AutoScaleMode = AutoScaleMode.Dpi;
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        DoubleBuffered = true;
        BackColor = Ink;
        Font = new Font("Segoe UI", 10);
        ForeColor = Color.White;

        title = LabelAt(35, 66, 369, 110, 30, true, Color.White);
        tag = LabelAt(36, 34, 366, 25, 10, true, Cyan);
        location = LabelAt(36, 192, 367, 24, 11, true, Color.White);
        hint = LabelAt(36, 258, 370, 26, 9.5f, false, Muted);
        folder = new TextBox { Location = new Point(36, 225), Size = new Size(264, 28),
            BackColor = Box, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
        Controls.Add(folder);
        browse = ButtonAt(311, 221, 88, 34, Box, Color.White);
        online = ButtonAt(36, 298, 362, 42, Purple, Ink);
        onlineDesc = LabelAt(36, 344, 367, 24, 9.5f, false, Muted);
        offline = ButtonAt(36, 380, 362, 42, Box, Color.White);
        offlineDesc = LabelAt(36, 426, 367, 24, 9.5f, false, Muted);
        status = LabelAt(36, 467, 367, 42, 9.5f, true, Cyan);
        progress = new ProgressBar { Location = new Point(36, 510), Size = new Size(362, 5),
            Style = ProgressBarStyle.Marquee, Visible = false, MarqueeAnimationSpeed = 30 };
        Controls.Add(progress);
        repo = ButtonAt(34, 533, 170, 28, Ink, Muted);
        english = ButtonAt(754, 25, 62, 33, Box, Color.White);
        persian = ButtonAt(824, 25, 69, 33, Box, Color.White);
        english.Text = "EN";
        persian.Text = "فارسی";

        browse.Click += delegate {
            using (var pick = new FolderBrowserDialog())
            {
                pick.Description = T("hint");
                pick.ShowNewFolderButton = false;
                if (Directory.Exists(folder.Text)) pick.SelectedPath = folder.Text;
                if (pick.ShowDialog(this) == DialogResult.OK) folder.Text = pick.SelectedPath;
            }
        };
        online.Click += async delegate { await InstallMode(true); };
        offline.Click += async delegate { await InstallMode(false); };
        persian.Click += delegate { fa = true; Localize(); };
        english.Click += delegate { fa = false; Localize(); };
        repo.Click += delegate { Process.Start("https://github.com/" + Packages.Repository); };
        FormClosing += delegate(object sender, FormClosingEventArgs e) { if (busy) e.Cancel = true; };
        Localize();
    }

    private Label LabelAt(int x, int y, int w, int h, float size, bool bold, Color color)
    {
        var label = new Label { Location = new Point(x, y), Size = new Size(w, h), ForeColor = color,
            BackColor = Color.Transparent, Font = new Font("Segoe UI", size, bold ? FontStyle.Bold : FontStyle.Regular) };
        Controls.Add(label);
        return label;
    }

    private Button ButtonAt(int x, int y, int w, int h, Color background, Color foreground)
    {
        var button = new Button { Location = new Point(x, y), Size = new Size(w, h), FlatStyle = FlatStyle.Flat,
            BackColor = background, ForeColor = foreground, UseVisualStyleBackColor = false,
            Font = new Font("Segoe UI", 10, FontStyle.Bold), Cursor = Cursors.Hand };
        button.FlatAppearance.BorderSize = 0;
        Controls.Add(button);
        return button;
    }

    private string T(string key) { return Copy[key][fa ? 1 : 0]; }

    private void Localize()
    {
        title.Text = T("headline");
        tag.Text = T("version") + version;
        location.Text = T("location");
        hint.Text = T("hint");
        browse.Text = T("choose");
        online.Text = T("online");
        offline.Text = T("offline");
        onlineDesc.Text = T("onlineDesc");
        offlineDesc.Text = T("offlineDesc");
        repo.Text = T("repo");
        foreach (var label in new[] { title, tag, location, hint, onlineDesc, offlineDesc, status })
        {
            label.RightToLeft = fa ? RightToLeft.Yes : RightToLeft.No;
            label.TextAlign = fa ? ContentAlignment.TopRight : ContentAlignment.TopLeft;
        }
        persian.BackColor = fa ? Cyan : Box;
        english.BackColor = fa ? Box : Cyan;
        persian.ForeColor = fa ? Ink : Color.White;
        english.ForeColor = fa ? Color.White : Ink;
        UpdateStatus();
    }

    private void UpdateStatus()
    {
        status.ForeColor = error ? Color.FromArgb(255, 171, 183) : Cyan;
        status.Text = statusKey == "done" ? String.Format(T(statusKey), installed) : T(statusKey);
    }

    private void Status(string key, bool failed = false)
    {
        statusKey = key;
        error = failed;
        UpdateStatus();
    }

    private async Task InstallMode(bool download)
    {
        string path;
        try { path = Packages.Folder(folder.Text); }
        catch { Status("folder", true); return; }

        foreach (var process in Process.GetProcessesByName("vodka"))
        {
            using (process)
            {
                try
                {
                    if (String.Equals(Path.GetDirectoryName(process.MainModule.FileName), path, StringComparison.OrdinalIgnoreCase))
                    { Status("busy", true); return; }
                }
                catch (System.ComponentModel.Win32Exception) { Status("busy", true); return; }
            }
        }

        busy = true;
        folder.Enabled = browse.Enabled = online.Enabled = offline.Enabled = false;
        progress.Visible = true;
        try
        {
            Status(download ? "fetch" : "installing");
            var payload = await Task.Run(() => download ? Packages.Online() : Packages.Offline());
            Status("installing");
            installed = await Task.Run(() => Packages.Install(path, payload));
            Status("done");
        }
        catch (Packages.SetupError ex) { Status(ex.Key, true); }
        catch (WebException) { Status("network", true); }
        catch (InvalidDataException) { Status("invalid", true); }
        catch (IOException ex) { Status(ex.Message.StartsWith("Recovery files:") ? "recovery" : "io", true); }
        catch (UnauthorizedAccessException) { Status("io", true); }
        catch (Exception) { Status(download ? "network" : "invalid", true); }
        finally
        {
            busy = false;
            progress.Visible = false;
            folder.Enabled = browse.Enabled = online.Enabled = offline.Enabled = true;
        }
    }

    protected override void OnPaintBackground(PaintEventArgs e)
    {
        base.OnPaintBackground(e);
        int start = ClientSize.Width * 46 / 100;
        var art = new Rectangle(start, 0, ClientSize.Width - start, ClientSize.Height);
        float cropWidth = hero.Height * ((float)art.Width / art.Height);
        var crop = new RectangleF(Math.Max(0, hero.Width - cropWidth), 0, Math.Min(hero.Width, cropWidth), hero.Height);
        e.Graphics.InterpolationMode = InterpolationMode.HighQualityBicubic;
        e.Graphics.DrawImage(hero, art, crop, GraphicsUnit.Pixel);
        using (var tint = new LinearGradientBrush(art, Color.FromArgb(145, Ink), Color.FromArgb(5, Ink), 0f))
            e.Graphics.FillRectangle(tint, art);
        using (var line = new SolidBrush(Purple)) e.Graphics.FillRectangle(line, 0, 0, start, 3);
    }

    protected override void Dispose(bool disposing)
    {
        if (disposing) hero.Dispose();
        base.Dispose(disposing);
    }
}
