using System;
using System.IO;
using System.IO.Compression;
using System.Windows.Forms;
using System.Diagnostics;
using System.Reflection;

[assembly: AssemblyTitle("Genesis Setup")]
[assembly: AssemblyVersion("0.1.0.2")]
class Installer {
    [STAThread]
    static int Main(string[] args) {
        string work = Path.Combine(Path.GetTempPath(), "Genesis-" + Guid.NewGuid().ToString("N"));
        try {
            Directory.CreateDirectory(work);
            using (Stream bytes = Assembly.GetExecutingAssembly().GetManifestResourceStream("Payload"))
            using (ZipArchive archive = new ZipArchive(bytes, ZipArchiveMode.Read)) {
                archive.ExtractToDirectory(work);
            }
            string option = args.Length == 1 && args[0] == "--uninstall" ? " -Remove" : "";
            string exe = Path.Combine(Environment.SystemDirectory, @"WindowsPowerShell\v1.0\powershell.exe");
            var start = new ProcessStartInfo(exe, "-NoProfile -File \"" + Path.Combine(work,"Setup.ps1") + "\"" + option);
            start.WorkingDirectory = work;
            start.UseShellExecute = false;
            start.CreateNoWindow = true;
            start.RedirectStandardError = true;
            using (Process child = Process.Start(start)) {
                string error = child.StandardError.ReadToEnd().Trim();
                child.WaitForExit();
                if (child.ExitCode != 0 && error.Length > 0) {
                    MessageBox.Show(error, "Genesis setup", MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
                return child.ExitCode;
            }
        } catch (Exception e) {
            MessageBox.Show(e.Message, "Genesis setup", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 1;
        } finally {
            if (Directory.Exists(work)) Directory.Delete(work,true);
        }
    }
}
