// Chronicon Community Mods. No direct game I/O here; the backend owns all validation.
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Globalization;
using System.IO;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace ChroniconCommunity
{
    public sealed class ModWindow : Form
    {
        private const int W = 776, H = 622;
        private static readonly Color Ink = Hex(0x101521), Paper = Hex(0xf7f5ef), Dim = Hex(0xb0bed2),
            Gold = Hex(0xf4d698), Rule = Hex(0x334159), Surface = Hex(0x1b2436), Field = Hex(0x0b101c),
            Mint = Hex(0x82d9bc), Amber = Hex(0xf4bf84), Disabled = Hex(0x8390a7);
        private static Color Hex(int rgb) { return Color.FromArgb(255, Color.FromArgb(rgb)); }
        private bool zh = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "zh";
        private string T(string cn, string en) { return zh ? cn : en; }
        private readonly float z;
        private readonly TextBox path;
        private readonly ActionButton language, browse, check, details, restore, apply;
        private readonly Module motion, ui;
        private readonly ToolTip tip = new ToolTip();
        private string verified = "", error = "";
        private const int RestoreOnly = -2;
        private int active = -1;
        private bool busy, writing, complete;
        private const int Segoe = 0, Strong = 1, Brand = 2;
        private int P(int value) { return (int)Math.Round(value * z); }
        private Rectangle R(int x, int y, int w, int h)
        { return Rectangle.FromLTRB(P(x), P(y), P(x+w), P(y+h)); }
        private Font F(float size, int kind)
        {
            string name = kind == Brand ? "Georgia" : zh ? "Microsoft YaHei UI" : "Segoe UI";
            return new Font(name, size*z, kind == Segoe ? FontStyle.Regular : FontStyle.Bold, GraphicsUnit.Pixel);
        }
        private static readonly TextFormatFlags Format = TextFormatFlags.SingleLine | TextFormatFlags.NoPrefix |
            TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.EndEllipsis;
        private void TextAt(Graphics g, string text, Color c, float size, Rectangle rect, int kind = Segoe,
                            TextFormatFlags align = TextFormatFlags.Left)
        {
            using (Font f = F(size, kind)) TextRenderer.DrawText(g, text, f, rect, c, Format | align);
        }
        private int Measure(Graphics g, string s, float size, int kind)
        {
            using (Font f = F(size, kind))
                return (int)Math.Ceiling(TextRenderer.MeasureText(g, s, f, new Size(10000, 10000), Format).Width / z);
        }
        private static GraphicsPath Round(RectangleF box, float radius)
        {
            GraphicsPath p = new GraphicsPath();
            float d = Math.Min(Math.Min(box.Width, box.Height), 2*radius);
            p.AddArc(box.X, box.Y, d, d, 180, 90);
            p.AddArc(box.Right-d, box.Y, d, d, 270, 90);
            p.AddArc(box.Right-d, box.Bottom-d, d, d, 0, 90);
            p.AddArc(box.X, box.Bottom-d, d, d, 90, 90);
            p.CloseFigure();
            return p;
        }
        private void Box(Graphics g, Rectangle r, int radius, Color fill, Color border)
        {
            RectangleF rf = new RectangleF(r.X+.5f, r.Y+.5f, r.Width-1, r.Height-1);
            using (GraphicsPath gp = Round(rf, radius*z))
            using (SolidBrush b = new SolidBrush(fill))
            using (Pen pen = new Pen(border, Math.Max(1, z))) {
                g.FillPath(b, gp);
                if (border.A != 0) g.DrawPath(pen, gp);
            }
        }
        private void Chip(Graphics g, string label, Color accent, int x, int y)
        {
            int w = Measure(g, label, 12, Strong)+18;
            Box(g, R(x,y,w,22), 5, Color.FromArgb(24,accent), Color.FromArgb(54,accent));
            TextAt(g,label,accent,12,R(x,y,w,22),Strong,TextFormatFlags.HorizontalCenter);
        }
        private enum Art { Globe, Folder, Refresh, Undo, Apply, Speed, Book, Safe, Checked, Alert, Dot, More }
        // Original stroked icons. All measurements in a local 24-unit square.
        private void IconAt(Graphics g, Art art, int x, int y, int size, Color c)
        {
            GraphicsState state = g.Save();
            g.TranslateTransform(P(x), P(y)); g.ScaleTransform(size*z/24f, size*z/24f);
            using (Pen p = new Pen(c, size > 25 ? 1.5f : 1.85f))
            using (Brush b = new SolidBrush(c)) {
                p.LineJoin = LineJoin.Round; p.StartCap = p.EndCap = LineCap.Round;
                switch (art) {
                case Art.Globe:
                    g.DrawEllipse(p,2,2,20,20); g.DrawEllipse(p,8,2,8,20); g.DrawLine(p,2,12,22,12); break;
                case Art.Folder:
                    g.DrawLines(p, new Point[]{new Point(2,17),new Point(2,5),new Point(9,5),new Point(12,8),new Point(20,8),new Point(20,10)});
                    g.DrawPolygon(p, new Point[]{new Point(2,19),new Point(5,10),new Point(22,10),new Point(19,19)}); break;
                case Art.Refresh:
                    g.DrawArc(p,3,3,18,18,-42,290);
                    g.DrawLines(p,new Point[]{new Point(14,7),new Point(20,7),new Point(20,1)}); break;
                case Art.Undo:
                    g.DrawArc(p,4,4,17,17,-148,285); g.DrawLine(p,4,8,4,2); g.DrawLine(p,4,8,10,8); break;
                case Art.Apply:
                case Art.Checked:
                    if (art == Art.Checked) g.DrawEllipse(p,2,2,20,20);
                    g.DrawLines(p,new Point[]{new Point(6,12),new Point(10,16),new Point(18,8)}); break;
                case Art.Speed:
                    g.DrawArc(p,2,3,20,20,150,240);
                    g.DrawLine(p,12,14,18,7); g.FillEllipse(b,10,12,4,4);
                    g.DrawLine(p,6,8,7,9); g.DrawLine(p,12,6,12,7); g.DrawLine(p,4,19,20,19); break;
                case Art.Book:
                    g.DrawBezier(p,2,5,5,4,9,4,12,7); g.DrawBezier(p,12,7,15,4,19,4,22,5);
                    g.DrawBezier(p,2,18,5,17,9,17,12,20); g.DrawBezier(p,12,20,15,17,19,17,22,18);
                    g.DrawLine(p,2,5,2,18); g.DrawLine(p,12,7,12,20); g.DrawLine(p,22,5,22,18);
                    g.DrawLine(p,5,9,9,10); g.DrawLine(p,5,12,9,13); g.DrawLine(p,15,10,19,9); g.DrawLine(p,15,13,19,12); break;
                case Art.Safe:
                    g.DrawPolygon(p,new Point[]{new Point(12,2),new Point(21,6),new Point(20,15),new Point(12,22),new Point(4,15),new Point(3,6)});
                    g.DrawLine(p,8,11,11,14); g.DrawLine(p,11,14,16,9); break;
                case Art.Alert:
                    g.DrawEllipse(p,2,2,20,20); g.DrawLine(p,12,7,12,13); g.FillEllipse(b,11,16,2,2); break;
                case Art.Dot:
                    g.DrawEllipse(p,3,3,18,18); g.DrawLine(p,12,6,12,12); g.DrawLine(p,12,12,16,14); break;
                case Art.More:
                    for(int i=4;i<=20;i+=8)g.FillEllipse(b,i-2,10,4,4); break;
                }
            }
            g.Restore(state);
        }

        private enum ActionKind { Language, Browse, Check, Details, Restore, Apply }
        private sealed class ActionButton : Button
        {
            private readonly ModWindow owner;
            private readonly ActionKind kind;
            private bool over, down;
            internal ActionButton(ModWindow window, ActionKind action)
            {
                owner=window; kind=action; Cursor=Cursors.Hand;
                FlatStyle=FlatStyle.Flat; FlatAppearance.BorderSize=0;
                SetStyle(ControlStyles.UserPaint|ControlStyles.OptimizedDoubleBuffer|ControlStyles.ResizeRedraw,true);
            }
            protected override void OnMouseEnter(EventArgs e){base.OnMouseEnter(e);over=true;Invalidate();}
            protected override void OnMouseLeave(EventArgs e){base.OnMouseLeave(e);over=down=false;Invalidate();}
            protected override void OnMouseDown(MouseEventArgs e){base.OnMouseDown(e);down=e.Button==MouseButtons.Left;Invalidate();}
            protected override void OnMouseUp(MouseEventArgs e){base.OnMouseUp(e);down=false;Invalidate();}
            protected override void OnPaint(PaintEventArgs e)
            {
                Graphics g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
                g.Clear(kind==ActionKind.Language?Hex(0x141d2f):Ink);
                bool primary=kind==ActionKind.Apply, small=kind==ActionKind.Details;
                Color fill=primary?(Enabled?(down?Hex(0xd8ae69):over?Hex(0xffe4aa):Gold):Hex(0x333844)):
                    down?Hex(0x233045):over&&Enabled?Hex(0x2e3d56):Surface;
                Color color=Enabled?(primary?Hex(0x242134):small?Amber:Paper):Disabled;
                Color line=primary?fill:Enabled&&over?Gold:Rule;
                if(!small||over)owner.Box(g,ClientRectangle,7,fill,line);
                float fontSize=kind==ActionKind.Language||small?13:15;
                int x=(int)Math.Round(Width/(owner.z*2))-(owner.Measure(g,Text,fontSize,Strong)+25)/2;
                int mid=(int)Math.Round(Height/(owner.z*2));
                Art icon=primary?Art.Apply:kind==ActionKind.Browse?Art.Folder:kind==ActionKind.Check?Art.Refresh:
                    kind==ActionKind.Restore?Art.Undo:kind==ActionKind.Language?Art.Globe:Art.More;
                owner.IconAt(g,icon,x,mid-9,18,color);
                owner.TextAt(g,Text,color,fontSize,new Rectangle(owner.P(x+25),0,Width-owner.P(x+28),Height),Strong);
                if(Focused&&ShowFocusCues)ControlPaint.DrawFocusRectangle(g,Rectangle.Inflate(ClientRectangle,-4,-4),color,fill);
            }
        }
        private sealed class Module : CheckBox
        {
            private readonly ModWindow owner;
            private readonly bool isMotion;
            private bool over;
            public Module(ModWindow window,bool highRefresh)
            {
                owner=window;isMotion=highRefresh;Cursor=Cursors.Hand;
                SetStyle(ControlStyles.UserPaint|ControlStyles.OptimizedDoubleBuffer|ControlStyles.ResizeRedraw,true);
                FlatStyle=FlatStyle.Flat;AutoSize=false;
            }
            protected override void OnMouseEnter(EventArgs e){base.OnMouseEnter(e);over=true;Invalidate();}
            protected override void OnMouseLeave(EventArgs e){base.OnMouseLeave(e);over=false;Invalidate();}
            protected override void OnPaint(PaintEventArgs e)
            {
                Graphics g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;g.Clear(Ink);
                Color accent=isMotion?Hex(0xc3abff):Hex(0x83d9d4);
                if(!Enabled)accent=Disabled;
                Color line=Enabled&&Checked?Color.FromArgb(180,accent):over&&Enabled?Hex(0x677897):Rule;
                Color fill=over&&Enabled?Hex(0x242f45):Checked?(isMotion?Hex(0x242439):Hex(0x192f37)):Surface;
                owner.Box(g,ClientRectangle,11,fill,line);
                owner.Box(g,owner.R(18,23,48,48),12,Color.FromArgb(24,accent),Color.FromArgb(53,accent));
                owner.IconAt(g,isMotion?Art.Speed:Art.Book,28,33,28,accent);
                int x=84;
                owner.TextAt(g,Text,Paper,18,owner.R(x,10,370,27),Strong);
                owner.Chip(g,isMotion?"120–240 Hz":"1080p / 1440p / 4K",accent,x+owner.Measure(g,Text,18,Strong)+13,13);
                string desc=isMotion?owner.T("平滑镜头和角色移动，游戏逻辑保持每秒 60 次更新。","Smooth camera and character motion. Game logic stays at 60 Hz."):
                    owner.T("HUD、物品栏和杂项文本尺寸选 4 倍，正文适配为 18、24 或 36 px。","Set HUD, Inventory and Misc. Text to 4× for 18, 24 or 36 px text.");
                string note=isMotion?owner.T("需要开启垂直同步，仅支持单视角。","Requires VSync and a single viewport."):
                    owner.T("使用无边框全屏，防止切换中文输入法时游戏变成小窗口。","Borderless fullscreen keeps the game full screen when switching IMEs.");
                owner.TextAt(g,desc,Dim,14,owner.R(x,39,534,21));
                owner.TextAt(g,note,Dim,14,owner.R(x,61,534,21));
                int sx=640;Color track=Checked?accent:Hex(0x435068);
                owner.Box(g,owner.R(sx,34,50,26),13,track,Color.Transparent);
                using(Brush knob=new SolidBrush(Checked?Ink:Paper))g.FillEllipse(knob,owner.R(sx+(Checked?27:3),37,20,20));
                if(Focused&&ShowFocusCues)ControlPaint.DrawFocusRectangle(g,Rectangle.Inflate(ClientRectangle,-5,-5),accent,fill);
            }
        }

        private ActionButton Make(ActionKind action,int tab,int x,int y,int w,int h,EventHandler click)
        {
            ActionButton b=new ActionButton(this,action){Bounds=R(x,y,w,h),TabIndex=tab};
            b.Click+=click;Controls.Add(b);return b;
        }

        public ModWindow()
        {
            SuspendLayout();
            SetStyle(ControlStyles.OptimizedDoubleBuffer|ControlStyles.UserPaint|ControlStyles.AllPaintingInWmPaint,true);
            AutoScaleMode=AutoScaleMode.None;
            StartPosition=FormStartPosition.CenterScreen; FormBorderStyle=FormBorderStyle.FixedSingle;
            MaximizeBox=false;ShowIcon=false;BackColor=Ink;ForeColor=Paper;
            Rectangle area=Screen.FromPoint(Cursor.Position).WorkingArea;
            float dpi;
            using(Graphics screen=Graphics.FromHwnd(IntPtr.Zero))dpi=screen.DpiX/96f;
            z=Math.Max(.75f,Math.Min(dpi,Math.Min((area.Width-32*dpi)/W,(area.Height-58*dpi)/H)));
            ClientSize=new Size(P(W),P(H));
            language=Make(ActionKind.Language,0,656,33,88,36,delegate{zh=!zh;Localise();});
            path=new TextBox {AutoSize=false, BorderStyle=BorderStyle.None, BackColor=Field, ForeColor=Paper,
                Bounds=R(46,167,414,24),Font=new Font("Segoe UI",14*z,FontStyle.Regular,GraphicsUnit.Pixel),
                TabIndex=1,MaxLength=2048,AllowDrop=false};
            Controls.Add(path);
            path.TextChanged+=delegate {
                active=-1;verified="";complete=false;error="";
                if(!busy)motion.Checked=ui.Checked=false;
                tip.SetToolTip(path,path.Text);RefreshState();
            };
            path.GotFocus+=delegate{Invalidate();};path.LostFocus+=delegate{Invalidate();};
            path.KeyDown+=delegate(object s,KeyEventArgs e){
                if(e.KeyCode==Keys.Enter){e.SuppressKeyPress=true;Run(-1);}
            };
            browse=Make(ActionKind.Browse,2,485,155,121,44,Browse);
            check=Make(ActionKind.Check,3,617,155,127,44,delegate{Run(-1);});
            details=Make(ActionKind.Details,4,643,203,101,30,delegate{
                MessageBox.Show(this,error,T("检查详情","Details"),MessageBoxButtons.OK);
            });
            motion=new Module(this,true){Bounds=R(32,284,712,94),TabIndex=5};
            ui=new Module(this,false){Bounds=R(32,390,712,94),TabIndex=6};
            Controls.Add(motion);Controls.Add(ui);
            restore=Make(ActionKind.Restore,7,32,549,199,46,delegate{Run(0);});
            apply=Make(ActionKind.Apply,8,523,549,221,46,delegate{Run(Choice);});
            motion.CheckedChanged+=SelectionChanged;ui.CheckedChanged+=SelectionChanged;
            tip.InitialDelay=300;tip.AutoPopDelay=15000;
            Localise();
            Shown+=delegate { Run(-1); };
            FormClosing+=delegate(object s,FormClosingEventArgs e){
                if(writing&&e.CloseReason==CloseReason.UserClosing)e.Cancel=true;
            };
            ResumeLayout(false);
        }
        private int Choice { get { return (motion.Checked?1:0)|(ui.Checked?2:0); } }
        private void SelectionChanged(object sender, EventArgs e)
        {
            if(!busy){complete=false;RefreshState();}
        }
        private string ModeName(int m)
        {
            if(m==1)return T("高刷新率","High refresh rate");
            if(m==2)return T("中文界面美化","Simplified Chinese UI");
            if(m==3)return T("高刷新率和中文界面美化","High refresh rate + Simplified Chinese UI");
            return T("原版游戏","Original game");
        }
        private void Localise()
        {
            string name=T("社区模组","Community Mods");
            Text="Chronicon  ·  "+name;
            language.Text=zh?"EN":"中文";
            path.AccessibleName=T("游戏目录","Game folder");
            browse.Text=T("浏览","Browse");
            check.Text=T("重新检查","Recheck");
            details.Text=T("详情","Details");
            motion.Text=motion.AccessibleName=ModeName(1);
            ui.Text=ui.AccessibleName=ModeName(2);
            motion.AccessibleDescription=T("120 至 240 Hz，需开启垂直同步，仅支持单视角。","120 to 180 Hz, VSync and single viewport required.");
            ui.AccessibleDescription=T("HUD、物品栏和杂项文本尺寸选 4 倍，正文随分辨率自动适配。修复输入法退出全屏问题。","Set HUD, Inventory and Misc. Text to 4× for adaptive scaling. Borderless IME fix.");
            restore.Text=T("恢复原版","Restore original");
            apply.Text=T("应用更改","Apply changes");
            RefreshState();
        }
        private void RefreshState()
        {
            bool ready=!busy&&active>=0;
            path.ReadOnly=busy;path.TabStop=!busy;
            language.Enabled=browse.Enabled=check.Enabled=!busy;
            details.Visible=!busy&&error.Length!=0;
            motion.Enabled=ui.Enabled=ready;
            restore.Enabled=!busy&&(active>0||active==RestoreOnly);
            apply.Enabled=ready&&active!=Choice;
            UseWaitCursor=busy;
            AccessibleDescription=StateText();
            Invalidate(true);
        }
        private string StateText()
        {
            if(busy)return writing?T("正在更新并校验游戏文件，请勿启动游戏…","Updating and verifying files. Keep the game closed…"):
                T("正在检查游戏文件…","Checking game files…");
            if(error.Length!=0){
                string[] lines=error.Split(new char[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries);
                if(lines.Length!=0)return lines[zh?0:lines.Length-1];
                return T("操作未完成。请查看详情并重新检查。","Could not finish. See details, then recheck.");
            }
            if(active>=5)return T("已检测到 1.0 版，点击“应用更改”升级。","Version 1.0 detected. Select Apply changes to upgrade.");
            if(active==RestoreOnly)return T("安装中断，已验证原版备份。请先恢复原版。","Installation interrupted. Backup verified. Restore the original game first.");
            if(active<0)return String.IsNullOrWhiteSpace(path.Text)?
                T("未找到游戏。请选择包含 Chronicon.exe 的目录。","Choose the game folder containing Chronicon.exe."):
                T("目录已更改，请重新检查。","Folder changed. Select Recheck to verify it.");
            return (complete?T("已应用 · ","Applied  ·  "):T("已验证 · ","Verified  ·  "))+ModeName(active);
        }
        private void Browse(object s,EventArgs e)
        {
            if(busy)return;
            using(FolderBrowserDialog picker=new FolderBrowserDialog()){
                picker.Description=T("请选择包含 Chronicon.exe 和 data.win 的游戏目录。","Select the folder containing Chronicon.exe and data.win.");
                picker.ShowNewFolderButton=false;
                if(verified.Length!=0)picker.SelectedPath=verified;
                if(picker.ShowDialog(this)==DialogResult.OK){
                    path.Text=picker.SelectedPath;Run(-1);
                }
            }
        }
        private string Resolve(string text)
        {
            string raw=text.Trim();
            if(raw.Length>1&&raw.StartsWith("\"")&&raw.EndsWith("\""))raw=raw.Substring(1,raw.Length-2);
            if(raw.Length<3||!Char.IsLetter(raw[0])||raw[1]!=':'||(raw[2]!='\\'&&raw[2]!='/')||
               raw.IndexOfAny(Path.GetInvalidPathChars())>=0||raw.IndexOf(':',2)>=0)
                throw new ArgumentException(T("请选择本地磁盘上的完整游戏目录。","Select a full game path on a local drive."));
            string root=Path.GetFullPath(raw);
            if(String.Equals(Path.GetFileName(root),"Chronicon.exe",StringComparison.OrdinalIgnoreCase))
                root=Path.GetDirectoryName(root);
            return root;
        }
        // Only the backend can classify an interrupted install as recoverable.
        private int Inspect(string folder)
        {
            try{
                int result=Patch.Check(folder);
                if(result<0||result==4||result>7)throw new InvalidOperationException(T("未知的游戏版本。","Unknown game build."));
                return result;
            }
            catch(Patch.IncompleteInstallException){return RestoreOnly;}
        }
        // A single immutable folder and installation state are used throughout
        // each write. A verification failure always disarms both write actions.
        private async void Run(int requested)
        {
            if(busy)return;
            bool write=requested>=0;
            int previous=active;
            if(write){
                if(previous<0&&(previous!=RestoreOnly||requested!=0))return;
                if(requested>3||requested==previous||path.Text!=verified)return;
                if(requested==0&&MessageBox.Show(this,
                    (previous==RestoreOnly?
                     T("上次安装中断。使用已验证的备份恢复原版游戏文件？","Installation was interrupted. Restore original files from the verified backup?"):
                     T("恢复原版游戏文件并停用两个模组？","Restore the original game files and disable both mods?"))+
                    "\r\n\r\n"+verified,restore.Text,MessageBoxButtons.YesNo,MessageBoxIcon.None,
                    MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
            }
            string input=path.Text;
            error="";complete=false;writing=write;busy=true;RefreshState();
            try{
                if(!write&&String.IsNullOrWhiteSpace(input))input=await Task.Run(()=>Patch.FindGame());
                if(IsDisposed||Disposing)return;
                if(String.IsNullOrWhiteSpace(input)){
                    path.Text="";verified="";active=-1;return;
                }
                string folder=Resolve(input);
                if(!write)path.Text=folder;
                int installed=await Task.Run(delegate{
                    int found=Inspect(folder);
                    if(write){
                        if(found!=previous)throw new InvalidOperationException(T("游戏文件已变化，请重新检查。","Game files changed. Recheck the folder."));
                        Patch.Apply(folder,requested);
                        found=Patch.Check(folder);
                        if(found!=requested)throw new InvalidOperationException(T("未能确认安装结果，请重新检查。","Installation could not be verified. Recheck the folder."));
                    }
                    return found;
                });
                if(IsDisposed||Disposing)return;
                active=installed;verified=folder;
                motion.Checked=installed>=0&&(installed&1)!=0;ui.Checked=installed>=0&&(installed&2)!=0;
                complete=write;
            }catch(Exception ex){
                if(IsDisposed||Disposing)return;
                active=-1;verified="";error=String.IsNullOrEmpty(ex.Message)?ex.GetType().Name:ex.Message;
                if(write)MessageBox.Show(this,error,T("未完成更改","Changes incomplete"),MessageBoxButtons.OK);
            }finally{
                busy=writing=false;
                if(!IsDisposed&&!Disposing){
                    if(active<0)motion.Checked=ui.Checked=false;
                    RefreshState();
                }
            }
        }

        private void Header(Graphics g)
        {
            Rectangle r=R(0,0,W,106);
            using(Brush b=new LinearGradientBrush(r,Hex(0x262840),Hex(0x131e2f),10f))g.FillRectangle(b,r);
            GraphicsState state=g.Save();g.SetClip(r);g.ScaleTransform(z,z);
            using(Pen orbit=new Pen(Color.FromArgb(42,Hex(0x9eaff6)),1))
            using(Pen rays=new Pen(Color.FromArgb(58,Gold),1))
            using(Brush star=new SolidBrush(Color.FromArgb(138,Gold))){
                for(int i=42;i<=148;i+=28)g.DrawEllipse(orbit,619-i,132-i,2*i,2*i);
                for(int j=0;j<18;j++){
                    double a=Math.PI*(1+j/18.0);
                    float dx=(float)Math.Cos(a),dy=(float)Math.Sin(a);
                    g.DrawLine(rays,619+dx*98,132+dy*98,619+dx*(j%3==0?138:108),132+dy*(j%3==0?138:108));
                    if(j%3==0)g.FillEllipse(star,617+dx*126,130+dy*126,4,4);
                }
                g.DrawEllipse(orbit,480,10,346,192);
                g.DrawEllipse(orbit,404,51,423,99);
                g.DrawLine(rays,0,105.5f,W,105.5f);
            }
            g.TranslateTransform(32,21);
            using(Pen line=new Pen(Gold,1.7f))
            using(Pen thin=new Pen(Color.FromArgb(175,Gold),1))
            using(SolidBrush gold=new SolidBrush(Gold))
            using(SolidBrush glass=new SolidBrush(Hex(0x181b30))){
                line.LineJoin=LineJoin.Round;
                g.FillEllipse(glass,3,4,56,56);g.DrawEllipse(thin,3,4,56,56);
                g.DrawPolygon(line,new Point[]{new Point(31,1),new Point(58,17),new Point(58,47),
                    new Point(31,63),new Point(4,47),new Point(4,17)});
                g.DrawLine(line,16,16,46,16);g.DrawLine(line,16,48,46,48);
                g.DrawLines(line,new Point[]{new Point(20,16),new Point(20,22),new Point(42,42),new Point(42,48)});
                g.DrawLines(line,new Point[]{new Point(42,16),new Point(42,22),new Point(20,42),new Point(20,48)});
                g.FillPolygon(gold,new Point[]{new Point(25,22),new Point(37,22),new Point(31,28)});
                g.FillPolygon(gold,new Point[]{new Point(24,45),new Point(31,39),new Point(38,45)});
                g.FillEllipse(gold,30,35,2,2);g.FillEllipse(gold,9,30,4,4);g.FillEllipse(gold,49,30,4,4);
            }
            g.Restore(state);
            TextAt(g,"Chronicon",Paper,31,R(112,16,210,45),Brand);
            int x=112+Measure(g,"Chronicon",31,Brand)+16;
            string sub=T("社区模组","Community Mods");
            TextAt(g,sub,Gold,19,R(x,23,210,39),Strong);
            Chip(g,"v1.1 beta",Gold,x+Measure(g,sub,19,Strong)+14,32);
            TextAt(g,"Steam   /   Windows x64   /   1.63.2   /   Build 27687625",Dim,13,R(114,62,480,22));
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            if(path==null||apply==null)return;
            Graphics g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
            Header(g);
            TextAt(g,T("游戏目录","Game folder"),Paper,17,R(32,119,530,27),Strong);
            Box(g,R(32,155,442,44),7,Field,path.Focused?Gold:Rule);
            Color state=busy?Gold:active>=0?Mint:error.Length!=0||active==RestoreOnly?Amber:Dim;
            IconAt(g,busy?Art.Dot:active>=0?Art.Checked:Art.Alert,32,209,18,state);
            TextAt(g,StateText(),state,14,R(58,203,583,30));
            TextAt(g,T("选择模组","Choose mods"),Paper,17,R(32,246,335,28),Strong);
            TextAt(g,T("可单独启用，也可组合使用","Use either mod or enable both"),Dim,14,R(380,246,364,28),Segoe,TextFormatFlags.Right);
            using(Pen p=new Pen(Rule))g.DrawLine(p,P(32),P(506),P(W-32),P(506));
            IconAt(g,Art.Safe,32,517,19,Dim);
            TextAt(g,T("请先退出游戏。安装或恢复不会改动存档。","Close the game before applying changes. Save files are untouched."),Dim,14,R(59,511,682,30));
        }
        protected override void Dispose(bool disposing)
        {
            if(disposing&&!IsDisposed&&!Disposing){
                tip.Dispose();
                if(path!=null&&!path.IsDisposed)path.Font.Dispose();
            }
            base.Dispose(disposing);
        }
    }
}
