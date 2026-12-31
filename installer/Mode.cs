using System;
namespace ChroniconCommunity {
    // Only Valid states can be requested. Recognition keeps the previous version
    // distinct until a write has been verified, even for an unchanged selection.
    internal static class Mode {
        internal const int Legacy = 256;
        internal static bool Valid(int mode) { return (0<=mode && mode<4) || (12<=mode && mode<=71); }
        internal static bool Earlier(int mode) {
            return (5<=mode && mode<=7) || (mode>Legacy && Valid(mode-Legacy));
        }
        internal static int Selected(int mode) {
            if(!Earlier(mode)) return mode;
            return mode<Legacy ? mode&3 : mode-Legacy;
        }
        static int Index(int pct) {
            if (pct<25 || pct>100 || pct%25!=0) throw new ArgumentOutOfRangeException("pct","25, 50, 75, 100");
            return (100-pct)/25;
        }
        internal static int Make(int basic,int playerPct,int summonPct) {
            if (basic<0 || basic>3) throw new ArgumentOutOfRangeException("basic");
            int level=Index(playerPct)+4*Index(summonPct);
            return level==0 ? basic : 8+basic+4*level;
        }
        internal static int Player(int mode) { return mode<12?100:100-25*((mode-8)/4%4); }
        internal static int Summon(int mode) { return mode<12?100:100-25*((mode-8)/16); }
        internal static string Description(int mode) {
            if (Earlier(mode)) {
                int target=Selected(mode);
                return (mode<Legacy?"v1.0-":target<12?"v1.1/1.2-":"v1.2-")+Description(target);
            }
            if (!Valid(mode)) throw new ArgumentOutOfRangeException("mode");
            string basic=new[]{"original","motion","ui","both"}[mode&3];
            if (mode<12) return basic;
            return (mode%4==0?"fx":basic+"-fx")+" player="+Player(mode)+" summon="+Summon(mode);
        }
    }
}
