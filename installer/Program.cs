using System;
using System.Reflection;
using System.Windows.Forms;

[assembly: AssemblyTitle("Chronicon Community Mods")]
[assembly: AssemblyDescription("Unofficial high refresh and Simplified Chinese UI installer for Steam build 27687625")]
[assembly: AssemblyProduct("Chronicon Community Mods")]
[assembly: AssemblyVersion("1.1.0.0")]
[assembly: AssemblyInformationalVersion("1.1-beta")]

namespace ChroniconCommunity
{
    internal static class Program
    {
        [STAThread]
        private static int Main(string[] args)
        {
            if(args.Length==0){
                try {
                    Application.SetUnhandledExceptionMode(UnhandledExceptionMode.ThrowException);
                    Application.EnableVisualStyles();
                    Application.SetCompatibleTextRenderingDefault(false);
                    using(var window=new ModWindow())Application.Run(window);
                    return 0;
                } catch(Exception e){
                    string note=System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName=="zh"
                        ?"安装器遇到错误。请保留备份，重新检查游戏目录。"
                        :"Installer error. Keep the backup and recheck your game folder.";
                    MessageBox.Show(note+"\r\n\r\n"+e.GetType().Name+"\r\n"+e.Message,
                                    "Chronicon Community Mods",MessageBoxButtons.OK,MessageBoxIcon.Warning);
                    return 1;
                }
            }
            try {
                string[] actions={"--restore","--motion","--ui","--both"};
                if(args.Length!=2 || String.IsNullOrWhiteSpace(args[1]) ||
                  (args[0]!="--check" && Array.IndexOf(actions,args[0])<0))
                    throw new ArgumentException("ChroniconMods.exe --check|--restore|--motion|--ui|--both \"game directory\"");
                int mode=Array.IndexOf(actions,args[0]);
                if(mode>=0)Patch.Apply(args[1],mode);
                int result=Patch.Check(args[1]);
                if(mode>=0&&mode!=result)throw new InvalidOperationException("Result verification failed.");
                Console.WriteLine("OK "+result+" "+new[]{"original","motion","ui","both","reserved","v1.0-motion","v1.0-ui","v1.0-both"}[result]);
                return 0;
            } catch(Exception e){
                Console.Error.WriteLine(e.Message);
                return 1;
            }
        }
    }
}
