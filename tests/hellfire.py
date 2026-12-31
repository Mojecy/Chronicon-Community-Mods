"""Offline x64 checks for the 27687625 hellfire adapter. Supply stock EXE and a built render folder.
No game process is launched. The synthetic scene counts forwarded sprite and flash requests,
not GPU time/FPS. Tests trigger the actual runner emitter, but never submit graphics to a GPU.
"""
import argparse, hashlib, importlib.util, json, struct, sys
from pathlib import Path
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_64, UC_HOOK_CODE
from unicorn.x86_const import *
if not __debug__: raise SystemExit('Please enable Python assertions.')
p=argparse.ArgumentParser()
p.add_argument('original',type=Path)
p.add_argument('render',type=Path)
p.add_argument('--rc3',action='store_true',help='Expect bug: stock brightness in all channels.')
p.add_argument('--builds',default='0,1,2,3')
args=p.parse_args()
render=args.render.resolve()
sys.path.insert(0,str(render))
from protected_fx import PROTECTED
spec=importlib.util.spec_from_file_location('native',render.parent/'tests/native/verify_native.py')
native=importlib.util.module_from_spec(spec)
sys.argv=[sys.argv[0],str(args.original),str(render),'--strict']
spec.loader.exec_module(native)
raw=args.original.read_bytes()
assert hashlib.sha256(raw).hexdigest()=='3ce417f8c2d1a254f8b6bf4636d8143a4b3dc2a9e96e7f8e2a41ea2a343a1e57'
stock=pefile.PE(data=raw,fast_load=True)
DRAW=0x1f0aa20
EVENT=0x3a64408
SCENE=0x2a8530d
SPRITE=0x1f0ae10
TRAIL=0x1f09e19
CALL=[UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9]
def check(idx):
    image=(render/f'ChroniconFx{idx}.exe').read_bytes()
    meta=json.loads((render/f'mapFx{idx}.json').read_text())
    assert hashlib.sha256(image).hexdigest()==meta['hash']
    pe=pefile.PE(data=image,fast_load=True)
    for r,n,h,name in PROTECTED:
        assert hashlib.sha256(pe.get_data(r,n)).hexdigest()==h,name
    # The Step event contains the damage call, slow and breakable checks.
    # Exclude only the exact 5-byte visual dispatch and the sprite draw.
    for r,n in ((0x1f08c30,0x4c5),(0x1f09100,0x1914),(0x1f0aa20,0x5fc),(0x24ead00,0x69c),(0x24eb3a0,0x64),(0x24eb410,0x843),(0x24ebc60,0x6a),(0x24ebcd0,0x1032)):
        orig=stock.get_data(r,n)
        out=bytearray(pe.get_data(r,n))
        for addr in (SPRITE,TRAIL):
            if r<=addr<r+n:
                assert out[addr-r]==0xe8
                out[addr-r:addr-r+5]=orig[addr-r:addr-r+5]
        assert orig==out,hex(r)
    B=0x190000000
    m=Uc(UC_ARCH_X86,UC_MODE_64)
    m.mem_map(B,pe.OPTIONAL_HEADER.SizeOfImage)
    for seg in pe.sections:m.mem_write(B+seg.VirtualAddress,seg.get_data())
    a=native.Native(m,B)
    native.runtime(m,B,a)
    put=a.put;read=a.get;sp=0x210ff8
    m.mem_map(0x100000,0x200000)
    def ptr(addr,v):put(addr,'Q',v)
    def va(sym):return B+meta['symbols'][sym]
    ptr(va('imageBase'),B)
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
    player=actor(0,699);pet=actor(1,674);foe=actor(2,682);s=actor(3,218);flash=actor(4,491)
    draw=read(B+EVENT,'Q')-pe.OPTIONAL_HEADER.ImageBase
    assert draw==(DRAW if args.rc3 else meta['symbols']['fxRainDraw'])
    if not args.rc3:
        assert read(B+SCENE,'B')==0xe8 and SCENE+5+read(B+SCENE+1,'i')==meta['symbols']['fxRainScene']
    def run(site,end,*regs,which=sp+8):
        for reg,x in zip(CALL,regs):m.reg_write(reg,x)
        m.reg_write(UC_X86_REG_RSP,which)
        m.emu_start(site,end,count=800000)
        return m.reg_read(UC_X86_REG_RIP),m.reg_read(UC_X86_REG_RSP)
    def start(site,end,*regs):
        pc,z=run(B+site,B+end,*regs)
        assert pc==B+end,hex(site)
        return z
    def shot(pct):
        put(sp+40,'f4xf4xf4xf4xI4xf',3.,1.,1.,0.,0xffffff,1.)
        z=start(SPRITE,0x28fd650,s,712)
        assert m.reg_read(CALL[0])==s and m.reg_read(CALL[1])&0xffffffff==712
        alpha=read(z+80,'f')
        assert abs(alpha-pct/100)<1e-6,(idx,'sprite',alpha,pct)
        return alpha
    # The particle emitter and lamp share dispatch. Stop before it for
    # lamps only, including when Unicorn already translated dispatch.
    lamp_target=B+(meta['symbols']['sampleLamp'] if idx&1 else 0x28c0600)
    testing_lamp=False
    def lamp_stop(m,pc,size,user):
        if testing_lamp:m.emu_stop()
    m.hook_add(UC_HOOK_CODE,lamp_stop,begin=lamp_target,end=lamp_target)
    def lamp(pct):
        nonlocal testing_lamp
        t=0x140000
        for i in range(6):ptr(t+8*i,t+0x100+i*16)
        put(t+0x130,'dII',16777215.,0,0)
        put(sp+40,'QQ',83,t)
        testing_lamp=True
        try:
            pc,z=run(B+0x10149ee,B+0x10149f3,s,0,0x131000,6)
            assert pc==lamp_target
        finally:testing_lamp=False
        args2=read(z+48,'Q')
        col=read(read(args2+24,'Q'),'d')
        assert read(t+0x130,'d')==16777215.
        for i in [0,1,2,4,5]:assert read(args2+8*i,'Q')==read(t+8*i,'Q')
        assert col==native.scale(0xffffff,20+4*pct//5),(idx,'lamp',hex(int(col)),pct)
        return int(col)&255
    def tag_flash():
        ptr(0x131008,s)
        z=start(0x8df4e9,0x28c0dd0,0x132000,0x131008,0x131010,flash)
        ptr(0x131008,flash);ptr(0x131010,s)
        m.reg_write(UC_X86_REG_RAX,1);m.reg_write(UC_X86_REG_RSP,z+8)
        m.emu_start(read(z,'Q'),B+0x8df4ee,count=30000)
        assert m.reg_read(UC_X86_REG_RIP)==B+0x8df4ee and m.reg_read(UC_X86_REG_RAX)==1
        ptr(B+0x3ab5448,flash);put(sp+72,'f',1.)
    # Stop at each terminal native graphics call. An adapter which chose
    # not to draw returns directly to its caller and must balance the stack.
    def stop(m,pc,size,user):m.emu_stop()
    for r in (DRAW,0x29870b0):m.hook_add(UC_HOOK_CODE,stop,begin=B+r,end=B+r)
    def explosion(pct,optional=False):
        tag_flash()
        pc,z=run(B+0x28fd565,B+0x28fd56a,0x140000)
        if pc==B+0x28fd56a:
            assert optional and z==sp+8
            return 0.
        assert pc==B+0x29870b0 and z%16==8
        alpha=read(z+72,'f')
        assert abs(alpha-pct/100)<1e-6,(idx,'flash',alpha,pct)
        return alpha
    def burn(pct):
        t=a.argv;v=t+0x100
        put(a.type+0x90,'I',0xffffff)
        before=bytes(m.mem_read(a.type,0x100))
        for i,val in enumerate([0,123.5,456.25,0,1]):
            ptr(t+8*i,v+i*16)
            put(v+i*16,'dII',float(val),0,0)
        for i,kind in [(0,4),(3,16)]:put(v+i*16,'QII',(0x4000000|kind)<<32,0,15)
        out=0x7105000
        put(sp+40,'QQ',read(B+0x3a1d5b8),t)
        old=a.count()
        z=start(TRAIL,TRAIL+5,s,0,out,5)
        assert z==sp+8 and m.reg_read(UC_X86_REG_RAX)==out
        assert a.count()==old+1 and bytes(m.mem_read(a.type,0x100))==before
        p=a.pool+old*0x80
        assert read(p,'B')==1 and read(p+0x10,'f')==123.5 and read(p+0x14,'f')==456.25
        want=native.scale(0xffffff,pct)
        assert read(p+0x30)==want==read(p+0x48),(idx,'particle',read(p+0x30),want)
        return want&255
    seed=bytes(m.mem_read(a.rng,72))
    baseline=None
    for user,summon in ((100,100),(75,50),(50,75),(25,100),(10,25),(100,10)):
        put(va('fxLevels')+8,'BB',user,summon)
        m.mem_write(a.rng,seed)
        put(a.countaddr,'I',0)
        samples=[]
        for j in range(64):
            # Reuse a flash slot while interleaving hostiles, stale owners, invalid targets and friends.
            for tar,source,pct in [(17,100000,user),(21,100002,100),(17,123456,100),(17,100001,summon),(21,100000,100),(17,100002,100),(0,100000,100)]:
                prop(s,1,tar);prop(s,0,source,True)
                if args.rc3:pct=100
                orig=m.mem_read(s,0x900)
                sample=(shot(pct),lamp(pct),explosion(pct),burn(pct))
                assert orig==m.mem_read(s,0x900)
                if tar==17 and source==100000:samples.append(sample)
        sig=(bytes(m.mem_read(a.rng,72)),tuple(bytes(m.mem_read(a.pool+j*128,0x30))+bytes(m.mem_read(a.pool+j*128+0x34,0x14))+bytes(m.mem_read(a.pool+j*128+0x4c,24)) for j in range(a.count())))
        if baseline is None:baseline=sig
        assert baseline==sig and a.count()==448
        put(s+0xb8,'I',1126)
        for tar,owner,pct in ((17,100000,user),(17,100001,summon),(21,100002,100),(17,123456,100)):
            prop(s,1,tar);prop(s,0,owner,True)
            lamp(100 if args.rc3 else pct)
        put(s+0xb8,'I',218)
        print(f'{idx} {user:3d}/{summon:3d}', 'body, light, flash, trail',tuple(round(n,3) for n in samples[0]),'64x mixed events, stable RNG',flush=True)
    def flight():
        ptr(sp,0x150000)
        pc,z=run(B+draw,0x150000,s,0x138000,which=sp)
        if pc==0x150000:
            assert z==sp+8
            return 0
        assert pc==B+DRAW and z%16==8
        assert m.reg_read(CALL[0])==s and m.reg_read(CALL[1])==0x138000
        return 1
    def begin_scene():
        if args.rc3:return None
        for reg,val in ((UC_X86_REG_XMM1,640.),(UC_X86_REG_XMM2,360.)):
            m.reg_write(reg,struct.unpack('<I',struct.pack('<f',val))[0])
        z=start(SCENE,meta['symbols']['sampleScene'] if idx&1 else 0x2a84190,0x135000)
        assert z%16==8 and m.reg_read(CALL[0])==0x135000
        return m.context_save(),z,bytes(m.mem_read(z,sp+96-z))
    def end_scene(saved):
        if saved is None:return
        ctx,z,stack=saved
        m.context_restore(ctx);m.mem_write(z,stack)
        pc,_=run(read(z,'Q'),B+SCENE+5,which=z+8)
        assert pc==B+SCENE+5 and m.reg_read(UC_X86_REG_RSP)==sp+8
    def group(n,target,owner,pct,x,y,k=218):
        put(s+0xb8,'I',k);prop(s,1,target);prop(s,0,owner,True)
        put(s+0xec,'ff',x,y);put(flash+0xec,'ff',x,y)
        before=bytes(m.mem_read(s,0x900))
        spr=fx=0
        for j in range(n):
            spr+=flight() if k==218 else 1
            fx+=bool(explosion(100 if args.rc3 and k==218 else pct,True))
        assert before==bytes(m.mem_read(s,0x900))
        return spr,fx
    for user,summon in [(10,25),(25,10),(50,10),(75,10),(100,10)]:
        put(va('fxLevels')+8,'BB',user,summon)
        cap=lambda x:64 if args.rc3 else {10:2,25:4}.get(x,64)
        for cycle in range(2):
            saved=begin_scene()
            got=group(64,17,100000,user,128.,256.)
            assert got==(cap(user),)*2,(idx,user,got)
            assert group(64,17,100001,summon,128.,256.)==(cap(summon),)*2
            # Enemy, invalid, and stale channels are independent of the
            # already exhausted channels. A different spell flash stays.
            for target,owner in ((21,100002),(17,100002),(17,123456),(0,100000),(21,100000)):
                assert group(8,target,owner,100,128.,256.)==(8,8)
            assert group(8,17,100000,user,128.,256.,1134)==(8,8)
            assert group(8,17,100000,user,191.,319.)==((0,0) if cap(user)<64 else (8,8))
            assert group(8,17,100000,user,192.,256.)==(min(cap(user),8),)*2
            # Floor around zero. Non-finite inputs and a full probe chain
            # keep the original draws. Distinct cells never share counts.
            for x in (-0.5,0.,65536.,131072.,196608.):
                assert group(8,17,100000,user,x,0.)==(min(cap(user),8),)*2
            for x in (262144.,float('nan'),float('inf')):
                assert group(8,17,100000,user,x,0.)==(8,8)
            inner=begin_scene()
            assert group(8,17,100000,user,128.,256.)==(8,8)
            end_scene(inner)
            assert group(8,17,100000,user,128.,256.)==((0,0) if cap(user)<64 else (8,8))
            end_scene(saved)
            assert group(8,17,100000,user,128.,256.)==(8,8)
        print('visible requests',idx,user,summon,'of 64 player projectiles, flashes',got,'reset, adjacent and hostile OK',flush=True)
for i in args.builds.split(','):check(int(i))


