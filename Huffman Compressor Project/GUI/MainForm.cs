using System;
using System.IO;
using System.Diagnostics;
using System.Linq;
using System.Windows.Forms;
using System.Drawing;

class MainForm : Form
{
    TextBox source = new TextBox(), output = new TextBox();
    CheckBox repeat = new CheckBox();
    TextBox log = new TextBox();
    Button compress, decompress;

    [STAThread]
    static void Main()
    {
        Application.EnableVisualStyles();
        Application.Run(new MainForm());
    }

    MainForm()
    {
        Text = "Huffman Compressor";
        ClientSize = new Size(620, 430);
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        Add(new Label { Text = "Input file or folder" }, 20, 20, 300, 24);
        source.ReadOnly = true;
        Add(source, 20, 48, 580, 25);
        AddButton("Choose file", 20, 80, () => {
            using var dialog = new OpenFileDialog();
            if (dialog.ShowDialog() == DialogResult.OK) source.Text = dialog.FileName;
        });
        AddButton("Choose folder", 180, 80, () => ChooseFolder(source));
        Add(new Label { Text = "Output folder" }, 20, 125, 300, 24);
        output.ReadOnly = true;
        Add(output, 20, 150, 580, 25);
        AddButton("Browse", 20, 182, () => ChooseFolder(output));
        repeat.Text = "Recursive compression";
        Add(repeat, 190, 182, 250, 30);
        compress = AddButton("Compress", 20, 225, () => Run("-c"));
        decompress = AddButton("Decompress", 180, 225, () => Run("-d"));
        log.Multiline = true; log.ReadOnly = true; log.ScrollBars = ScrollBars.Vertical;
        Add(log, 20, 270, 580, 140);
    }

    void Add(Control control, int x, int y, int w, int h)
    {
        control.SetBounds(x, y, w, h); Controls.Add(control);
    }
    Button AddButton(string text, int x, int y, Action action)
    {
        Button button = new Button { Text = text };
        button.Click += (sender, args) => action();
        Add(button, x, y, 150, 32); return button;
    }
    void ChooseFolder(TextBox field)
    {
        using var dialog = new FolderBrowserDialog();
        if (dialog.ShowDialog() == DialogResult.OK) field.Text = dialog.SelectedPath;
    }
    async void Run(string mode)
    {
        string app = Path.Combine(AppContext.BaseDirectory, "Application.exe");
        if (!File.Exists(app)) { MessageBox.Show("Build Huffman.vcxproj first."); return; }
        if (source.Text == "" || !Directory.Exists(output.Text)) { MessageBox.Show("Choose input and output folder."); return; }
        compress.Enabled = decompress.Enabled = false;
        log.Clear();
        try
        {
            string destination = output.Text;
            bool recursive = repeat.Checked;
            string[] files = File.Exists(source.Text) ? new[] { source.Text } : Directory.GetFiles(source.Text).Where(f => {
                string ext = Path.GetExtension(f).ToLowerInvariant();
                return mode == "-c" ? ext != ".com" && ext != ".cod" : ext == ".com";
            }).ToArray();
            int passed = 0;
            foreach (string file in files)
            {
                var info = new ProcessStartInfo(app) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true };
                info.ArgumentList.Add(mode); info.ArgumentList.Add(file);
                info.ArgumentList.Add("-o"); info.ArgumentList.Add(destination);
                if (mode == "-c" && recursive) info.ArgumentList.Add("--recursive");
                using var process = Process.Start(info);
                string report = await process.StandardOutput.ReadToEndAsync();
                await process.WaitForExitAsync();
                if (process.ExitCode == 0) passed++;
                log.AppendText(Path.GetFileName(file) + ": " + (process.ExitCode == 0 ? "Success" : "Failed") + Environment.NewLine + report + Environment.NewLine);
            }
            MessageBox.Show(files.Length == 0 ? "No matching files." : $"Completed {passed} of {files.Length} files.");
        }
        catch (Exception ex) { MessageBox.Show(ex.Message); }
        finally { compress.Enabled = decompress.Enabled = true; }
    }
}
