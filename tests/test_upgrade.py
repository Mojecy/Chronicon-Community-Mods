"""Use pristine EXE, pristine data.win, then a 1.0 app or unpacked 1.2, 1.2.1, 1.2.2 RC1 or 1.2.3 RC1 through RC5 DevKit."""
import re,sys,shutil,tempfile
from pathlib import Path
from unittest.mock import patch
import test_install as t
if not __debug__:raise RuntimeError('Enable assertions')
def hashes(files):return [t.sha(f) for f in files]
def stamp(files):return [(f.stat().st_size, f.stat().st_mtime_ns) for f in files]

def manifest(name):
    return re.findall('[0-9a-f]{64}',(t.HERE/'installer'/(name+'.cs')).read_text('ascii'))

def prior_hashes(root):
    legacy=manifest('LegacyCatalog')
    rc5=manifest('Rc123R5Catalog')
    variants=[
        (legacy[2],legacy[3:],'d6b1b2c37a3eac833b035a6f710ad50a9ce8558a4ebd6b0127cbacea3c0ddf1a'),
        (manifest('PrevCatalog')[3],manifest('PrevFxCatalog'),'47132ebf169ba1433f2898f3e8a4d14eaf24c8fc098eb8a608797beb70c54198'),
        (manifest('Rc123R2Catalog')[3],manifest('Rc122FxCatalog'),'88ced87dd8a525ebdb2eabf00ead28f4880b230dcad7e9fb3a7e94470a814613'),
        (manifest('Rc123R2Catalog')[3],manifest('Rc123FxCatalog'),'fc1584e618c6cd44249935c5e817331835c627065a7bed6c4503e12b6764d0a7'),
        (manifest('Rc123R2Catalog')[3],manifest('Rc123R2Catalog')[4:],'ca298396f9cbf0756c63603401a2a0ad61449674537440140fad40900ed03249'),
        (rc5[3],manifest('Rc123R3Catalog'),'ff4c1b6c4255f2a5a985fcc93a2c36a4a63e85b921a825cf6feaddddbc369643'),
        (rc5[3],manifest('Rc123R4Catalog'),'56fc1b56ce4887ee519cbec65e6cc28d74fa3128bf1ea97528d84f625b7b5ad6'),
        (rc5[3],rc5[4:],'e06b6e90e0f1c8cab5e2462be47db8a560ed991a83e824da8dac837be4c305d6'),
    ]
    previous=Path(root)/'installer/FxCatalog.cs'
    if not previous.exists():return variants[0] # Also support an original 1.2 pieces-only fixture.
    hashes=re.findall('[0-9a-f]{64}',previous.read_text('ascii'))
    for variant in variants:
        if hashes==variant[1]:return variant
    raise ValueError('Unsupported previous FX catalog')

def test_previous(sandbox,src,app,previous):
    """Read only old deltas. Reuse a restored test_fx folder or a fresh temporary one."""
    from test_fx import FX,cli
    sys.path.insert(0,str(t.HERE))
    try:
        import verify_payloads as v
    finally:
        sys.path.pop(0)
    sandbox=Path(sandbox).resolve()
    assert sandbox.parent==t.HERE/'tests' and sandbox.name.startswith(('test-fx-','test-prev-'))
    original=[t.HASHES[0],t.HASHES[4]]
    assert hashes(src)==original
    game=sandbox/'Chronicon'
    pair=[game/'Chronicon.exe',game/'data.win']
    backup=game/'ChroniconModBackup-27687625'
    backups=[backup/(p.name+'.original') for p in pair]
    if not game.exists():
        game.mkdir()
        backup.mkdir()
        for f,d,b in zip(src,pair,backups):
            shutil.copyfile(f,d)
            shutil.copyfile(f,b)
    assert all(p.resolve()==p for p in [game,backup,*pair,*backups])
    assert hashes(pair)==hashes(backups)==original
    before=stamp(backups)
    previous_both,previous_fx,template=prior_hashes(previous)
    with patch.object(v,'HERE',Path(previous)):
        atlas=v.reconstruct('atlas',src[1].read_bytes(),t.HASHES[5])
        exe=src[0].read_bytes()
        both=v.reconstruct('both',exe,previous_both)
        fx=v.reconstruct('fx3',exe,template)
    marker=b'CHRVFX12\x64\x64\xaa\x55'
    checks=[(3,100,100),(67,50,25)]
    if len(previous_fx)>=96:
        checks.extend([(91,10,10),(87,10,25),(75,10,100),(95,100,10)])
    templates={3:fx}
    basics={3:both}
    if len(previous_fx)==196:
        rc5=manifest('Rc123R5Catalog')
        with patch.object(v,'HERE',Path(previous)):
            basics[1]=v.reconstruct('motion',exe,rc5[1])
            basics[2]=v.reconstruct('ui',exe,rc5[2])
            templates[0]=v.reconstruct('fx0',exe,'366b11d8d545600d1e38def6c18ecbf104c1c9612e83366f843aab9b8bd0ee8e')
            templates[1]=v.reconstruct('fx1',exe,'9af8dd05366dbfecf7179a3a108d21c85b96ff092d043c601c409d22b1bd0e46')
            templates[2]=v.reconstruct('fx2',exe,'a1c66f5ef3a3cf5c734b39cc3158820ff18e354def0328f9503a8bf1c55a3029')
        checks.extend([(1,100,100),(2,100,100),(85,10,25),(181,10,25),(182,10,25),
                       (183,10,25),(204,100,100),(205,100,100),(206,100,100),(207,100,100)])
    assert all(buf.count(marker)==1 for buf in templates.values())
    positions={k:buf.index(marker)+8 for k,buf in templates.items()}
    for mode,player,summon in checks:
        basic=mode&3
        kind=['original','motion','ui','both'][basic]
        if mode<4:
            binary,current,args=basics[mode],t.HASHES[mode],['--'+kind]
        else:
            # Reuse the template instead of keeping one executable in RAM per setting.
            fx,pos=templates[basic],positions[basic]
            fx[pos:pos+3]=bytes([player,summon,0xab if mode>=108 else 0xaa])
            assert v.digest(fx)==previous_fx[mode-12]
            binary,current,args=fx,FX[mode-12],['--fx',kind,str(player),str(summon)]
            if mode>=108:args.append('--ground-light')
        writes=zip(pair,(binary,atlas)) if basic&2 else [(pair[0],binary)]
        for dest,content in writes:
            seed=dest.with_suffix('.seed')
            with seed.open('xb') as out:out.write(content)
            seed.replace(dest)
        data_stamp=stamp(pair[1:])
        unchanged=v.digest(binary)==current
        if len(previous_fx)==196:assert unchanged==((basic&2)==0)
        exe_stamp=stamp(pair[:1])
        cli(t.APP,game,mode if unchanged else 256+mode,'--check')
        cli(app,game,mode,*args)
        assert hashes(pair)==[current,t.HASHES[4+(basic>>1)]] and stamp(pair[1:])==data_stamp
        if unchanged:assert stamp(pair[:1])==exe_stamp
        cli(t.APP,game,mode,'--check')
        cli(app,game,0,'--restore')
        assert hashes(pair)==hashes(backups)==original and stamp(backups)==before
        assert not list(game.rglob('.chronicon-*.tmp'))
        print('PASS prior release upgrade',mode,'and restore. Original backup preserved.',flush=True)

def test_10(src,old):
    assert t.sha(old)=='bf09e591f73e70738a2f9d6754bacb62403c81259a146d1c49d6270b4ce93229'
    assert hashes(src)==[t.HASHES[0],t.HASHES[4]]
    for i,action in enumerate(('motion','ui','both'),1):
        with tempfile.TemporaryDirectory(dir=t.HERE/'tests') as folder:
            game=Path(folder)
            pair=[game/'Chronicon.exe',game/'data.win']
            for f,d in zip(src,pair):shutil.copyfile(f,d)
            backups=[game/'ChroniconModBackup-27687625'/(p.name+'.original') for p in pair]
            with patch.object(t,'APP',old):t.run(game,action,i)
            before=stamp(backups)
            t.run(game,'check',i+4)
            t.run(game,action,i)
            assert hashes(pair)==[t.HASHES[i],t.HASHES[4+(i>>1)]]
            t.run(game,'restore',0)
            assert hashes(pair)==hashes(src)==hashes(backups) and stamp(backups)==before
            print('PASS 1.0 upgrade', action,'and pristine restore. Backup preserved.', flush=True)

if __name__=='__main__':
    if len(sys.argv)!=4:raise SystemExit(__doc__)
    src=[Path(s).resolve() for s in sys.argv[1:3]]
    old=Path(sys.argv[3]).resolve()
    if old.is_dir():
        with tempfile.TemporaryDirectory(prefix='test-prev-',dir=t.HERE/'tests') as folder:
            test_previous(Path(folder),src,t.APP,old)
    else:test_10(src,old)
