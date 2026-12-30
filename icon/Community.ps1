# Render the installer header's hourglass from geometry alone.
# Run in Windows PowerShell 5.1: .\Community.ps1
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
if (-not ('CommunityIcon' -as [type])) {
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;
using System.Drawing.Drawing2D;

public static class CommunityIcon {
    static readonly int[] Sizes = {16,20,24,28,32,40,48,56,64,80,96,128,256};
    static Color Rgb(int rgb) { return Color.FromArgb(255,Color.FromArgb(rgb)); }
    static PointF Pt(float x, float y) { return new PointF(x,y); }

    static Bitmap Paint(int size) {
        bool tiny = size <= 24, compact = size < 40;
        float rim = tiny ? 3.1f : compact ? 2.7f : 1.9f;
        float weight = tiny ? 4.9f : compact ? 3.65f : size < 96 ? 2.95f : 2.6f;
        Bitmap image = new Bitmap(size,size,PixelFormat.Format32bppArgb);
        using (Graphics g = Graphics.FromImage(image))
        using (Brush glass = new LinearGradientBrush(Pt(16,2),Pt(42,62),Rgb(0x282c48),Rgb(0x101521)))
        using (Brush gold = new LinearGradientBrush(Pt(12,8),Pt(52,55),Rgb(0xffedbf),Rgb(0xe9bc74)))
        using (Pen frame = new Pen(gold,rim))
        using (Pen pen = new Pen(gold,weight))
        using (Pen thin = new Pen(Color.FromArgb(163,Rgb(0xf4d698)),1.05f)) {
            g.SmoothingMode=SmoothingMode.AntiAlias;
            g.PixelOffsetMode=PixelOffsetMode.HighQuality;
            g.ScaleTransform(size/64f,size/64f);
            frame.LineJoin=pen.LineJoin=LineJoin.Round;
            pen.StartCap=pen.EndCap=LineCap.Round;
            PointF[] hex = {Pt(32,2),Pt(59,17),Pt(59,47),Pt(32,62),Pt(5,47),Pt(5,17)};
            g.FillPolygon(glass,hex);
            if (!compact) g.DrawEllipse(thin,5.8f,5.8f,52.4f,52.4f);
            g.DrawPolygon(frame,hex);
            if (!compact) {
                g.FillEllipse(gold,10,30,4,4);
                g.FillEllipse(gold,50,30,4,4);
            }
            g.DrawLine(pen,17,16,47,16);
            g.DrawLine(pen,17,48,47,48);
            g.DrawLines(pen,new Point[]{new Point(20,16),new Point(20,22),new Point(44,42),new Point(44,48)});
            g.DrawLines(pen,new Point[]{new Point(44,16),new Point(44,22),new Point(20,42),new Point(20,48)});
            if (!tiny) g.FillPolygon(gold,new PointF[]{Pt(25.5f,21),Pt(38.5f,21),Pt(32,27)});
            float floor=tiny ? 48 : compact ? 46 : 44.5f;
            g.FillPolygon(gold,new PointF[]{Pt(24,floor),Pt(32,39),Pt(40,floor)});
            if (size >= 48) g.FillEllipse(gold,30.85f,34.9f,2.3f,2.3f);
        }
        return image;
    }

    static byte[] Frame(int size) {
        using(Bitmap b=Paint(size))
        using(MemoryStream ms=new MemoryStream())
        using(BinaryWriter w=new BinaryWriter(ms)) {
            if(size>=128) b.Save(ms,ImageFormat.Png);
            else {
                // Straight-alpha BGRA DIB, followed by the legacy AND mask.
                int stride=(size+31)/32*4;
                byte[] mask=new byte[stride*size];
                w.Write(40);w.Write(size);w.Write(size*2);w.Write((short)1);w.Write((short)32);
                w.Write(0);w.Write(size*size*4);w.Write(0);w.Write(0);w.Write(0);w.Write(0);
                for(int y=0;y<size;y++) for(int x=0;x<size;x++) {
                    Color c=b.GetPixel(x,size-1-y);
                    w.Write(c.ToArgb());
                    if(c.A==0)mask[y*stride+x/8]|=(byte)(128>>(x%8));
                }
                w.Write(mask);
            }
            return ms.ToArray();
        }
    }

    public static void Save(string filename) {
        using(MemoryStream ms=new MemoryStream())
        using(BinaryWriter w=new BinaryWriter(ms)) {
            byte[][] frames=new byte[Sizes.Length][];
            int offset=6+16*Sizes.Length;
            w.Write((short)0);w.Write((short)1);w.Write((short)Sizes.Length);
            for(int i=0;i<Sizes.Length;i++) {
                byte length=(byte)(Sizes[i]%256);
                frames[i]=Frame(Sizes[i]);
                w.Write(length);w.Write(length);w.Write((short)0);
                w.Write((short)1);w.Write((short)32);w.Write(frames[i].Length);w.Write(offset);
                offset+=frames[i].Length;
            }
            foreach(byte[] f in frames)w.Write(f);
            for(int i=0;i<Sizes.Length;i++) {
                int size=Sizes[i];
                if(size>=128) {
                    using(MemoryStream png=new MemoryStream(frames[i]))
                    using(Image check=Image.FromStream(png))
                        if(check.Width!=size || check.Height!=size)throw new InvalidDataException("PNG size mismatch "+size);
                    continue;
                }
                ms.Position=0;
                using(Icon check=new Icon(ms,size,size))
                    if(check.Width!=size || check.Height!=size)throw new InvalidDataException("ICO size mismatch "+size+" vs "+check.Width);
            }
            File.WriteAllBytes(filename,ms.ToArray());
        }
    }
}
'@
}
$installer = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\installer')).Path
[CommunityIcon]::Save((Join-Path $installer 'Community.ico'))
