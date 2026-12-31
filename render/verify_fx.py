"""Run the four linked Windows x64 adapters in an isolated CPU emulator.
Fake CInstances, a real native property getter, and no native game process.
Stop at each graphics submission before the graphics routine can run."""
from pathlib import Path
import hashlib,struct,json,sys,re
here=Path(__file__).resolve().parent
from unicorn import Uc,UC_ARCH_X86,UC_MODE_64
from unicorn.x86_const import *
import pefile
from fx_sites import EXTENDED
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
    raw[pos:pos+2]=bytes([50,25])
    assert hashlib.sha256(raw).hexdigest()==catalog[52+basic]
    pe=pefile.PE(data=bytes(raw),fast_load=True)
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
    def start(fn,end,*regs,which=sp):
        for reg,value in zip(R,regs):m.reg_write(reg,value)
        m.reg_write(UC_X86_REG_RSP,which)
        ptr(which,0x150000)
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
    shot(331,17,100000,12,.25);light(0xbfbfbf)
    shot(331,21,100000,12,.5);light(0xffffff)
    shot(331,17,100002,12,.5);light(0xffffff)
    shot(331,17,100001,12,.125);light(0x9f9f9f)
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
    print('PASS relocated x64 FX',basic,len(EXTENDED),'sprite sites, barrel, body, ownership, lamp, flash and hostile paths')
for basic in range(4):test(basic)
