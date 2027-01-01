using System;
namespace ChroniconCommunity {
    // Only Valid states can be requested. Recognition keeps the previous version
    // distinct until a write has been verified, even for an unchanged selection.
    internal static class Mode {
        internal const int Legacy = 256;
        // RC5 appends the same 96 combinations with decorative ground light
        // dimming on, then four ground-only builds with friendly FX at 100%.
        internal static bool Valid(int mode) { return (0<=mode && mode<4) || (12<=mode && mode<=207); }
        internal static bool Ground(int mode) { return mode>=108 && mode<=207; }
        internal static bool Friendly(int mode) { return mode>=12 && mode<204; }
        internal static bool Earlier(int mode) {
            return (5<=mode && mode<=7) || (mode>Legacy && mode<=Legacy+107 && Valid(mode-Legacy));
        }
        internal static int Selected(int mode) {
            if(!Earlier(mode)) return mode;
            return mode<Legacy ? mode&3 : mode-Legacy;
        }
        static readonly int[] Percent={100,75,50,25,10};
        static int Index(int pct) {
            int index=Array.IndexOf(Percent,pct);
            if (index<0) throw new ArgumentOutOfRangeException("pct","10, 25, 50, 75, 100");
            return index;
        }
        internal static int Make(int basic,int playerPct,int summonPct,bool ground=false) {
            if (basic<0 || basic>3) throw new ArgumentOutOfRangeException("basic");
            // Keep the first 16 pairs compatible with 1.2 through 1.2.2.
            // Pairs 16..20 have player=10, 21..24 have summons=10 only.
            int p=Index(playerPct),s=Index(summonPct);
            int level=p==4?16+s:s==4?21+p:p+4*s;
            if(level==0)return (ground?204:0)+basic;
            return 8+basic+4*level+(ground?96:0);
        }
        internal static int Player(int mode) {
            if(!Friendly(mode))return 100;
            if(Ground(mode))mode-=96;
            int level=(mode-8)/4;
            return Percent[level<16?level%4:level<21?4:level-21];
        }
        internal static int Summon(int mode) {
            if(!Friendly(mode))return 100;
            if(Ground(mode))mode-=96;
            int level=(mode-8)/4;
            return Percent[level<16?level/4:level<21?level-16:4];
        }
        internal static string Description(int mode) {
            if (Earlier(mode)) {
                int target=Selected(mode);
                return (mode<Legacy?"v1.0-":target<12?"v1.1/1.2-":"v1.2-")+Description(target);
            }
            if (!Valid(mode)) throw new ArgumentOutOfRangeException("mode");
            string basic=new[]{"original","motion","ui","both"}[mode&3];
            if (mode<12) return basic;
            return (mode%4==0?"fx":basic+"-fx")+" player="+Player(mode)+" summon="+Summon(mode)+(Ground(mode)?" ground-light=on":"");
        }
    }
}
