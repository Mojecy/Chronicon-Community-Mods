// Compile only with installer/Window.cs and installer/Mode.cs. No game or settings I/O.
using System;
using System.IO;
using System.Drawing;
using System.Reflection;
using System.Windows.Forms;
using System.Globalization;
using System.Threading;
using System.Runtime.InteropServices;
using System.Collections.Concurrent;
namespace ChroniconCommunity {
internal static class MessageBox {
 public static DialogResult Show(params object[] x){return Check.Confirm(x);}
}
internal static class Comfort {
 public static bool on,invalid;
 public static bool Inspect(){if(invalid)throw new IOException("Bad settings backup");return on;}
 public static void Apply(){Patch.Guard();on=true;}
 public static void Restore(){Patch.Guard();on=false;}
}
internal class MockPump : SynchronizationContext {
 readonly ConcurrentQueue<Action> pending=new ConcurrentQueue<Action>();
 public override void Post(SendOrPostCallback cb, object arg){pending.Enqueue(delegate{cb(arg);});}
 public void Drain(){Action f;while(pending.TryDequeue(out f))f();}
}
internal static class Patch {
public static int main=0, state=0,reads=0,writes=0;
public static readonly string folder=@"C:\Games\SteamLibrary\steamapps\common\Chronicon";
public sealed class IncompleteInstallException: IOException {}
public static string FindGame(){ Guard();return folder; }
public static void Guard(){
 if(Thread.CurrentThread.ManagedThreadId==main)throw new Exception("Unexpected UI-thread call");
 Thread.Sleep(5);
}
public static int Check(string root){
 Guard();reads++;if(root!=folder)throw new Exception("Invalid path: "+root);
 if(state==555)throw new IncompleteInstallException();
 if(state==556)throw new IOException("原始备份缺失或校验失败，请用 Steam 验证游戏文件并保留旧备份。\r\nOriginal backup missing or damaged. Verify files in Steam and keep the old backup.");
 return state;
}
public static void Apply(string root,int mode){
 Guard(); if(root!=folder||!Mode.Valid(mode))throw new Exception("Invalid write");
 writes++;state=mode;
}
}
public class Check {
static MockPump pump=new MockPump();
static ModWindow w;
static object Get(string n){return typeof(ModWindow).GetField(n,BindingFlags.Instance|BindingFlags.NonPublic).GetValue(w);}
static void Set(string n,object v){typeof(ModWindow).GetField(n,BindingFlags.Instance|BindingFlags.NonPublic).SetValue(w,v);}
static object Call(string n,params object[] args){return typeof(ModWindow).GetMethod(n,BindingFlags.Instance|BindingFlags.NonPublic).Invoke(w,args);}
static bool Enabled(string n){return ((Control)Get(n)).Enabled;}
static void Click(Button level){
 typeof(Button).GetMethod("OnClick",BindingFlags.Instance|BindingFlags.NonPublic).Invoke(level,new object[]{EventArgs.Empty});
}
static void Assert(bool ok, string reason){if(!ok)throw new Exception(reason);}
static void Capture(string title){
 string dir=Path.GetDirectoryName(typeof(Check).Assembly.Location);
 using(Bitmap b=new Bitmap(w.Width,w.Height)){
  if(w.ClientSize.Width!=864)title+="-"+w.ClientSize.Width;
  w.DrawToBitmap(b,new Rectangle(0,0,w.Width,w.Height));b.Save(Path.Combine(dir,title+".png"));
 }
}
static void Run(int mode){
 if(mode==-99)Call("ComfortButton",null,EventArgs.Empty);
 else Call("Run",mode);
 if((bool)Get("busy")){
  Assert(!Enabled("restore")&&!Enabled("apply")&&!Enabled("browse")&&!Enabled("ground")&&((TextBox)Get("path")).ReadOnly,"Not disarmed during pending operation");
  Call("Run",1);
 }
 var timer=System.Diagnostics.Stopwatch.StartNew();
 while((bool)Get("busy")&&timer.ElapsedMilliseconds<2000){
  pump.Drain();Thread.Sleep(1);
 }
 Assert(!(bool)Get("busy"),"Timeout in Run");
}
public static bool permit=true;
public static int dialogs=0;
public static DialogResult Confirm(params object[] x){dialogs++;return permit?DialogResult.Yes:DialogResult.No;}
[DllImport("kernel32.dll")] static extern uint SetErrorMode(uint mode);
[STAThread] public static int Main(){
 try{
  SetErrorMode(0x8003);
  AppDomain.CurrentDomain.UnhandledException+=delegate{Environment.Exit(61);};
  Application.ThreadException+=delegate{Environment.Exit(62);};
  Application.SetUnhandledExceptionMode(UnhandledExceptionMode.CatchException);
  TestAll();return 0;
 } catch(Exception e){
  try{
    for(;e!=null;e=e.InnerException){
      Console.WriteLine(e.GetType().Name+" "+e.Message);
      var trace=new System.Diagnostics.StackTrace(e,true);
      for(int j=0;j<Math.Min(trace.FrameCount,16);j++){
       var f=trace.GetFrame(j);Console.WriteLine(f.GetMethod().Name+" line "+f.GetFileLineNumber());
      }
    }
  }catch{}
  return 1;
 }
}
public static void TestAll(){
Patch.main=Thread.CurrentThread.ManagedThreadId;
Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false);
WindowsFormsSynchronizationContext.AutoInstall=false;
SynchronizationContext.SetSynchronizationContext(pump);
foreach(bool zh in new bool[]{true,false}){
 Thread.CurrentThread.CurrentUICulture=CultureInfo.GetCultureInfo(zh?"zh-CN":"en-US");
 w=new ModWindow();{
  string tag=zh?"zh":"en";
#if CLIENT
  Size old=w.ClientSize;w.FormBorderStyle=FormBorderStyle.None;w.ClientSize=old;
#endif
   IntPtr h=w.Handle;
   foreach(Control q in w.Controls){IntPtr handle=q.Handle;}
  CheckBox motion=(CheckBox)Get("motion"),ui=(CheckBox)Get("ui");TextBox path=(TextBox)Get("path");
  var ground=(CheckBox)Get("ground");
  Assert((bool)Get("zh")==zh&&!Enabled("apply")&&!Enabled("restore")&&!ground.Enabled&&!ground.Checked,"Startup controls");
  Patch.state=Patch.writes=Patch.reads=0; Run(-1);
  Assert(path.Text==Patch.folder&&(int)Get("active")==0&&motion.Enabled&&ui.Enabled&&ground.Enabled&&!ground.Checked,"Auto-check");
  ground.Checked=true;
  Assert((int)Call("get_Choice")==204&&Enabled("apply"),"Ground-only");
  ground.Checked=false;
  motion.Checked=ui.Checked=true;
  Assert(Enabled("apply")&&!Enabled("restore"),"Both selected, original");
  Capture(tag); Console.WriteLine(w.Size);
  Run(3);
  Assert(Patch.state==3&&Patch.writes==1&&Patch.reads==3&&!Enabled("apply")&&Enabled("restore"),"Apply both");
  ui.Checked=false;Run(1);Assert(Patch.state==1&&Patch.writes==2&&!Enabled("apply")&&Enabled("restore"),"Apply motion");
  ui.Checked=true;motion.Checked=false;Run(2);Assert(Patch.state==2&&Patch.writes==3&&!Enabled("apply")&&Enabled("restore"),"Apply UI");
  path.Text="\""+Patch.folder+@"\Chronicon.exe"+"\"";
  Assert(!Enabled("restore")&&!Enabled("apply")&&!ui.Checked&&!motion.Checked,"Path changed");
  Run(-1);Assert(path.Text==Patch.folder&&ui.Checked&&!motion.Checked,"EXE path normalization");
  int reads=Patch.reads;
  foreach(string dubious in new[]{@"\\server\share",@"C:\file:prop",@"C:relative",@"..\folder"}){
   path.Text=dubious;Run(-1);
   Assert(!Enabled("restore")&&!Enabled("apply")&&!ui.Enabled&&!motion.Enabled&&Patch.reads==reads,"Unsafe path accepted");
  }
  path.Text=Patch.folder;
  foreach(int m in new[]{-1,-2,4,8,11,208,256,260,264,267,464,556}){
   Patch.state=m;Run(-1);
   Assert(!Enabled("restore")&&!Enabled("apply")&&!ui.Enabled&&!motion.Enabled,"Unsafe mode allowed");
  }
  Capture(tag+"-error");Patch.state=555; Run(-1);
  Assert(Enabled("restore")&&!Enabled("apply")&&!ui.Enabled&&!motion.Enabled,"Recovery not armed");
  Run(3);Assert(Patch.writes==3&&Patch.state==555,"Recovery must be restore-only");
  Capture(tag+"-restore");
#if TEST
  permit=false;Run(0);Assert(Patch.writes==3&&Patch.state==555,"Clicked no, game modified");
  permit=true;Run(0);Assert(Patch.writes==4&&Patch.state==0,"Recovery failed");
  Patch.state=3; Run(-1); Run(0);Assert(Patch.writes==5&&Patch.state==0,"Ordinary restore failed");
  Patch.state=2;Run(-1);Patch.state=1;Run(0);Assert(Patch.writes==5&&Patch.state==1,"Stale verification");
#endif
  for(int i=5;i<=7;i++){
     Patch.state=i;Run(-1);
     Assert(Enabled("apply")&&Enabled("restore")&&(int)Call("get_Choice")==i-4&&!ground.Checked,"1.0 upgrade "+i);
  }
  var effects=(CheckBox)Get("effects");var levels=(Button[])Get("levels");
  effects.Checked=true;Capture(tag+"-fx");
  Assert(levels.Length==10&&levels[1].Enabled&&(int)Call("get_Choice")==51,"50/50 default");
  for(int i=0;i<10;i++)Assert(levels[i].Text==new[]{"10%","25%","50%","75%","100%"}[i%5],"label "+i);
  Click(levels[4]);
  Assert((int)Call("get_Choice")==43,"100/50");
  Click(levels[9]);
  Assert((int)Call("get_Choice")==3&&!effects.Checked&&!levels[1].Enabled,"100/100 off");
  effects.Checked=true;
  Assert((int)Call("get_Choice")==51,"reactivate");
  Patch.state=3; Run(-1); effects.Checked=true;
  Click(levels[6]);
  Assert((int)Call("get_Choice")==67 && Enabled("apply"),"mechanist 50/25");
  Capture(tag+"-mechanist");
  Click(levels[0]);Assert((int)Call("get_Choice")==87,"10/25");
  Click(levels[5]);Assert((int)Call("get_Choice")==91,"10/10");
  Click(levels[4]);Assert((int)Call("get_Choice")==95,"100/10");
  Click(levels[0]);Click(levels[9]);Assert((int)Call("get_Choice")==75,"10/100");
  Run(75);Assert(Patch.state==75&&!Enabled("apply")&&Enabled("restore"),"10/100 install");
  Capture(tag+"-templar");
  for(int i=1;i<=207;i++)if(Mode.Valid(i)){
     Patch.state=Mode.Legacy+i;Run(-1);
     Assert((int)Call("get_Choice")==i&&Enabled("apply")&&Enabled("restore")&&effects.Checked==Mode.Friendly(i),"previous selections "+i);
     Assert(((string)Call("StateText")).Contains("1.2.3 RC6")&&ground.Checked==Mode.Ground(i),"upgrade hint and ground setting "+i);
     if(i==2||i==3||i==67||i==75||i==87||i==95||i==183||i==207){
        Capture(tag+"-upgrade-"+i);
        int writes=Patch.writes;Run(i);
        Assert(Patch.state==i&&Patch.writes==writes+1&&!Enabled("apply"),"upgrade in place "+i);
     }
  }
#if TEST
  Patch.state=Mode.Legacy+3;Run(-1);Patch.state=3;int beforeUpgrade=Patch.writes;Run(3);
  Assert(Patch.writes==beforeUpgrade&&!Enabled("apply")&&!Enabled("restore"),"stale upgrade");
#endif
  for(int i=0;i<=207;i++)if(Mode.Valid(i)){
     Patch.state=i;Run(-1);
     Assert((int)Call("get_Choice")==i&&!Enabled("apply")&&effects.Checked==Mode.Friendly(i)&&ground.Checked==(i>=108),"roundtrip "+i);
  }
  Assert(ground.Checked&&!effects.Checked,"Ground-only restored");
  effects.Checked=true;Click(levels[0]);Click(levels[6]);Run(183);
  Assert(ground.Checked&&effects.Checked&&(int)Call("get_Choice")==183&&!Enabled("apply"),"Ground plus 10/25");
  Capture(tag+"-ground");
  ground.Checked=false;Assert((int)Call("get_Choice")==87,"Disable ground only");
  Run(87);Run(-1);Assert(!ground.Checked&&effects.Checked&&!Enabled("apply"),"Ground default restored");
  ground.Checked=true;effects.Checked=false;Run(207);Run(-1);
  Assert(ground.Checked&&!effects.Checked&&(int)Call("get_Choice")==207&&!Enabled("apply"),"Disable effects only");
  Patch.state=91;Run(-1);
  Capture(tag+"-all");Run(12);
  Assert(Patch.state==12&&effects.Checked&&!ui.Checked&&!motion.Checked,"FX-only");
  permit=false;Run(-99);Assert(!Comfort.on,"preset no");
  permit=true;Run(-99);Assert(Comfort.on&&Patch.state==12,"preset yes");
  Capture(tag+"-preset");Run(-99);
  Assert(!Comfort.on&&Patch.state==12,"preset restore");
  Comfort.invalid=true;Run(-1);Run(-99);
  Assert((string)Get("presetWarning")=="Bad settings backup"&&!Comfort.on,"bad backup");
  Comfort.invalid=false;
  Console.WriteLine("PASS "+tag+" reads="+Patch.reads+" writes="+Patch.writes+" fake prompts="+dialogs);
  w.Dispose();
 }
}
}}}
