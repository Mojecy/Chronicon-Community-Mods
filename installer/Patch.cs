using System;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
using System.Threading;
using System.Diagnostics;
using Microsoft.Win32;

namespace ChroniconCommunity
{
    internal static class Patch
    {
        internal const string Backup = "ChroniconModBackup-27687625";
        private static readonly string[] Files = { "Chronicon.exe", "data.win" };
        private static readonly string[] Pieces = { "", "motion.gz", "ui.gz", "both.gz" };
        // Previous public installer used this same verified backup format.
        // 5, 6 and 7 mean "previous version" plus the two component bits.
        private static readonly string[] Beta10 = { "ea6fb2ac7e4a4c89578ce6d960ee2785565e87ace2d8d84d146734e8d8ee55e6", "f692aab99af9415bfe9a3ae4fe16e24aa59998cd880867a4ebcfc5be709f03b4", "d8ef6194fe0de2520375bc651bf311335faf15be3039b71b9a689069d0ecf727" };
        private const string Foreign = "不匹配 Steam 版本 27687625，或游戏文件已被其他补丁修改。请先恢复原版。\r\nExpected unmodified Steam build 27687625 or this mod. Restore the original files first.";
        private const string Missing = "请选择包含 Chronicon.exe 和 data.win 的游戏目录。\r\nSelect the folder containing Chronicon.exe and data.win.";
        private const string Damaged = "原版备份异常。请用 Steam 验证游戏文件，再将旧的 "+Backup+" 文件夹改名保留，重新检查。\r\nBackup invalid. Verify game files in Steam, rename the old "+Backup+" folder to keep it, then recheck.";
        private const string Linked = "不支持链接文件或重定向的备份目录。请选择实际游戏目录。\r\nChoose the real game folder. Linked files and backup folders are unsupported.";
        private const string Busy = "请先退出游戏和其他安装器。\r\nClose the game and other installers first.";
        internal sealed class IncompleteInstallException : IOException
        {
            internal IncompleteInstallException() : base("检测到未完成的安装。请先恢复原版。\r\nIncomplete installation. Restore the original files first.") {}
        }
        private static bool HasPair(string path)
        {
            return !String.IsNullOrWhiteSpace(path) && File.Exists(Path.Combine(path,Files[0])) && File.Exists(Path.Combine(path,Files[1]));
        }
        internal static IEnumerable<string> Libraries(string root)
        {
            yield return root;
            string path=Path.Combine(root,"steamapps","libraryfolders.vdf");
            string content=null;
            try { if(File.Exists(path)&&new FileInfo(path).Length<4194304)content=File.ReadAllText(path); }
            catch(IOException){} catch(UnauthorizedAccessException){}
            if(content==null)yield break;
            foreach(Match m in Regex.Matches(content,@"(?im)^\s*""(?:path|\d+)""\s*""([^""\r\n]+)"""))
            {
                string dir=m.Groups[1].Value.Replace(@"\\",@"\");
                if(Regex.IsMatch(dir,@"^[a-zA-Z]:[\\/]") && dir.IndexOfAny(Path.GetInvalidPathChars())<0)yield return dir;
            }
        }
        public static string FindGame()
        {
            var candidates=new List<string>();
            string here=AppDomain.CurrentDomain.BaseDirectory;
            if(HasPair(here))return here;
            foreach(string key in new[]{@"HKEY_CURRENT_USER\Software\Valve\Steam",@"HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Valve\Steam",@"HKEY_LOCAL_MACHINE\SOFTWARE\Valve\Steam"})
            {
                try {
                    string dir=Registry.GetValue(key,key.Contains("CURRENT_USER")?"SteamPath":"InstallPath",null) as string;
                    if(!String.IsNullOrWhiteSpace(dir))candidates.Add(dir);
                } catch(System.Security.SecurityException){} catch(UnauthorizedAccessException){} catch(IOException){}
            }
            candidates.Add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),"Steam"));
            foreach(string steam in candidates)
            {
                try {
                    foreach(string lib in Libraries(steam))
                    {
                        var p=Path.Combine(lib,"steamapps","common","Chronicon");
                        if(HasPair(p))return Path.GetFullPath(p);
                    }
                } catch(ArgumentException){} catch(IOException){} catch(NotSupportedException){} catch(UnauthorizedAccessException){}
            }
            return "";
        }
        private static string Root(string path)
        {
            if(String.IsNullOrWhiteSpace(path))throw new IOException(Missing);
            string raw=path.Trim().Trim('"');
            if(!Regex.IsMatch(raw,@"^[a-zA-Z]:[\\/]") || raw.IndexOf(':',2)>=0)throw new IOException(Missing);
            string root=Path.GetFullPath(raw);
            if(!HasPair(root))throw new IOException(Missing);
            NoLink(root);
            foreach(string file in Files)NoLink(Path.Combine(root,file));
            string folder=Path.Combine(root,Backup);
            if(Directory.Exists(folder))NoLink(folder);
            if(File.Exists(folder))throw new IOException(Damaged);
            return root;
        }
        private static void NoLink(string f)
        {
            if((File.GetAttributes(f)&FileAttributes.ReparsePoint)!=0)throw new IOException(Linked);
        }
        internal static string Digest(string f)
        {
            NoLink(f);
            using(var reader=new FileStream(f,FileMode.Open,FileAccess.Read,FileShare.Read,131072,FileOptions.SequentialScan))
            using(var sha=new SHA256CryptoServiceProvider())return BitConverter.ToString(sha.ComputeHash(reader)).Replace("-","").ToLowerInvariant();
        }
        private static string Expected(int mode,int file)
        {
            return file==0?(mode<4?Catalog.Exe[mode]:FxCatalog.Exe[mode-12]):Catalog.Data[(mode&2)>>1];
        }
        private static void Stopped()
        {
            var list=Process.GetProcessesByName("Chronicon");
            foreach(Process p in list)p.Dispose();
            if(list.Length!=0)throw new IOException(Busy);
        }
        private static string Original(string root,int file)
        {
            return Path.Combine(root,Backup,Files[file]+".original");
        }
        internal static int ExecutableMode(string digest)
        {
            // Changes confined to UI builds can leave other variants identical.
            // Prefer the current release in that case to avoid repeated upgrades.
            int i=Array.IndexOf(Catalog.Exe,digest);
            if(i>=0)return i;
            i=Array.IndexOf(FxCatalog.Exe,digest);
            if(i>=0)return 12+i;
            // RC3 through RC5 use the same four non-FX binaries.
            i=Array.IndexOf(Rc123R5Catalog.Basic,digest);
            if(i>0)return Mode.Legacy+i;
            i=Array.IndexOf(Rc123R5Catalog.Fx,digest);
            if(i>=0)return Mode.Legacy+12+i;
            i=Array.IndexOf(Rc123R4Catalog.Exe,digest);
            if(i>=0)return Mode.Legacy+12+i;
            i=Array.IndexOf(Rc123R3Catalog.Exe,digest);
            if(i>=0)return Mode.Legacy+12+i;
            i=Array.IndexOf(Rc123R2Catalog.Basic,digest);
            if(i>0)return Mode.Legacy+i;
            i=Array.IndexOf(Rc123R2Catalog.Fx,digest);
            if(i>=0)return Mode.Legacy+12+i;
            i=Array.IndexOf(Rc123FxCatalog.Exe,digest);
            if(i>=0)return Mode.Legacy+12+i;
            i=Array.IndexOf(Rc122FxCatalog.Exe,digest);
            if(i>=0)return Mode.Legacy+12+i;
            i=Array.IndexOf(PrevCatalog.Exe,digest);
            if(i>0)return Mode.Legacy+i;
            i=Array.IndexOf(PrevFxCatalog.Exe,digest);
            if(i>=0)return Mode.Legacy+12+i;
            i=Array.IndexOf(LegacyCatalog.Basic,digest);
            if(i>=0)return Mode.Legacy+1+i;
            i=Array.IndexOf(LegacyCatalog.Fx,digest);
            if(i>=0)return Mode.Legacy+12+i;
            i=Array.IndexOf(Beta10,digest);
            return i>=0 ? 5+i : -1;
        }
        private static string[] Identify(string root,out int mode,bool repair)
        {
            string[] live={Digest(Path.Combine(root,Files[0])),Digest(Path.Combine(root,Files[1]))};
            mode=ExecutableMode(live[0]);
            int data=Array.IndexOf(Catalog.Data,live[1]);
            if(mode<0||data<0)throw new IOException(Foreign);
            for(int k=0;k<2;k++){
                string orig=Original(root,k);
                if(File.Exists(orig)){
                    if(Digest(orig)!=Expected(0,k))throw new IOException(Damaged);
                } else if(live[k]!=Expected(0,k)||Directory.Exists(orig))throw new IOException(Damaged);
            }
            if(!repair && ((mode&2)>>1)!=data)throw new IncompleteInstallException();
            return live;
        }
        public static int Check(string root)
        {
            int mode;Identify(Root(root),out mode,false);return mode;
        }
        private static string Unique(string dir)
        {
            return Path.Combine(dir,".chronicon-"+Guid.NewGuid().ToString("N")+".tmp");
        }
        private static void Clean(string f)
        {
            if(String.IsNullOrEmpty(f))return;
            try {File.Delete(f);} catch(IOException){} catch(UnauthorizedAccessException){}
        }
        private static void Verify(string file,string hash)
        {
            if(Digest(file)!=hash)throw new IOException("文件校验失败，请重试。\r\nFile verification failed. Please retry.");
        }
        private static void SaveOriginal(string root,int k)
        {
            string dest=Original(root,k);
            if(File.Exists(dest)){Verify(dest,Expected(0,k));return;}
            string stage=Unique(Path.GetDirectoryName(dest));
            try {
                File.Copy(Path.Combine(root,Files[k]),stage,false);
                Verify(stage,Expected(0,k));
                File.Move(stage,dest);
            } finally {Clean(stage);}
        }
        private static void ReadExact(Stream s,byte[] buf,int n)
        {
            int at=0;
            while(at<n){
                int r=s.Read(buf,at,n-at);
                if(r==0)throw new EndOfStreamException();
                at+=r;
            }
        }
        // Each command copies original bytes, applies a mod-256 delta,
        // or appends our new code/font records. The final hash is pinned.
        private static void Expand(string source,string output,string resource)
        {
            using(Stream packed=Assembly.GetExecutingAssembly().GetManifestResourceStream(resource))
            using(var stream=new GZipStream(packed,CompressionMode.Decompress))
            using(var patch=new BinaryReader(stream))
            using(var old=new FileStream(source,FileMode.Open,FileAccess.Read,FileShare.Read,131072,FileOptions.SequentialScan))
            using(var dest=new FileStream(output,FileMode.CreateNew,FileAccess.Write,FileShare.None,131072,FileOptions.SequentialScan)){
                if(patch.ReadInt32()!=0x314d4843||patch.ReadInt32()!=old.Length)throw new InvalidDataException();
                int total=patch.ReadInt32(),n=patch.ReadInt32();
                if(total<=0||total>256000000||n<=0||n>65536)throw new InvalidDataException();
                byte[] b=new byte[131072],add=new byte[131072];
                for(int j=0;j<n;j++){
                    int t=patch.ReadInt32(),off=patch.ReadInt32(),left=patch.ReadInt32();
                    if(t<0||t>2||off<0||left<1||left>total-dest.Position||(t!=2&&left>old.Length-off))throw new InvalidDataException();
                    if(t!=2&&old.Position!=off)old.Position=off;
                    while(left>0){
                        int block=Math.Min(left,b.Length);
                        ReadExact(t==2?(Stream)stream:old,b,block);
                        if(t==1){
                            ReadExact(stream,add,block);
                            for(int i=0;i<block;i++)b[i]=unchecked((byte)(b[i]+add[i]));
                        }
                        dest.Write(b,0,block);left-=block;
                    }
                }
                if(dest.Position!=total||stream.ReadByte()!=-1)throw new InvalidDataException();
                dest.Flush(true);
            }
        }
        public static void Apply(string path,int mode)
        {
            if(!Mode.Valid(mode))throw new ArgumentOutOfRangeException("mode");
            using(var gate=new Mutex(false,@"Local\Chronicon_UI4K_27687625")){
                bool acquired=false;
                try {
                    try {acquired=gate.WaitOne(0);}catch(AbandonedMutexException){acquired=true;}
                    if(!acquired)throw new IOException(Busy);
                    Stopped();
                    string root=Root(path);
                    int previous;
                    string[] before=Identify(root,out previous,mode==0);
                    if(before[0]==Expected(mode,0)&&before[1]==Expected(mode,1))return;
                    string folder=Path.Combine(root,Backup);
                    Directory.CreateDirectory(folder); NoLink(folder);
                    for(int i=0;i<2;i++)SaveOriginal(root,i);
                    Replace(root,mode,before);
                } finally {if(acquired)gate.ReleaseMutex();}
            }
        }
        private static void Replace(string root,int mode,string[] before)
        {
            string[] tmp=new string[2],prev=new string[2];
            bool[] replaced=new bool[2];
            bool keep=false;
            try {
                for(int i=0;i<2;i++){
                    if(before[i]==Expected(mode,i))continue;
                    tmp[i]=Unique(root);prev[i]=Unique(root);
                    if(Expected(mode,i)==Expected(0,i))File.Copy(Original(root,i),tmp[i],false);
                    else if(i==0 && mode>=12) {
                        Expand(Original(root,i),tmp[i],"fx"+(mode&3)+".gz");
                        // Only tune the local staging copy. Verify its complete hash before replacement.
                        using(var f=new FileStream(tmp[i],FileMode.Open,FileAccess.ReadWrite,FileShare.None)){
                            int pos=FxCatalog.Position[mode&3];
                            if(pos<=0 || pos+4>f.Length)throw new InvalidDataException();
                            f.Position=pos;
                            if(f.ReadByte()!=100 || f.ReadByte()!=100 || f.ReadByte()!=0xaa || f.ReadByte()!=0x55)throw new InvalidDataException();
                            f.Position=pos;
                            f.WriteByte((byte)Mode.Player(mode));
                            f.WriteByte((byte)Mode.Summon(mode));
                            f.WriteByte((byte)(Mode.Ground(mode)?0xab:0xaa));
                            f.Flush(true);
                        }
                    }
                    else Expand(Original(root,i),tmp[i],i==0?Pieces[mode]:"atlas.gz");
                    Verify(tmp[i],Expected(mode,i));
                }
                Stopped();
                for(int i=0;i<2;i++)Verify(Path.Combine(root,Files[i]),before[i]);
                // Install the data first, and replace the executable last.
                for(int i=1;i>=0;i--){
                    if(tmp[i]==null)continue;
                    Stopped();
                    File.Replace(tmp[i],Path.Combine(root,Files[i]),prev[i]);
                    replaced[i]=true;
                    Verify(prev[i],before[i]);
                }
                for(int i=0;i<2;i++)Verify(Path.Combine(root,Files[i]),Expected(mode,i));
            } catch(Exception error) {
                for(int i=0;i<2;i++){
                    string live=Path.Combine(root,Files[i]);
                    try {
                        if(!replaced[i]){
                            // ReplaceFile can fail after moving the old file.
                            if(prev[i]==null||!File.Exists(prev[i]))continue;
                            Verify(prev[i],before[i]);
                            if(!File.Exists(live)){
                                File.Move(prev[i],live);
                                Verify(live,before[i]);
                                continue;
                            }
                            if(Digest(live)==before[i])continue;
                        }
                        Verify(live,Expected(mode,i));
                        File.Replace(prev[i],live,null);
                        Verify(live,before[i]);
                    } catch {keep=true;}
                }
                if(keep)throw new IOException("无法完成回退。保留备份，请先恢复再启动游戏。\r\nRollback incomplete. Keep backups and restore before playing.",error);
                throw;
            } finally {
                foreach(var f in tmp)Clean(f);
                if(!keep)foreach(var f in prev)Clean(f);
            }
        }
    }
}
