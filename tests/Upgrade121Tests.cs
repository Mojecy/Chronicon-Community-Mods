// Compile with installer/{Patch,Mode,Catalog,FxCatalog,LegacyCatalog}.cs.
// Runs against the generated manifests only. Never launches or patches a game.
using System;
using System.Text;
using System.Security.Cryptography;

namespace ChroniconCommunity {
    public static class Upgrade121Tests {
        static void Require(bool ok,string message) {
            if(!ok)throw new Exception(message);
        }
        public static int Main() {
            try {
                Require(Catalog.Exe.Length==4 && FxCatalog.Exe.Length==60,"Current catalog sizes");
                Require(LegacyCatalog.Basic.Length==3 && LegacyCatalog.Fx.Length==60,"Legacy catalog sizes");
                string old=String.Concat(LegacyCatalog.Basic)+String.Concat(LegacyCatalog.Fx);
                using(var sha=SHA256.Create()){
                    byte[] hash=sha.ComputeHash(Encoding.ASCII.GetBytes(old));
                    Require(BitConverter.ToString(hash).Replace("-","").ToLowerInvariant()==
                        "0c9f073354ab635df37ed44b63652028dbd7aeb11c4b6d26dc55bcece19ee1bb","Legacy catalog order/content");
                }
                Require(Catalog.Data[1]=="83f8d8f65ed2fe9a71d3ae28368952290d949861f2fa6b8681342b18de52860a","Legacy atlas compatibility");
                Require(Patch.ExecutableMode("0d6f19bd5f2ec568098309471d96272b13acb14f02b8b0e1225283f909e6c371")==Mode.Legacy+3,"1.1 motion + UI must offer an upgrade");
                Require(Patch.ExecutableMode("ea6fb2ac7e4a4c89578ce6d960ee2785565e87ace2d8d84d146734e8d8ee55e6")==5,"1.0 recognition");
                Require(Patch.ExecutableMode(new string('0',64))==-1,"Unknown hash");
                for(int i=-1;i<=400;i++){
                    bool previous=(5<=i&&i<=7)||(257<=i&&i<=259)||(268<=i&&i<=327);
                    Require(Mode.Earlier(i)==previous && !(previous && Mode.Valid(i)),"Invalid recognition state "+i);
                }
                for(int i=5;i<=7;i++)Require(Mode.Selected(i)==i-4,"1.0 selection "+i);
                int upgrades=0,same=0;
                for(int i=0;i<=71;i++)if(Mode.Valid(i)){
                    string current=i<4?Catalog.Exe[i]:FxCatalog.Exe[i-12];
                    Require(Patch.ExecutableMode(current)==i && Mode.Selected(i)==i,"Current mode "+i);
                    if(i==0)continue;
                    string previous=i<4?LegacyCatalog.Basic[i-1]:LegacyCatalog.Fx[i-12];
                    int detected=Patch.ExecutableMode(previous);
                    Require(detected==(current==previous?i:Mode.Legacy+i),"Legacy mapping "+i);
                    Require(Mode.Selected(detected)==i && (detected&3)==(i&3),"Preserve selection "+i);
                    Require(Mode.Description(detected).EndsWith(Mode.Description(i)),"Description "+i);
                    if(Mode.Earlier(detected))upgrades++;else same++;
                }
                Require(upgrades+same==63,"Legacy coverage");
                Console.WriteLine("PASS 1.2.1 upgrades={0} unchanged={1} current=64",upgrades,same);
                return 0;
            }catch(Exception ex){
                Console.Error.WriteLine(ex.Message);
                return 1;
            }
        }
    }
}
