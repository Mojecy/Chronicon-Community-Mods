"""Compile with the Windows .NET Framework 4.x x64 compiler. No downloads."""
import os,subprocess,hashlib
from pathlib import Path

HERE=Path(__file__).resolve().parent
def build():
    csc=Path(os.environ['WINDIR'])/'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
    (HERE/'stage').mkdir(exist_ok=True)
    opts=['/nologo','/optimize+','/codepage:65001','/platform:x64','/target:winexe',
          '/reference:System.Drawing.dll','/reference:System.Windows.Forms.dll',
          r'/win32manifest:installer\app.manifest',r'/out:stage\ChroniconMods.exe',
          '/resource:FONT-NOTICES.txt,FONT-NOTICES.txt']
    if (HERE/'installer/Community.ico').is_file():
        opts+=[r'/win32icon:installer\Community.ico']
    opts+=[f'/resource:pieces\\{name}.gz,{name}.gz' for name in ('atlas','motion','ui','both','fx0','fx1','fx2','fx3')]
    sources=sorted(Path('installer')/s.name for s in (HERE/'installer').glob('*.cs'))
    subprocess.run([csc,*opts,*sources],cwd=HERE,check=True)
    out=HERE/'stage/ChroniconMods.exe'
    print(out.name, out.stat().st_size, hashlib.sha256(out.read_bytes()).hexdigest())
if __name__=='__main__':build()
