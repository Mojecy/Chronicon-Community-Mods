using System;
using System.Reflection;
using System.Windows.Forms;

[assembly: AssemblyTitle("Chronicon Community Mods")]
[assembly: AssemblyDescription("Friendly combat effects, high refresh and Simplified Chinese UI for Steam build 27687625")]
[assembly: AssemblyProduct("Chronicon Community Mods")]
[assembly: AssemblyVersion("1.2.3.6")]
[assembly: AssemblyInformationalVersion("1.2.3-rc6")]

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
                bool ground=args.Length==6 && args[4]=="--ground-light";
                bool fx=(args.Length==5 || ground) && args[0]=="--fx";
                if(fx)args=new[]{args[1],args[args.Length-1],args[2],args[3]};
                if(args.Length!=(fx?4:2) || String.IsNullOrWhiteSpace(args[1]) ||
                  (fx && args[0]!="original" && args[0]!="motion" && args[0]!="ui" && args[0]!="both") ||
                  (!fx &&
                  (args[0]!="--check" && Array.IndexOf(actions,args[0])<0)))
                    throw new ArgumentException("ChroniconMods.exe --check|--restore|--motion|--ui|--both \"game directory\"\r\n--fx original|motion|ui|both PLAYER_PCT SUMMON_PCT [--ground-light] \"game directory\"\r\nEach percentage must be 10, 25, 50, 75 or 100.");
                int mode=Array.IndexOf(actions,args[0]);
                if(fx)mode=Mode.Make(Array.IndexOf(new[]{"original","motion","ui","both"},args[0]),Int32.Parse(args[2]),Int32.Parse(args[3]),ground);
                if(mode>=0)Patch.Apply(args[1],mode);
                int result=Patch.Check(args[1]);
                if(mode>=0&&mode!=result)throw new InvalidOperationException("Result verification failed.");
                Console.WriteLine("OK "+result+" "+Mode.Description(result));
                return 0;
            } catch(Exception e){
                Console.Error.WriteLine(e.Message);
                return 1;
            }
        }
    }
}
