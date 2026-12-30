"""Run upgrades only in temporary copies. Arguments are pristine game files and the 1.0 beta app."""
import sys,shutil,tempfile
from pathlib import Path
import test_install as t
assert __debug__ and len(sys.argv)==4
new=t.APP
old=Path(sys.argv[3]).resolve()
assert t.sha(old)=='bf09e591f73e70738a2f9d6754bacb62403c81259a146d1c49d6270b4ce93229'
src=[Path(s).resolve() for s in sys.argv[1:3]]
def hashes(files):return [t.sha(f) for f in files]
def stamp(files):return [(f.stat().st_size, f.stat().st_mtime_ns) for f in files]
assert hashes(src)==[t.HASHES[0],t.HASHES[4]]
for i,action in enumerate(('motion','ui','both'),1):
    with tempfile.TemporaryDirectory(dir=t.HERE/'tests') as folder:
        game=Path(folder)
        pair=[game/'Chronicon.exe',game/'data.win']
        for f,d in zip(src,pair):shutil.copyfile(f,d)
        backups=[game/'ChroniconModBackup-27687625'/(p.name+'.original') for p in pair]
        t.APP=old
        t.run(game,action,i)
        before=stamp(backups)
        t.APP=new
        t.run(game,'check',i+4)
        t.run(game,action,i)
        assert hashes(pair)==[t.HASHES[i],t.HASHES[4+(i>>1)]]
        t.run(game,'restore',0)
        assert hashes(pair)==hashes(src)==hashes(backups) and stamp(backups)==before
        print('PASS 1.0 upgrade', action,'and pristine restore. Backup preserved.', flush=True)
