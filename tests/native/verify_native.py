"""Use the stock x64 runner's in-memory particle generation paths.
All registry, type, emitter and particle arena objects are synthetic.
No game is launched and no settings or saves are touched."""
import struct,hashlib
from pathlib import Path
from unicorn import Uc,UC_ARCH_X86,UC_MODE_64,UC_HOOK_MEM_INVALID
from unicorn.x86_const import *
import pefile
import argparse, json, re, sys
if not __debug__:raise SystemExit('Run with assertions enabled')
cli=argparse.ArgumentParser(description=__doc__)
cli.add_argument('original',type=Path,help='Clean Steam 27687625 Chronicon executable')
cli.add_argument('render',type=Path,help='Built DevKit render directory')
cli.add_argument('--strict',action='store_true',help='Exercise numeric colour inputs with nonzero flags')
args=cli.parse_args()
render=args.render.resolve()
root=render.parent
sys.path.insert(0,str(render))
from particle_sites import TRAILS
PAIRS=[(p,s) for p in [100,75,50,25,10] for s in [100,75,50,25,10] if p!=100 or s!=100]
GAME=args.original
def loadorig():
    d=GAME.read_bytes()
    assert hashlib.sha256(d).hexdigest()=='3ce417f8c2d1a254f8b6bf4636d8143a4b3dc2a9e96e7f8e2a41ea2a343a1e57'
    pe=pefile.PE(data=d,fast_load=True)
    B=pe.OPTIONAL_HEADER.ImageBase
    m=Uc(UC_ARCH_X86,UC_MODE_64)
    m.mem_map(B,pe.OPTIONAL_HEADER.SizeOfImage)
    for s in pe.sections:m.mem_write(B+s.VirtualAddress,s.get_data())
    return m,B
class Native:
    def __init__(self,m,B):
        self.m=m;self.B=B
        self.pool=0x7300000;self.slots=0x7100000;self.sys=0x7101000;self.emitter=0x7102000
        self.type=0x7103000;self.countaddr=self.emitter+0x10
        self.rng=B+0x3dc7fd8
        self.sp=0x70f0ff8
        self.argv=0x7104000
        self.max=2048
        m.mem_map(0x7000000,0x400000)
        def put(ad,fmt,*vals):m.mem_write(ad,struct.pack('<'+fmt,*vals))
        self.put=put
        put(B+0x3906ef0+0x30,'QQ',self.slots,1)
        put(self.slots,'Q',self.sys)
        put(self.sys+0x10,'QI',self.slots+0x10,1)
        put(self.slots+0x10,'Q',self.emitter)
        put(self.emitter,'I4xQIB',self.max,self.slots+0x10000,0,1)
        put(self.emitter+0x20,'B',1)
        put(self.slots+0x10000,'Q'*self.max,*(self.pool+i*0x80 for i in range(self.max)))
        put(B+0x3dc8638,'I',1)
        put(B+0x3dc8748,'Q',self.slots+0x20)
        put(self.slots+0x20,'Q',self.type)
        put(self.type+0x10,'ffff',1,2,1,2)
        put(self.type+0x38,'ii',8,20)
        put(self.type+0x50,'ff',3,5)
        put(self.type+0x60,'ff',0,360)
        put(self.type+0x78,'ff',0,360)
        put(self.type+0x8c,'II',0,0xffffff)
        put(self.type+0xa8,'fff',1.,1.,0.)
        put(self.rng,'I4x16I',0,*[0x9e3779b9*(i+1)&0xffffffff for i in range(16)])
    def get(self,a,fmt='I'):
        return struct.unpack('<'+fmt,self.m.mem_read(a,struct.calcsize('<'+fmt)))[0]
    def count(self):return self.get(self.countaddr)
def template(basic):
    meta=json.loads((render/f'mapFx{basic}.json').read_text())
    raw=bytearray((render/f'ChroniconFx{basic}.exe').read_bytes())
    assert hashlib.sha256(raw).hexdigest()==meta['hash']
    pos=raw.index(b'CHRVFX12')+8
    cat=re.findall('[0-9a-f]{64}',(root/'installer/FxCatalog.cs').read_text())
    assert raw.count(b"CHRVFX12")==1
    for player,summon in PAIRS:
        raw[pos:pos+2]=bytes([player,summon])
        assert cat.index(hashlib.sha256(raw).hexdigest())%4==basic
    pe=pefile.PE(data=bytes(raw),fast_load=True)
    B=pe.OPTIONAL_HEADER.ImageBase
    m=Uc(UC_ARCH_X86,UC_MODE_64)
    m.mem_map(B,pe.OPTIONAL_HEADER.SizeOfImage)
    for s in pe.sections:m.mem_write(B+s.VirtualAddress,s.get_data())
    m.mem_write(B+meta['symbols']['imageBase'],struct.pack('<Q',B))
    return m,B,B+meta['symbols']['fxLevels']+8
def runtime(m,B,a):
    put=a.put
    # Set simulated TEB for the runner's _chkstk.
    m.reg_write(UC_X86_REG_GS_BASE,0x7106000)
    put(0x7106010,'Q',0x100000)
    put(B+0x3dc7f40,'Q',0x7107000)
    for r,i,target in [(0x3a12ec8,81,0x2acd2b0),(0x3a18f98,82,0x2acd2b0),(0x3a1d5b8,83,0x2acd1d0)]:
        put(B+r,'I',i)
        put(0x7107000+i*24+8,'Q',B+target)

    for key,idx,callee in [(0x3a17388,11,0x2ace440),(0x3a17428,12,0x2ace900),
                           (0x3a173c8,13,0x2ace4c0),(0x3a173e8,14,0x2ace290)]:
        put(B+key,'I',idx)
        put(0x7107000+idx*24+8,'Q',B+callee)

# Sample inputs preserve the requested count at each selected site.
# The source of a player-only proc may be the already marked target.
RINGS=[
    ('judgment',0x18c12ce,[0,0,750,600,16,True,60,55295]),
    ('expulsion',0x1636866,[0,0,750,600,16,True,48,0xffffff]),
    ('expulsion_self',0x1636d15,[0,0,713,659,16,True,48,0x428df5]),
    ('holy_nova',0x24fd201,[0,0,750,600,30,True,6,20])]
def scale(c,pct):
    return sum(((((c>>b)&255)*pct+50)//100)<<b for b in (0,8,16))

def run(basic,ref=None):
    if basic is None:
        m,B=loadorig()
    else:
        m,B,levels=template(basic)
    a=Native(m,B)
    runtime(m,B,a)
    put=a.put
    m.mem_map(0x100000,0x100000)
    for n,r in enumerate([0x3a1cf48,0x3a1d138,0x3a1ce58,0x3a1ceb8]):put(B+r,'I',71+n)
    def ptr(addr,x):put(addr,'Q',x)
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
    actor(0,699);actor(1,674);actor(2,682);s=actor(3,331)
    def bad(m,access,address,size,value,user):
        print('bad',hex(address),hex(m.reg_read(UC_X86_REG_RIP)-B))
        return False
    m.hook_add(UC_HOOK_MEM_INVALID,bad)
    def fire(r,k,c,api,tar,owner,pct,n=1):
        sp=a.sp;t=a.argv;v=t+0x100
        put(s+0xb8,'I',k);prop(s,1,tar);prop(s,0,owner,True)
        argc=5 if c else 6
        color=c or 0x00d7ff
        put(a.type+0x90,'I',color if c else 0xffffff)
        before=bytes(m.mem_read(a.type,0x100))
        for i,val in enumerate([0,123.5,456.25,0]+([color] if argc==6 else [])+[n]):
            ptr(t+8*i,v+i*16)
            flags=0xcccccccc if args.strict and argc==6 and i==4 else 0
            put(v+i*16,'dII',float(val),flags,0)
        for i,kind in [(0,4),(3,16)]:put(v+i*16,'QII',(0x4000000|kind)<<32,0,15)
        out=0x7105000
        put(sp+40,'QQ',a.get(B+api),t)
        for reg,val in zip([UC_X86_REG_RSP,UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9],[sp+8,s,0,out,argc]):m.reg_write(reg,val)
        old=a.count()
        m.emu_start(B+r,B+r+5,count=800000)
        assert m.reg_read(UC_X86_REG_RIP)==B+r+5
        assert m.reg_read(UC_X86_REG_RSP)==sp+8
        assert m.reg_read(UC_X86_REG_RAX)==out
        assert a.count()==old+n
        assert before==bytes(m.mem_read(a.type,0x100))
        want=sum(((((color>>b)&255)*pct+50)//100)<<b for b in (0,8,16))
        for j in range(old,old+n):
            p=a.pool+j*0x80
            assert a.get(p,'B')==1 and a.get(p+0x10,'f')==123.5 and a.get(p+0x14,'f')==456.25
            assert a.get(p+0x2c)==0 and a.get(p+0x30)==want and a.get(p+0x48)==want,(hex(r),hex(want),hex(a.get(p+0x48)))

    def burst(entry,tar,owner,pct):
        name,r,vals=entry
        put(s+0xb8,'I',1134);prop(s,1,tar);prop(s,0,owner,True)
        actor=s if name=='holy_nova' else 0x112000
        sp=a.sp;t=a.argv;v=t+0x100
        for i,val in enumerate(vals):
            ptr(t+8*i,v+i*16)
            flags=0xcccccccc if args.strict and i==7 and name!='holy_nova' else 0
            put(v+i*16,'dII',float(val),flags,13 if isinstance(val,bool) else 0)
        out=0x7105000
        put(out,'dII',0.,0,5)
        put(sp+40,'Q',t)
        for reg,val in zip([UC_X86_REG_RSP,UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9],[sp+8,actor,0x120000,out,len(vals)]):m.reg_write(reg,val)
        old=a.count()
        m.emu_start(B+r,B+r+5,count=1000000)
        assert m.reg_read(UC_X86_REG_RIP)==B+r+5
        assert m.reg_read(UC_X86_REG_RSP)==sp+8 and m.reg_read(UC_X86_REG_RAX)==out
        assert a.count()==old+vals[4]
        want=scale(0xffffff if name=='holy_nova' else vals[-1],pct)
        for j in range(old,a.count()):
            p=a.pool+j*0x80
            assert a.get(p,'B')==1
            assert a.get(p+0x2c)==0 and a.get(p+0x30)==want and a.get(p+0x48)==want,(name,hex(want),hex(a.get(p+0x48)))
        return want
    # Reuse a single emitter and the same memory arena in all groups.
    state=bytes(m.mem_read(a.rng,72))
    baseline_type=bytes(m.mem_read(a.type,256))
    for user,summon in ([(100,100)] if basic is None else PAIRS):
        m.mem_write(a.rng,state)
        m.mem_write(a.type,baseline_type)
        put(a.countaddr,'I',0)
        if basic is not None:put(levels,'BB',user,summon)
        colours=[burst(entry,17,100000,user) for entry in RINGS]
        for tar,owner,pct in [(21,100002,100),(17,100002,100),(17,123456,100),(17,100001,summon)]:
            colours.append(burst(RINGS[-1],tar,owner,pct))
        assert a.count()==198
        ringtype=bytes(m.mem_read(a.type,256))
        m.mem_write(a.type,baseline_type)
        for r,k,c,api in TRAILS:
            for tar,owner,pct in [(17,100000,summon if k in (270,936,1156,1180,1182) else user),(21,100002,100),(17,100001,summon),(17,123456,100)]:
                fire(r,k,c,api,tar,owner,pct)
        for _ in range(16):
            for k in [1138,221,1182]:
                entry=next(x for x in TRAILS if x[1]==k)
                fire(*entry,17,100000,summon if k==1182 else user,4)
                fire(*entry,21,100002,100,4)
        snapshots=[bytes(m.mem_read(a.pool+j*0x80,100)) for j in range(a.count())]
        unchanged=[s[:0x30]+s[0x34:0x48]+s[0x4c:] for s in snapshots]

        assert a.count()==914 and len(TRAILS)==83
        sig=(bytes(m.mem_read(a.rng,72)),ringtype,unchanged)
        if ref is None:ref=sig
        else:assert sig==ref,'Expected unchanged RNG, type and non-colour fields'
        print('PASS',basic if basic is not None else 'stock',user,summon,'count',a.count(),
              'ring colours',*[hex(c) for c in colours])
    return ref
if __name__=='__main__':
    baseline=run(None)
    for i in range(4):run(i,baseline)
    print('PASS stock=914, patched=87744, 4 rings, 83 direct calls, 16 repeated bursts, RNG and 92 non-colour bytes per particle')
