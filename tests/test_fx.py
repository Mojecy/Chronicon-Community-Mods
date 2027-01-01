"""Only temporary copies. Run with Chronicon closed for a production install test."""
from test_install import *
import os
FX=re.findall('[0-9a-f]{64}',(HERE/'installer/FxCatalog.cs').read_text(encoding='ascii'))
def cli(app,root,mode,*args,fail=False):
    p=subprocess.run([app,*args,root],cwd=root,capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW,timeout=100)
    assert p.returncode==int(fail),(args,p.returncode,p.stdout,p.stderr)
    if p.stdout and not fail:assert p.stdout.startswith(f'OK {mode} '.encode()),(mode,p.stdout)
def test_fx(sandbox,src,app):
    assert len(FX)==196 and len(set(FX))==196
    game=sandbox/'Chronicon'
    game.mkdir()
    files=[game/'Chronicon.exe',game/'data.win']
    for old,new in zip(src,files):shutil.copyfile(old,new)
    backup=game/'ChroniconModBackup-27687625'
    hashes=lambda:[sha(f) for f in files]
    original=hashes()
    assert original==[HASHES[0],HASHES[4]]
    sentinel=game/'saved-test.sav'
    sentinel.write_bytes(b'unrelated file')
    cli(APP,game,0,'--check')
    cli(APP,game,0,'--fx','both','0','25',fail=True)
    cli(APP,game,0,'--fx','both','5','10',fail=True)
    cli(APP,game,0,'--fx','both','10','15',fail=True)
    cli(APP,game,0,'--fx','invalid','75','25',fail=True)
    cli(APP,game,0,'--fx','both','10','25','--unknown',fail=True)
    assert hashes()==original and not backup.exists()
    if app!=APP:
        cli(APP,game,0,'--both',fail=True)
        assert hashes()==original and not backup.exists()
        print('PASS production running-game guard')
    cli(app,game,3,'--both')
    assert hashes()==[HASHES[3],HASHES[5]]
    dates=[(backup/(f.name+'.original')).stat().st_mtime_ns for f in files]
    for b,p,s,mode in [(3,50,25,67),(3,100,25,59),(3,25,100,23),(3,100,100,3),
                       (0,75,25,60),(1,50,50,49),(2,25,25,70),(3,25,25,71),
                       (0,10,100,72),(1,100,10,93),(2,10,25,86),(3,25,10,107),
                       (3,10,25,87),(3,10,10,91),(3,10,100,75),
                       (0,100,100,204),(1,100,100,205),(2,100,100,206),(3,100,100,207),
                       (0,75,100,108),(3,25,10,203),(3,10,25,183),(3,10,25,87)]:
        kind=['original','motion','ui','both'][b]
        cli(app,game,mode,'--fx',kind,str(p),str(s),*(['--ground-light'] if mode>=108 else []))
        assert hashes()==[FX[mode-12] if mode>=12 else HASHES[b],HASHES[4+int(b>=2)]]
        assert dates==[(backup/(f.name+'.original')).stat().st_mtime_ns for f in files]
        cli(APP,game,mode,'--check')
        print('PASS',mode,kind,p,s,flush=True)
    old=hashes()
    with locked(files[0]):
        cli(app,game,0,'--restore',fail=True)
    assert hashes()==old
    cli(app,game,0,'--restore')
    assert hashes()==original and not list(game.rglob('.chronicon-*.tmp'))
    assert [sha(backup/(f.name+'.original')) for f in files]==original
    assert sentinel.read_bytes()==b'unrelated file'
    print('PASS rollback and restore')
if __name__=='__main__':
    if not __debug__:raise RuntimeError('Enable assertions')
    args=sys.argv[1:]
    assert len(args)==2
    with tempfile.TemporaryDirectory(prefix='test-fx-',dir=HERE/'tests') as folder:
        test_fx(Path(folder),[Path(arg) for arg in args],APP)
