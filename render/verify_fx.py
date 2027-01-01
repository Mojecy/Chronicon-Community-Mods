"""Run the linked Windows x64 adapters in an isolated CPU emulator.
Fake CInstances, a real native property getter, and no native game process.
Stop at each graphics submission before the graphics routine can run."""
from pathlib import Path
import hashlib,struct,json,sys,re
here=Path(__file__).resolve().parent
from unicorn import Uc,UC_ARCH_X86,UC_MODE_64
from unicorn.x86_const import *
import pefile
from fx_sites import EXTENDED
from particle_sites import sites,TARGETS,PLAYER
from protected_fx import PROTECTED,verify_protected
from fx5_sites import CALLS5 as v5_sites,STEP5
if not __debug__:raise RuntimeError('Assertions required')
catalog=re.findall('[0-9a-f]{64}',(here.parent/'installer/FxCatalog.cs').read_text())
B=0x190000000
R=[UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9]
sp=0x210ff8
def test(basic):
    meta=json.loads((here/f'mapFx{basic}.json').read_text())
    raw=bytearray((here/f'ChroniconFx{basic}.exe').read_bytes())
    assert hashlib.sha256(raw).hexdigest()==meta['hash']
    pos=raw.index(b'CHRVFX12')+8
    pairs=[(p,s) for s in (100,75,50,25) for p in (100,75,50,25) if (p,s)!=(100,100)]
    pairs+=[(10,s) for s in (100,75,50,25,10)]+[(p,10) for p in (100,75,50,25)]
    assert len(set(pairs))==24 and len(set(catalog))==196
    for j,pair in enumerate(pairs+pairs+[(100,100)]):
        raw[pos:pos+3]=bytes((*pair,0xaa if j<24 else 0xab))
        assert hashlib.sha256(raw).hexdigest()==catalog[4*j+basic]
    raw[pos:pos+3]=bytes([50,25,0xaa])
    pe=pefile.PE(data=bytes(raw),fast_load=True)
    verify_protected(pe,meta)
    # For the FX-only build prove that every difference in original code
    # lies at one of the named rendering or particle calls.
    if not basic:
        allowed=set(v5_sites)|set(EXTENDED)|{r for r,*_ in sites()}|{0x28fd565,0x8df4e9,0x10149ee,0x1013ffb,0x2a8530d}
        text=next(s for s in pe.sections if s.Name.rstrip(b'\x00')==b'.text')
        changes=[(off,size) for off,size in meta['edits'] if text.PointerToRawData<=off<text.PointerToRawData+text.SizeOfRawData]
        assert all(size==5 for off,size in changes)
        assert {pe.get_rva_from_offset(off) for off,size in changes}==allowed
    m=Uc(UC_ARCH_X86,UC_MODE_64)
    m.mem_map(B,pe.OPTIONAL_HEADER.SizeOfImage)
    m.mem_map(0x100000,0x200000)
    for s in pe.sections:m.mem_write(B+s.VirtualAddress,s.get_data())
    def put(addr,fmt,*vals):m.mem_write(addr,struct.pack('<'+fmt,*vals))
    def read(addr,fmt):return struct.unpack('<'+fmt,m.mem_read(addr,struct.calcsize('<'+fmt)))[0]
    def ptr(addr,x):put(addr,'Q',x)
    va=lambda name:B+meta['symbols'][name]
    ptr(va('imageBase'),B)
    assert read(va('fxLevels')+8,'H')==0x1932
    def dest(r):
        assert read(B+r,'B')==232
        return B+r+5+read(B+r+1,'i')
    assert all(dest(r)==va('fxSprite') for r in EXTENDED)
    assert dest(0x2a8530d)==va('fxRainScene')
    assert read(B+0x3a64408,'Q')==pe.OPTIONAL_HEADER.ImageBase+meta['symbols']['fxRainDraw']
    assert read(B+STEP5,'Q')==pe.OPTIONAL_HEADER.ImageBase+meta['symbols']['v5BeginStep']
    assert dest(0x28fd565)==va('fxSelf') and dest(0x8df4e9)==va('fxExplosion')
    for r in (0x10149ee,0x1013ffb):assert dest(r)==va('fxLamp')
    for r in (0x101362b,0x1012c5a):
        assert dest(r)==(va('sampleLamp') if basic&1 else B+0x28c0600)
    for r in (33076381,36798061,37843378,37856370,39340317):
        assert dest(r)==B+0x28fd650
    for n,r in enumerate([0x3a1cf48,0x3a1d138,0x3a1ce58,0x3a1ceb8]):put(B+r,'I',71+n)
    ptr(B+0x38fe228,0x130000);put(B+0x38fe230,'I',15)
    def prop(p,n,num,instance=False):
        off=p+0x700+n*16
        put(off,'QII',(0x0400000100000000 if instance else 0x0100000000000000)|num,0,15)
        put(p+0x500+((72+n)&15)*16,'QII',off,0,72+n)
    def actor(j,kind):
        p=0x110000+0x1000*j
        ptr(p+8,p+0x400);put(p+0x74,'I',1)
        put(p+0xb4,'II',100000+j,kind)
        put(p+0x400,'III4xQ',16,4,15,p+0x500)
        ptr(0x130000+16*j,p+0x900);put(p+0x910,'I4xQ',100000+j,p)
        prop(p,0,100000,True);prop(p,1,17);prop(p,2,21);prop(p,3,17)
        return p
    actor(0,699);actor(1,674);actor(2,682);s=actor(3,331);e=actor(4,491)
    def start(fn,end,*regs,which=sp,ret=0x150000):
        for reg,value in zip(R,regs):m.reg_write(reg,value)
        m.reg_write(UC_X86_REG_RSP,which)
        ptr(which,ret)
        m.emu_start(fn,end,count=30000)
        assert m.reg_read(UC_X86_REG_RIP)==end
        z=m.reg_read(UC_X86_REG_RSP)
        assert z%16==8
        return z
    def shot(k,tar,owner,sprite,alpha):
        put(s+0xb8,'I',k);prop(s,1,tar);prop(s,0,owner,True)
        put(sp+40,'f4xf4xf4xf4xI4xf',3.,1.,1.,0.,0xffffff,.5)
        z=start(dest(EXTENDED[0]),B+0x28fd650,s,sprite)
        assert m.reg_read(R[0])==s and m.reg_read(R[1])&0xffffffff==sprite
        assert read(z+80,'f')==alpha,(k,read(z+80,'f'),alpha)
    def light(c):
        t=0x140000
        for i in range(6):ptr(t+8*i,t+0x100+i*16)
        put(t+0x130,'dII',16777215.,0,0)
        put(sp+40,'QQ',83,t)
        z=start(dest(0x10149ee),B+0x28c0600,s,0,0x131000,6)
        a=read(z+48,'Q')
        assert read(read(a+24,'Q'),'d')==c and read(t+0x130,'d')==16777215.
        for i in [0,1,2,4,5]:assert read(a+8*i,'Q')==read(t+8*i,'Q')
    shot(331,17,100000,12,.25);light(0x999999)
    shot(331,21,100000,12,.5);light(0xffffff)
    shot(331,17,100002,12,.5);light(0xffffff)
    shot(331,17,100001,12,.125);light(0x666666)
    shot(331,17,123456,12,.5)
    shot(822,17,100000,12,.5)
    for j,frm in [(1039,514),(1040,517),(1181,1566),(924,1563),(260,1574)]:
        shot(j,17,100000,frm,.125);shot(j,17,100000,frm+4,.5);shot(j,21,100000,frm,.5)
    for j in (1180,1182,1241,1277):shot(j,17,100000,123,.125)
    # Stub 'with' to return exactly the requested instance. Check the
    # resulting cached flash and then invalidate it with a hostile event.
    for target,want in [(17,.125),(21,.5)]:
        prop(s,1,target)
        ptr(0x131008,s)
        z=start(dest(0x8df4e9),B+0x28c0dd0,0x132000,0x131008,0x131010,e)
        ptr(0x131008,e);ptr(0x131010,s)
        m.reg_write(UC_X86_REG_RAX,1);m.reg_write(UC_X86_REG_RSP,z+8)
        m.emu_start(read(z,'Q'),0x150000,count=1000)
        assert m.reg_read(UC_X86_REG_RIP)==0x150000 and m.reg_read(UC_X86_REG_RAX)==1
        ptr(B+0x3ab5448,e)
        put(sp+72,'f',.5)
        z=start(dest(0x28fd565),B+0x29870b0,0x140000)
        assert read(z+72,'f')==want
    for r,i in [(0x3a12ec8,81),(0x3a18f98,82),(0x3a1d5b8,83)]:put(B+r,'I',i)
    def emit(site,obj,tar,owner,pct,*,wrong_pc=False,invalid=False,wrong_fn=False):
        r,kind,w,old,count,base,api=site
        assert dest(r)==va(w)
        put(s+0xb8,'I',obj);prop(s,1,tar);prop(s,0,owner,True)
        t=0x141000
        for i in range(9):
            ptr(t+8*i,t+256+i*16)
            put(t+256+i*16,'dII',float(i+1),0,0)
        trail=bool(api)
        arg=4 if trail else count-1
        c=base or (55295 if r==0x18c12ce else 0x30effe)
        if not base and w!='fxNova':put(t+256+arg*16,'dII',float(c),0xcccccccc,5 if invalid else 0)
        fn=1000 if wrong_fn else read(B+api,'I') if trail else None
        if trail:put(sp+40,'QQ',fn,t)
        else:ptr(sp+40,t)
        before=m.mem_read(t,400)
        nxt=0x28c0600 if trail else TARGETS['fxGameColour' if w=='fxNova' and pct<100 else old]
        z=start(va(w),B+nxt,s,0x132000,0x131000,count,ret=B+r+5+wrong_pc)
        assert m.mem_read(t,400)==before and [m.reg_read(i) for i in R[:3]]==[s,0x132000,0x131000]
        a=read(z+(48 if trail else 40),'Q')
        expanded=pct<100 and (base!=0 or w=='fxNova')
        assert m.reg_read(R[3])&0xffffffff==count+expanded,(r,w)
        if trail:assert read(z+40,'I')==(82 if expanded else fn)
        if pct==100:
            assert a==t,(hex(r),obj,owner,tar)
            return
        if w=='fxNova':arg=8;c=0xffffff
        col=read(a+8*arg,'Q')
        assert read(col+8,'Q')==0
        expected=sum(((((c>>b)&255)*pct+50)//100)<<b for b in (0,8,16))
        assert read(col,'d')==expected,(hex(r),read(col,'d'),expected)
        for i in range(count+expanded):
            if i!=arg:assert read(a+i*8,'Q')==read(t+8*(i-(expanded and i>arg)),'Q')
    all_sites=list(sites())
    for player,summon in [(10,25),(100,10),(10,100),(75,50),(25,75),(100,100)]:
        put(va('fxLevels')+8,'BB',player,summon)
        for site in all_sites:
            r,k,w,old,count,base,api=site
            if not k:
                assert r in PLAYER
                emit(site,699,17,100000,player)
            else:
                emit(site,k,17,100000,summon if k in (270,936,1156,1180,1182) else player)
                emit(site,k,17,100001,summon)
                for target,source in [(21,100000),(0,100000),(17,100002),(17,123456)]:
                    emit(site,k,target,source,100)
                emit(site,981,17,100000,100)
            if player==10:
                emit(site,k or 699,17,100000,100,wrong_pc=True)
                if w not in ('fxNova',) and not base:emit(site,k or 699,17,100000,100,invalid=True)
                if api:emit(site,k,17,100000,100,wrong_fn=True)
    put(va('fxLevels')+8,'BB',10,100)
    # Interleave successive gold rings, hammer streaks, enemy rings of
    # identical class and drone emissions. No shared colour may leak.
    group={x[0]:x for x in all_sites}
    for _ in range(16):
        emit(group[0x18c12ce],682,21,100002,10) # player power, marked enemy as self
        emit(group[0x1f113ed],221,17,100000,10)
        emit(group[0x24fd201],1134,21,100002,100)
        emit(group[0x2585c33],1182,17,100000,100)
    for k in (218,221,1126,1134,1138):
        shot(k,17,100000,12,struct.unpack('f',struct.pack('f',.05))[0]);light(0x474747)
        shot(k,21,100000,12,.5);light(0xffffff)
        shot(k,17,123456,12,.5);light(0xffffff)
    for name in ['templar5','density5','ground5']:
        path=here.parent/'tests'/(name+'.py')
        exec(compile(path.read_text(encoding='utf-8'),str(path),'exec'),dict(globals(),**locals()))
    print('PASS relocated x64 FX',basic,len(EXTENDED),'sprite sites,',len(all_sites),'emissions,',
          len(PROTECTED),'protected ranges (1 exact adapter), 49 hashes, lamp, ownership and hostile paths')
for basic in range(4):test(basic)
