"""Independently reconstruct all resources in memory. No game startup or disk patching."""
import argparse,gzip,hashlib,io,re,struct
from pathlib import Path
HERE=Path(__file__).resolve().parent
CATALOG=re.findall('[0-9a-f]{64}',(HERE/'installer/Catalog.cs').read_text('ascii'))
BASE='f8d4984c676d8ecf1e5469749d243de73d699325751e1ed28dbc82bf495472c0'
def digest(buf):return hashlib.sha256(buf).hexdigest()
def reconstruct(name,original,expected):
    packet=(HERE/'pieces'/(name+'.gz')).read_bytes()
    f=io.BytesIO(gzip.decompress(packet))
    sig,before,after,n=struct.unpack('<IIII',f.read(16))
    assert sig==0x314d4843 and before==len(original) and after<=256000000 and n<=65536
    target=bytearray()
    counts=[0]*3
    for i in range(n):
        kind,pos,size=struct.unpack('<III',f.read(12))
        assert 0<size<=after-len(target) and kind in (0,1,2)
        counts[kind]+=size
        if kind!=2:
            block=original[pos:pos+size]
            assert len(block)==size
        if kind==2:block=f.read(size)
        if kind==1:
            change=f.read(size)
            assert len(change)==size
            block=bytes((a+b)&255 for a,b in zip(block,change))
        assert len(block)==size
        target.extend(block)
    assert not f.read(1) and len(target)==after
    if callable(expected):expected(target)
    else:assert digest(target)==expected
    if name=='atlas':
        assert target[2573404:3513432]==original[2280780:3220808]
        assert target[3514112:62493408]==original[3221376:62200672]
        assert target[67598924:]==original[62203820:]
    print('PASS',name,'copy, difference, added bytes',counts,digest(target))
    return target
def verify_fx(exe):
    # Reconstruct from the shipped deltas alone. Check the exact positions
    # and resulting hashes an end user gets, independent of make_fx.py.
    source=(HERE/'installer/FxCatalog.cs').read_text('ascii')
    positions=list(map(int,re.search(r'Position = \{([0-9, ]+)\}',source)[1].split(',')))
    hashes=re.findall('[0-9a-f]{64}',source)
    assert len(positions)==4 and len(hashes)==len(set(hashes))==196
    levels=(100,75,50,25,10)
    def check(built):
        sig=b'CHRVFX12\x64\x64\xaa\x55'
        assert built.count(sig)==1 and pos==built.index(sig)+8 and pos>len(exe)
        for i in range(49):
            pair=(i%24)+1 if i!=48 else 0
            player=4 if 16<=pair<21 else pair-21 if pair>=21 else pair%4
            summon=4 if pair>=21 else pair-16 if pair>=16 else pair//4
            built[pos:pos+3]=bytes((levels[player],levels[summon],0xab if i>=24 else 0xaa))
            assert digest(built)==hashes[i*4+basic],(basic,i)
        built[pos:pos+3]=sig[8:11]
    for basic,pos in enumerate(positions):
        reconstruct('fx'+str(basic),exe,check)
    print('PASS 196 FX variants across all four deltas, ground glow off and on')
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('clean_exe',type=Path)
    p.add_argument('clean_data',type=Path)
    p.add_argument('--write-ui-base',action='store_true',help='Create a developer-only intermediate in this directory, never overwrite')
    p.add_argument('--write-ui-data',action='store_true',help='Create a verified local atlas for make_patch.py, never overwrite')
    p.add_argument('--fx',action='store_true',help='Verify all 196 RC5 FX variants from their deltas')
    args=p.parse_args()
    assert len(CATALOG)==6
    exe=args.clean_exe.read_bytes()
    assert digest(exe)==CATALOG[0], 'Unsupported executable'
    for k,name in enumerate(['motion','ui','both'],1):
        reconstruct(name,exe,CATALOG[k])
    if args.fx:verify_fx(exe)
    u=reconstruct('ui-base',exe,BASE)
    del exe
    data=args.clean_data.read_bytes()
    assert digest(data)==CATALOG[4],'Unsupported data.win'
    atlas=reconstruct('atlas',data,CATALOG[5])
    if args.write_ui_data:
        with (HERE/'ui-atlas.bin').open('xb') as f:f.write(atlas)
    if args.write_ui_base:
        with (HERE/'ui-intermediate.bin').open('xb') as f:f.write(u)
if __name__=='__main__':
    if not __debug__:raise RuntimeError('Enable assertions')
    main()
