using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

namespace ChroniconCommunity
{
    // Independent, opt-in preset. The data and executable patches do not require it.
    internal static class Comfort
    {
        private const string Busy = "请先退出游戏及其他安装器。\r\nClose Chronicon and other installers first.";
        private static ComfortProfile Profile()
        {
            string local = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
            if (String.IsNullOrEmpty(local)) throw new IOException("LocalAppData unavailable.");
            return new ComfortProfile(Path.Combine(local, "Chronicon"));
        }
        private static bool Probe(bool active)
        {
            try { return Profile().Probe(active); }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
            catch (System.Security.SecurityException) { return false; }
        }
        public static bool Available { get { return Probe(false); } }
        // A backup means the user opted in. A manual edit inside the game must
        // not make the Restore operation disappear from the installer.
        public static bool Active { get { return Probe(true); } }
        internal static bool Inspect() { return Profile().Probe(true); }
        public static void Apply() { Change(true); }
        public static void Restore() { Change(false); }

        private static void Stopped()
        {
            Process[] processes = Process.GetProcessesByName("Chronicon");
            foreach (Process p in processes) p.Dispose();
            if (processes.Length != 0) throw new IOException(Busy);
        }

        private static void Change(bool enable)
        {
            using (var mutex = new Mutex(false, @"Local\Chronicon_UI4K_27687625"))
            {
                bool held = false;
                try
                {
                    try { held = mutex.WaitOne(0); } catch (AbandonedMutexException) { held = true; }
                    if (!held) throw new IOException(Busy);
                    Profile().Change(enable, Stopped);
                }
                finally { if (held) mutex.ReleaseMutex(); }
            }
        }
    }

    // Also exercised against isolated fixture folders by ComfortTests.cs.
    internal sealed class ComfortProfile
    {
        private const string Invalid = "舒适预设需要 1.63.2 的原版设置格式。\r\nExpected 1.63.2 options.cfg.";
        private const string Conflict = "设置已更改或备份无法校验。请检查后重试。\r\nSettings changed or backup is invalid. Check the files and retry.";
        private const string Header = "ChroniconComfort-v1/1.63.2\n";
        private static readonly string[] Keys = { "GUI/noflash", "GAMEPLAY/screenshake", "SHADER/bloom", "SHADER/heat" };
        private static readonly string[] Preset = { "1", "0", "0", "0" };
        // One character per byte preserves comments, non-ASCII text, BOM and line endings exactly.
        private static readonly Encoding Bytes = Encoding.GetEncoding(28591);
        private readonly string folder, config, backup;

        internal ComfortProfile(string root)
        {
            folder = root;
            config = Path.Combine(root, "options.cfg");
            backup = Path.Combine(root, "ChroniconComfort-v1.bak");
        }

        private static void Ordinary(string path)
        {
            if ((File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0) throw new IOException(Conflict);
        }
        private string Load(string path)
        {
            Ordinary(folder);
            Ordinary(path);
            if (new FileInfo(path).Length > 65536) throw new IOException(Conflict);
            return Bytes.GetString(File.ReadAllBytes(path));
        }

        private static decimal Value(int index, string text)
        {
            decimal n;
            if (text == null || text.Length > 16 || !Decimal.TryParse(text, NumberStyles.AllowDecimalPoint,
                CultureInfo.InvariantCulture, out n) || n < 0 || (index == 1 ? n > 100 : n != 0 && n != 1))
                throw new IOException(Invalid);
            return n;
        }

        // Only these four keys in these exact sections can change. Do not add
        // keys, rewrite the file with an INI serializer, or assume defaults.
        private static string Edit(string text, string[] original, string[] desired, bool restoring)
        {
            if (text.IndexOf('\0') >= 0) throw new IOException(Invalid);
            string section = "";
            bool version = false;
            var output = new StringBuilder(text.Length);
            int p = text.StartsWith("\u00ef\u00bb\u00bf", StringComparison.Ordinal) ? 3 : 0;
            output.Append(text, 0, p);
            while (p < text.Length)
            {
                int end = text.IndexOf('\n', p);
                end = end < 0 ? text.Length : end + 1;
                string line = text.Substring(p, end - p);
                p = end;
                string trimmed = line.Trim();
                if (trimmed.StartsWith("[", StringComparison.Ordinal))
                {
                    if (!trimmed.EndsWith("]", StringComparison.Ordinal)) throw new IOException(Invalid);
                    section = trimmed.Substring(1, trimmed.Length - 2).Trim().ToUpperInvariant();
                }
                else
                {
                    int eq = line.IndexOf('=');
                    if (eq >= 0)
                    {
                        string full = section + "/" + line.Substring(0, eq).Trim().ToLowerInvariant();
                        int i = Array.IndexOf(Keys, full);
                        if (full == "STARTUP/versioncheck")
                        {
                            if (version || line.Substring(eq + 1).Trim() != "\"1.63.2\"") throw new IOException(Invalid);
                            version = true;
                        }
                        else if (i >= 0)
                        {
                            Match m = Regex.Match(line.Substring(eq + 1), "^\\s*\"([0-9]+(?:\\.[0-9]+)?)\"\\s*$");
                            if (!m.Success || original[i] != null) throw new IOException(Invalid);
                            Group g = m.Groups[1];
                            decimal current = Value(i, original[i] = g.Value);
                            // A later manual change to this option wins over a restore.
                            if (desired != null && (!restoring || current == Value(i, Preset[i])))
                                line = line.Remove(eq + 1 + g.Index, g.Length).Insert(eq + 1 + g.Index, desired[i]);
                        }
                    }
                }
                output.Append(line);
            }
            if (!version || Array.IndexOf(original, null) >= 0) throw new IOException(Invalid);
            return output.ToString();
        }

        private static string Pack(string[] values)
        {
            string payload = Header;
            for (int i = 0; i < Keys.Length; i++) payload += Keys[i] + "=" + values[i] + "\n";
            using (var sha = SHA256.Create())
                return payload + Convert.ToBase64String(sha.ComputeHash(Bytes.GetBytes(payload))) + "\n";
        }

        private string[] ReadPrevious()
        {
            try { return DecodeBackup(); }
            catch (IOException ex)
            {
                throw new IOException("ChroniconComfort-v1.bak 预设备份损坏或无法读取，已保留原文件。\r\nThe preset backup ChroniconComfort-v1.bak is invalid or unreadable. It was not modified.", ex);
            }
        }
        private string[] DecodeBackup()
        {
            if (Directory.Exists(backup)) throw new IOException(Conflict);
            if (!File.Exists(backup)) return null;
            string contents = Load(backup);
            string[] lines = contents.Split('\n'), values = new string[Keys.Length];
            if (lines.Length != Keys.Length + 3) throw new IOException(Conflict);
            for (int i = 0; i < Keys.Length; i++)
            {
                string line = lines[i + 1];
                string value = line.Substring(line.IndexOf('=') + 1);
                if (!Regex.IsMatch(value, "^[0-9]+(?:\\.[0-9]+)?$")) throw new IOException(Conflict);
                Value(i, values[i] = value);
            }
            if (Pack(values) != contents) throw new IOException(Conflict);
            return values;
        }

        internal bool Probe(bool active)
        {
            if (!File.Exists(config)) throw new IOException("找不到 options.cfg。请先运行一次游戏，再正常退出。\r\nNo options.cfg found. Launch the game once, then exit normally.");
            Edit(Load(config), new string[Keys.Length], null, false);
            return ReadPrevious() != null || !active;
        }

        private void Install(string path, string next, string before, Action verifyStopped)
        {
            string stage = Path.Combine(folder, ".chronicon-comfort-" + Guid.NewGuid().ToString("N") + ".tmp");
            byte[] data = Bytes.GetBytes(next);
            bool created = false;
            try
            {
                using (var stream = new FileStream(stage, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                {
                    created = true;
                    stream.Write(data, 0, data.Length);
                    stream.Flush(true);
                }
                if (Load(stage) != next) throw new IOException(Conflict);
                verifyStopped();
                if (before == null) File.Move(stage, path);
                else
                {
                    if (Load(path) != before) throw new IOException(Conflict);
                    File.Replace(stage, path, null);
                }
                created = false;
                if (Load(path) != next) throw new IOException(Conflict);
            }
            finally { if (created) File.Delete(stage); }
        }

        internal void Change(bool enable, Action verifyStopped)
        {
            verifyStopped();
            string[] saved = ReadPrevious();
            if (!enable && saved == null) return;
            string before = Load(config);
            string[] current = new string[Keys.Length];
            string after = Edit(before, current, enable ? Preset : saved, !enable);
            // Check write access and sharing before creating an opt-in record.
            // No data is written by opening the existing file in this mode.
            if (before != after)
            {
                using (new FileStream(config, FileMode.Open, FileAccess.ReadWrite, FileShare.Read)) {}
            }
            bool first = saved == null;
            if (saved == null)
            {
                saved = current;
                Install(backup, Pack(saved), null, verifyStopped);
            }
            if (Load(backup) != Pack(saved)) throw new IOException(Conflict);
            try
            {
                if (before != after) Install(config, after, before, verifyStopped);
            }
            catch
            {
                // Drop only our own newly created record, and only when we
                // can prove the configuration never changed.
                if (first && Load(config) == before && Load(backup) == Pack(saved)) File.Delete(backup);
                throw;
            }
            if (!enable)
            {
                if (Load(config) != after || Load(backup) != Pack(saved)) throw new IOException(Conflict);
                File.Delete(backup);
            }
        }
    }
}
