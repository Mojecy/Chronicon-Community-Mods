"""Exercise only a temporary sandbox. The first two inputs are read-only."""
import sys, re, hashlib, ctypes, tempfile, shutil, subprocess
from contextlib import contextmanager
from pathlib import Path

HERE=Path(__file__).resolve().parents[1]
APP=HERE/'stage/ChroniconMods.exe'
HASHES=re.findall('[0-9a-f]{64}',(HERE/'installer/Catalog.cs').read_text(encoding='ascii'))
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

@contextmanager
def locked(path):
    k32=ctypes.WinDLL("kernel32",use_last_error=True)
    op=k32.CreateFileW
    op.argtypes=[ctypes.c_wchar_p,ctypes.c_uint,ctypes.c_uint,ctypes.c_void_p,
                 ctypes.c_uint,ctypes.c_uint,ctypes.c_void_p]
    op.restype=ctypes.c_void_p
    close=k32.CloseHandle
    close.argtypes=[ctypes.c_void_p]
    close.restype=ctypes.c_int
    h=op(str(path),0x80000000,1,None,3,0,None)
    if h==ctypes.c_void_p(-1).value:raise ctypes.WinError(ctypes.get_last_error())
    try:yield
    finally:
        if not close(h):raise ctypes.WinError(ctypes.get_last_error())

def run(root,action,expect=None):
    a=subprocess.run([APP,'--'+action,str(root)],cwd=root,capture_output=True,
                     creationflags=subprocess.CREATE_NO_WINDOW,timeout=100)
    assert a.returncode==(1 if expect is None else 0),(action,expect,a.returncode,a.stdout,a.stderr)
    if expect is not None and a.stdout:assert a.stdout.startswith(('OK %d '%expect).encode()),a.stdout

def test(sandbox,src):
    game=sandbox/'我的 游戏'/'Chronicon'
    game.mkdir(parents=True)
    files=[game/'Chronicon.exe',game/'data.win']
    backup=game/'ChroniconModBackup-27687625'
    copies=[backup/(p.name+'.original') for p in files]
    def hashes():return [sha(f) for f in files]
    def wanted(mode):return [HASHES[mode],HASHES[4+(mode>>1)]]
    def stamp(paths):return [(f.stat().st_mtime_ns,f.stat().st_size) for f in paths]
    def cleanup():assert not list(game.rglob('.chronicon-*.tmp'))
    assert list(map(sha,src))==wanted(0)
    run(game,'check')
    for old,new in zip(src,files):shutil.copyfile(old,new)
    sentinel=game/'test-save.sav'
    sentinel.write_bytes(b'untouched')
    start=stamp(files)
    run(game,'check',0);run(game,'restore',0);run(game,'typo')
    assert stamp(files)==start and not backup.exists()
    print('PASS missing files, unknown command, read-only check and unmodified restore')
    for i in (0,1):
        with files[i].open('r+b') as f:
            f.seek(100); first=f.read(1); f.seek(100);f.write(bytes([first[0]^1]))
        bad=hashes();run(game,'both');run(game,'restore')
        assert hashes()==bad and not backup.exists()
        shutil.copyfile(src[i],files[i])
    print('PASS rejected unknown executable and data, no writes')
    with locked(files[0]):
        run(game,'both')
    assert hashes()==wanted(0) and list(map(sha,copies))==wanted(0)
    cleanup()
    print('PASS locked executable rolled back data.win, original backups verified')
    dates=stamp(copies)
    previous=0
    for mode in (1,3,2,0,2,3,1,0):
        before=stamp(files)
        name=['restore','motion','ui','both'][mode]
        run(game,name,mode)
        assert hashes()==wanted(mode) and stamp(copies)==dates
        if mode>>1==previous>>1:assert before[1]==stamp(files)[1]
        if mode==2:
            run(game,'check',2)
            if previous==3:
                after=stamp(files);run(game,name,mode);assert after==stamp(files)
                shutil.copyfile(files[1],sandbox/'modded-data')
        previous=mode;cleanup()
        print('PASS',name,'verified both game files, backups preserved')
    shutil.copyfile(sandbox/'modded-data',files[1])
    before=stamp(files)
    run(game,'check');run(game,'ui');run(game,'motion')
    assert before==stamp(files)
    run(game,'restore',0)
    assert hashes()==wanted(0)
    print('PASS interrupted pair, only restore allowed')
    run(game,'motion',1)
    copies[0].rename(backup/'missing')
    before=stamp(files)
    run(game,'restore')
    assert before==stamp(files)
    copies[0].write_bytes(b'bad-backup')
    run(game,'both');run(game,'restore');run(game,'check')
    assert before==stamp(files) and copies[0].read_bytes()==b'bad-backup'
    (backup/'missing').replace(copies[0]);run(game,'restore',0)
    assert hashes()==wanted(0) and stamp(copies)==dates and list(map(sha,copies))==wanted(0)
    assert sentinel.read_bytes()==b'untouched'
    cleanup()
    print('PASS missing/damaged backup refused, final original pair byte-identical, unrelated file unchanged')

if __name__=='__main__':
    if not __debug__:raise RuntimeError('Enable assertions')
    if len(sys.argv)!=3:raise SystemExit('Usage: python tests/test_install.py clean-exe clean-data')
    if len(HASHES)!=6:raise RuntimeError('Catalog mismatch')
    print('Testing',sha(APP))
    with tempfile.TemporaryDirectory(prefix='mod-test-',dir=HERE/'tests') as path:
        test(Path(path),list(map(Path,sys.argv[1:])))
    print('PASS installer suite')
