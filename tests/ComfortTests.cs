// Build separately, alongside Comfort.cs. Never runs the live-user class.
// csc /nologo /codepage:65001 /out:ComfortTests.exe Comfort.cs ComfortTests.cs
using System;
using System.IO;
using System.Text;
using ChroniconCommunity;

internal static class ComfortTests
{
    private const string Source =
        "[STARTUP]\r\nversioncheck=\"1.63.2\"\r\n" +
        "[GUI]\r\nnoflash=\"0\"\r\nshowdots=\"1\"\r\nenemyhits=\"1\"\r\n" +
        "[GAMEPLAY]\r\nscreenshake=\"0.70\"\r\n[VIDEO]\r\nparticle_intensity=\"1\"\r\n" +
        "brightness=\"1\"\r\n[SHADER]\r\nbloom=\"1\"\r\nheat=\"1\"\r\nwater=\"1\"\r\n" +
        "[OTHER]\r\nheat=\"1\"\r\ncomment=\"简中设置\"\r\n";
    private static readonly Encoding Utf8 = new UTF8Encoding(false);
    private static readonly Action Ready = delegate {};
    private static int passed;
    private static void Test(bool state, string label)
    {
        if (!state) throw new Exception(label);
        passed++;
    }
    private static void Reject(Action action, string label)
    {
        try { action(); }
        catch(IOException) { passed++; return; }
        throw new Exception(label);
    }
    private static string Read(string f) { return Convert.ToBase64String(File.ReadAllBytes(f)); }

    internal static void Main(string[] args)
    {
        string root = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "fixture-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(root);
        string file = Path.Combine(root, "options.cfg"), backup = Path.Combine(root, "ChroniconComfort-v1.bak");
        var profile = new ComfortProfile(root);
        try
        {
            string goal = Source.Replace("noflash=\"0\"", "noflash=\"1\"")
                .Replace("screenshake=\"0.70\"", "screenshake=\"0\"")
                .Replace("bloom=\"1\"\r\nheat=\"1\"", "bloom=\"0\"\r\nheat=\"0\"");

            foreach (bool bom in new bool[]{false, true})
            {
                string start = bom ? Source.Replace("\r\n", "\n").TrimEnd() : Source;
                string target = bom ? goal.Replace("\r\n", "\n").TrimEnd() : goal;
                File.WriteAllText(file, start, new UTF8Encoding(bom));
                string orig = Read(file);
                Test(profile.Probe(false) && !profile.Probe(true), "ready");
                profile.Change(true, Ready);
                Test(File.ReadAllText(file, Utf8) == target, "exact edits including secondary section");
                Test(profile.Probe(true) && !File.ReadAllText(backup).Contains("showdots"), "only settings in backup");
                string saved = Read(backup);
                profile.Change(true, Ready);
                Test(Read(backup) == saved && File.ReadAllText(file, Utf8) == target, "reapply");
                profile.Change(false, Ready);
                Test(!profile.Probe(true) && Read(file) == orig, "roundtrip");
                profile.Change(false, Ready);
                Test(!File.Exists(backup) && Read(file) == orig, "idempotent restore");
            }

            File.WriteAllText(file, Source, Utf8);
            Reject(delegate { profile.Change(true, delegate { throw new IOException("busy"); }); }, "game running");
            Test(!File.Exists(backup) && File.ReadAllText(file) == Source, "no writes on busy");
            profile.Change(true, Ready);
            string changed = goal.Replace("screenshake=\"0\"", "screenshake=\"0.35\"").Replace("water=\"1\"", "water=\"0\"");
            File.WriteAllText(file, changed, Utf8);
            profile.Change(false, Ready);
            Test(File.ReadAllText(file) == Source.Replace("0.70", "0.35").Replace("water=\"1\"", "water=\"0\""),
                "restore keeps manual slider and unrelated change");

            foreach (string invalid in new [] {
                Source.Replace("1.63.2", "1.63.3"),
                Source.Replace("bloom=\"1\"", "bloom=\"7\""),
                Source.Replace("heat=\"1\"", "foo=\"1\""),
                Source.Replace("noflash=\"0\"", "noflash=\"0\"\r\nNoFlash=\"1\""),
                Source.Replace("screenshake=\"0.70\"", "screenshake=\"NaN\""),
                Source.Replace("[SHADER]", "[SOMETHING]"),
                Source + "\0", Source + new string('a', 65537)
            })
            {
                File.WriteAllText(file, invalid, Utf8);
                Reject(delegate { profile.Change(true, Ready); }, "bad input");
                Test(!File.Exists(backup) && File.ReadAllText(file, Utf8) == invalid, "preserve bad input");
            }
            File.WriteAllText(file, Source, Utf8);
            profile.Change(true, Ready);
            string bakText = File.ReadAllText(backup);
            string corrupt = bakText.Replace("0.70", "0.25");
            File.WriteAllText(backup, corrupt, Utf8);
            Reject(delegate { profile.Change(false, Ready); }, "bad backup");
            Test(File.ReadAllText(backup) == corrupt && File.ReadAllText(file) == goal, "preserve bad backup");
            File.WriteAllText(backup, bakText, Utf8);
            profile.Change(false, Ready);
            int checks = 0;
            using (new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.Read))
            {
                Reject(delegate { profile.Change(true, Ready); }, "file in use");
                Test(!File.Exists(backup) && File.ReadAllText(file) == Source, "locked settings untouched");
            }
            Reject(delegate {
                profile.Change(true, delegate {
                    if (++checks == 3) throw new IOException("game started");
                });
            }, "game opened while applying");
            Test(!File.Exists(backup) && File.ReadAllText(file) == Source, "no false opt-in on failure");
            checks = 0;
            Reject(delegate {
                profile.Change(true, delegate {
                    if (++checks == 3) File.AppendAllText(file, "unrelated=123", Utf8);
                });
            }, "concurrent setting update");
            Test(File.ReadAllText(file) == Source + "unrelated=123", "concurrent change preserved");
            profile.Change(false, Ready);
            Test(!File.Exists(backup) && Directory.GetFiles(root).Length == 1, "no temporary files");
            if (args.Length == 1)
            {
                // Input is read-only. Perform all writes in the isolated fixture.
                byte[] sample = File.ReadAllBytes(args[0]);
                File.WriteAllBytes(file, sample);
                string old = Read(file);
                profile.Change(true, Ready);
                Test(profile.Probe(true), "user layout accepted");
                profile.Change(false, Ready);
                Test(Read(file) == old, "user layout roundtrip");
            }
            Console.WriteLine("Comfort checks passed: " + passed);
        }
        finally
        {
            File.Delete(file);
            File.Delete(backup);
            Directory.Delete(root, false);
        }
    }
}
