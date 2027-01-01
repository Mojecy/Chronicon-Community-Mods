// Compile with installer/{Patch,Mode,*Catalog}.cs.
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
                Require(Catalog.Exe.Length==4 && FxCatalog.Exe.Length==196,"Current catalog sizes");
                Require(LegacyCatalog.Basic.Length==3 && LegacyCatalog.Fx.Length==60,"Legacy catalog sizes");
                string old=String.Concat(LegacyCatalog.Basic)+String.Concat(LegacyCatalog.Fx);
                using(var sha=SHA256.Create()){
                    byte[] hash=sha.ComputeHash(Encoding.ASCII.GetBytes(old));
                    Require(BitConverter.ToString(hash).Replace("-","").ToLowerInvariant()==
                        "0c9f073354ab635df37ed44b63652028dbd7aeb11c4b6d26dc55bcece19ee1bb","Legacy catalog order/content");
                }
                Require(Catalog.Data[1]=="83f8d8f65ed2fe9a71d3ae28368952290d949861f2fa6b8681342b18de52860a","Legacy atlas compatibility");
                Require(Patch.ExecutableMode("0d6f19bd5f2ec568098309471d96272b13acb14f02b8b0e1225283f909e6c371")==Mode.Legacy+3,"1.1 motion + UI must offer an upgrade");
                Require(Patch.ExecutableMode("ea6fb2ac7e4a4c89578ce6d960ee2785565e87ace2d8d84d146734e8d8ee55e6")==5,"1.0 motion");
                Require(Patch.ExecutableMode("f692aab99af9415bfe9a3ae4fe16e24aa59998cd880867a4ebcfc5be709f03b4")==6,"1.0 UI");
                Require(Patch.ExecutableMode("d8ef6194fe0de2520375bc651bf311335faf15be3039b71b9a689069d0ecf727")==7,"1.0 motion + UI");
                Require(Patch.ExecutableMode(new string('0',64))==-1,"Unknown hash");
                for(int i=-1;i<=512;i++){
                    bool previous=(5<=i&&i<=7)||(257<=i&&i<=259)||(268<=i&&i<=463);
                    Require(Mode.Earlier(i)==previous && !(previous && Mode.Valid(i)),"Invalid recognition state "+i);
                }
                for(int i=5;i<=7;i++)Require(Mode.Selected(i)==i-4,"1.0 selection "+i);
                Require(PrevCatalog.Exe.Length==4 && PrevFxCatalog.Exe.Length==60,"1.2.1 catalog sizes");
                using(var sha=SHA256.Create()){
                    string prior=String.Concat(PrevCatalog.Exe)+String.Concat(PrevFxCatalog.Exe);
                    byte[] hash=sha.ComputeHash(Encoding.ASCII.GetBytes(prior));
                    Require(BitConverter.ToString(hash).Replace("-","").ToLowerInvariant()==
                        "4bce0fe94f5481bf4be8ecfd0aad55b0e7e3dfdba151ab1cb8b6e6b6bfcf945d","1.2.1 catalog changed");
                }
                Require(Rc122FxCatalog.Exe.Length==60,"1.2.2 RC1 catalog size");
                using(var sha=SHA256.Create()){
                    byte[] hash=sha.ComputeHash(Encoding.ASCII.GetBytes(String.Concat(Rc122FxCatalog.Exe)));
                    Require(BitConverter.ToString(hash).Replace("-","").ToLowerInvariant()==
                        "c52ee716806b6831380b965aca7d39cd5530d18ac2924c948547c8f4a95f68c2","1.2.2 RC1 catalog changed");
                }
                int[] levels={100,75,50,25};
                for(int b=0;b<4;b++){
                    Require(Mode.Make(b,10,10)==88+b,"10/10");
                    for(int s=0;s<4;s++){
                        Require(Mode.Make(b,10,levels[s])==72+4*s+b,"10/player");
                        Require(Mode.Make(b,levels[s],10)==92+4*s+b,"10/summons");
                        for(int p=0;p<4;p++)
                            Require(Mode.Make(b,levels[p],levels[s])==(p+s==0?b:8+16*s+4*p+b),"Old pair index");
                    }
                }
                int upgrades=0,same=0,from121=0,from122=0,fromRC2=0,fromRC3=0,fromRC4=0,fromRC5=0;
                Require(Rc123R2Catalog.Basic.Length==4 && Rc123R2Catalog.Fx.Length==96,"RC2 configuration count");
                using(var sha=SHA256.Create()){
                    string rc2=String.Concat(Rc123R2Catalog.Basic)+String.Concat(Rc123R2Catalog.Fx);
                    string digest=BitConverter.ToString(sha.ComputeHash(Encoding.ASCII.GetBytes(rc2))).Replace("-","").ToLowerInvariant();
                    Require(digest=="c09bd46cd39e29964caa4bc48778c2db7d359cfb7a96d63c3b309c2b2f2feba3","RC2 catalog order and contents");
                }
                Require(Rc123R3Catalog.Exe.Length==96,"RC3 FX configuration count");
                using(var sha=SHA256.Create()){
                    // RC3, RC4 and RC5 share all four non-FX executables.
                    string rc3=String.Concat(Rc123R5Catalog.Basic)+String.Concat(Rc123R3Catalog.Exe);
                    string digest=BitConverter.ToString(sha.ComputeHash(Encoding.ASCII.GetBytes(rc3))).Replace("-","").ToLowerInvariant();
                    Require(digest=="97fb170990949d03bafb722334b8adc1ea6a406a521d6decf5a24a19976c2253","RC3 catalog order and contents");
                }
                Require(Rc123R4Catalog.Exe.Length==96,"RC4 FX configuration count");
                using(var sha=SHA256.Create()){
                    string rc4=String.Concat(Rc123R5Catalog.Basic)+String.Concat(Rc123R4Catalog.Exe);
                    string digest=BitConverter.ToString(sha.ComputeHash(Encoding.ASCII.GetBytes(rc4))).Replace("-","").ToLowerInvariant();
                    Require(digest=="630ce45c248d33eed35bef149df3608c6376c7857a739594b99ee8e8764cd257","RC4 catalog order and contents");
                }
                Require(Rc123R5Catalog.Basic.Length==4 && Rc123R5Catalog.Fx.Length==196,"RC5 configuration count");
                using(var sha=SHA256.Create()){
                    string rc5=String.Concat(Rc123R5Catalog.Basic)+String.Concat(Rc123R5Catalog.Fx);
                    string digest=BitConverter.ToString(sha.ComputeHash(Encoding.ASCII.GetBytes(rc5))).Replace("-","").ToLowerInvariant();
                    Require(digest=="69969569999e5366c823250b477c8191d602cb574b28d30209ebb8b51d8004b5","RC5 catalog order and contents");
                }
                for(int i=0;i<=207;i++)if(Mode.Valid(i)){
                    string current=i<4?Catalog.Exe[i]:FxCatalog.Exe[i-12];
                    Require(Patch.ExecutableMode(current)==i && Mode.Selected(i)==i,"Current mode "+i);
                    Require(Mode.Make(i&3,Mode.Player(i),Mode.Summon(i),Mode.Ground(i))==i,"FX levels "+i);
                    string oldRC5=i<4?Rc123R5Catalog.Basic[i]:Rc123R5Catalog.Fx[i-12];
                    int rc5Mode=Patch.ExecutableMode(oldRC5);
                    Require(rc5Mode==(current==oldRC5?i:Mode.Legacy+i) && Mode.Selected(rc5Mode)==i,"RC5 configuration "+i);
                    Require(Mode.Description(rc5Mode).EndsWith(Mode.Description(i)),"RC5 description "+i);
                    Require(Mode.Earlier(rc5Mode)==((i&2)!=0),"RC5 only UI-related configurations should upgrade "+i);
                    if(Mode.Earlier(rc5Mode))fromRC5++;
                    if(i>=108){
                        Require(Mode.Ground(i)&&Mode.Make(i&3,Mode.Player(i),Mode.Summon(i))==(i>=204?i-204:i-96),"Independent ground option "+i);
                        continue;
                    }
                    string oldRC4=i<4?Rc123R5Catalog.Basic[i]:Rc123R4Catalog.Exe[i-12];
                    int rc4Mode=Patch.ExecutableMode(oldRC4);
                    Require(rc4Mode==(current==oldRC4?i:Mode.Legacy+i) && Mode.Selected(rc4Mode)==i && !Mode.Ground(i),"RC4 configuration "+i);
                    if(Mode.Earlier(rc4Mode))fromRC4++;
                    string oldRC2=i<4?Rc123R2Catalog.Basic[i]:Rc123R2Catalog.Fx[i-12];
                    int rc2Mode=Patch.ExecutableMode(oldRC2);
                    Require(Mode.Selected(rc2Mode)==i && Mode.Earlier(rc2Mode)==(i>=12 || (i&2)!=0),"RC2 configuration "+i);
                    if(Mode.Earlier(rc2Mode))fromRC2++;
                    string oldRC3=i<4?Rc123R5Catalog.Basic[i]:Rc123R3Catalog.Exe[i-12];
                    int rc3Mode=Patch.ExecutableMode(oldRC3);
                    Require(rc3Mode==(current==oldRC3?i:Mode.Legacy+i) && Mode.Selected(rc3Mode)==i,"RC3 configuration "+i);
                    if(Mode.Earlier(rc3Mode))fromRC3++;
                    if(i>=12){
                        int previousRc=Patch.ExecutableMode(Rc123FxCatalog.Exe[i-12]);
                        Require(previousRc==Mode.Legacy+i && Mode.Selected(previousRc)==i,"RC1 upgrade "+i);
                    }
                    if(i>71)continue;
                    if(i>=12){
                        int rc122=Patch.ExecutableMode(Rc122FxCatalog.Exe[i-12]);
                        Require(rc122==Mode.Legacy+i && Mode.Selected(rc122)==i,"1.2.2 RC1 upgrade "+i);
                        from122++;
                    }
                    string prior=i<4?PrevCatalog.Exe[i]:PrevFxCatalog.Exe[i-12];
                    int before=Patch.ExecutableMode(prior);
                    Require(Mode.Selected(before)==i,"1.2.1 selection "+i);
                    Require(Mode.Earlier(before)==(i!=0),"1.2.1 upgrade "+i);
                    if(Mode.Earlier(before))from121++;
                    if(i==0)continue;
                    string previous=i<4?LegacyCatalog.Basic[i-1]:LegacyCatalog.Fx[i-12];
                    int detected=Patch.ExecutableMode(previous);
                    Require(detected==(current==previous?i:Mode.Legacy+i),"Legacy mapping "+i);
                    Require(Mode.Selected(detected)==i && (detected&3)==(i&3),"Preserve selection "+i);
                    Require(Mode.Description(detected).EndsWith(Mode.Description(i)),"Description "+i);
                    if(Mode.Earlier(detected))upgrades++;else same++;
                }
                Require(upgrades+same==63,"Legacy coverage");
                Require(from121==63 && from122==60,"1.2.1 / 1.2.2 RC1 upgrade coverage");
                Require(fromRC2==98 && fromRC3==98 && fromRC4==98 && fromRC5==100,"1.2.3 upgrade coverage");
                Console.WriteLine("PASS 1.0 upgrades=3, 1.2 upgrades={0} unchanged={1}, 1.2.1 upgrades=63 unchanged=1, 1.2.2 RC1 upgrades=62 unchanged=2, 1.2.3 RC1 through RC4 each upgrades=98 unchanged=2, RC5 upgrades=100 unchanged=100, current=200",upgrades,same);
                return 0;
            }catch(Exception ex){
                Console.Error.WriteLine(ex.Message);
                return 1;
            }
        }
    }
}
