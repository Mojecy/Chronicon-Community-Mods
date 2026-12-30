param([Parameter(Mandatory=$true)][string]$OriginalExe,[Parameter(Mandatory=$true)][string]$OriginalData)
# Only check temporary copies. No calls to Show, Application.Run, DoEvents, or Apply.
$ErrorActionPreference='Stop'
Add-Type -ReferencedAssemblies System.Windows.Forms,System.Drawing -TypeDefinition @'
using System;
using System.Collections.Concurrent;
using System.Globalization;
using System.Drawing;
using System.Reflection;
using System.Threading;
using System.IO;
using System.Windows.Forms;
using System.Runtime.InteropServices;
using System.Collections.Generic;

public static class ReadOnlyProbe {
    [DllImport("kernel32.dll")]static extern uint SetErrorMode(uint mask);
    class QueueContext:SynchronizationContext {
        readonly ConcurrentQueue<Action> pending=new ConcurrentQueue<Action>();
        public override void Post(SendOrPostCallback cb,object arg){pending.Enqueue(delegate{cb(arg);});}
        public void Drain(){Action f;while(pending.TryDequeue(out f))f();}
    }
    static readonly BindingFlags flags=BindingFlags.Instance|BindingFlags.NonPublic;
    static object Member(Form w,string name){return w.GetType().GetField(name,flags).GetValue(w);}
    static void Expect(bool b,string what){if(!b)throw new Exception(what);}
    public static int Test(string exe,string fake) {
        SetErrorMode(0x8003);
        try{
            Application.SetUnhandledExceptionMode(UnhandledExceptionMode.ThrowException);
            Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
            WindowsFormsSynchronizationContext.AutoInstall=false;
            var pump=new QueueContext();SynchronizationContext.SetSynchronizationContext(pump);
            var app=Assembly.LoadFrom(exe);
            var backend=app.GetType("ChroniconCommunity.Patch",true);
            var scan=backend.GetMethod("Libraries",BindingFlags.Static|BindingFlags.NonPublic);
            var folders=new List<string>((IEnumerable<string>)scan.Invoke(null,new object[]{fake}));
            Expect(folders.Count==3 && folders[1]==@"F:\Library with space" && folders[2]==@"E:\Games","Steam libraries");
            Console.WriteLine("PASS modern and legacy library paths");
            var window=app.GetType("ChroniconCommunity.ModWindow",true);
            foreach(string lang in new[]{"zh-CN","en-US"}){
                Thread.CurrentThread.CurrentUICulture=CultureInfo.GetCultureInfo(lang);
                var w=(Form)Activator.CreateInstance(window);
                var instance=w.Handle;
                foreach(Control c in w.Controls){var h=c.Handle;}
                foreach(string folder in new[]{fake,Path.Combine(fake,"missing"),fake}){
                    ((TextBox)Member(w,"path")).Text=folder;
                    window.GetMethod("Run",flags).Invoke(w,new object[]{-1});
                    var sw=System.Diagnostics.Stopwatch.StartNew();
                    while((bool)Member(w,"busy")&&sw.ElapsedMilliseconds<30000){pump.Drain();Thread.Sleep(2);}
                    Expect(!(bool)Member(w,"busy")&&!w.Visible,"state");
                    Expect((int)Member(w,"active")==((folder==fake)?0:-1),"check");
                    Expect(!((Control)Member(w,"restore")).Enabled,"restore");
                    using(var bmp=new Bitmap(w.Width,w.Height))w.DrawToBitmap(bmp,new Rectangle(0,0,w.Width,w.Height));
                }
                w.Dispose();w.Dispose();pump.Drain();
                Console.WriteLine("PASS "+lang+" read-only verification, invalid path rejection, recheck, draw and disposal");
            }
            return 0;
        }catch(Exception e){Console.Error.WriteLine(e.ToString());return 1;}
    }
}
'@
$folder=Join-Path $PSScriptRoot ('readonly-'+[guid]::NewGuid().ToString('N'))
$steam=Join-Path $folder 'steamapps'
$gameExe=Join-Path $folder 'Chronicon.exe'
$gameData=Join-Path $folder 'data.win'
$vdf=Join-Path $steam 'libraryfolders.vdf'
$app=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\stage\ChroniconMods.exe')).Path
[void](New-Item -Path $steam -ItemType Directory)
try{
    [IO.File]::WriteAllLines($vdf,@('"path" "F:\\Library with space"','"1" "E:\\Games"','"375480" "100"'))
    Copy-Item -LiteralPath $OriginalExe -Destination $gameExe
    Copy-Item -LiteralPath $OriginalData -Destination $gameData
    if([ReadOnlyProbe]::Test($app,$folder) -ne 0){throw 'Read-only UI test failed'}
    if(Test-Path -LiteralPath (Join-Path $folder 'ChroniconModBackup-27687625')){throw 'Unexpected writes'}
}finally{
    foreach($testFile in @($gameExe,$gameData,$vdf)){[IO.File]::Delete($testFile)}
    [IO.Directory]::Delete($steam)
    [IO.Directory]::Delete($folder)
}
