"""Fixture fragment for render/verify_fx.py. No live game or save access."""
mark,glow=0x2758b3e,0x20ebd9e
assert dest(mark)==va('fxGroundMark') and dest(glow)==va('fxGroundGlow')
assert dest(0x20eb8ae)==B+0x28fd650  # always draw the first sprite natively
# Whole stock lava event block (Create through Draw, including alarms) and
# monster spell. Reconstruct exactly one verified adapter call in each.
for base,size,site,old,digest in [
    (0x20ea4f0,0x1cc5,glow,'e8ad188100','b851fab9dd80c595ccff013dd21465de87b77081ca7b3884bdc49e2478a78f1f'),
    (0x2756a40,0x3a50,mark,'e89d734fff','b4d06ba7f65cd5644f69402c054e8e3a952f82d9cba72f8c64e312183f8901bd')]:
    blob=bytearray(pe.get_data(base,size))
    blob[site-base:site-base+5]=bytes.fromhex(old)
    assert hashlib.sha256(blob).hexdigest()==digest,hex(base)

caster,spell,p1,c1,p2,c2=(actor(j,k) for j,k in enumerate([285,1361,551,822,551,822],9))
prop(caster,2,17);prop(caster,3,21)
prop(spell,0,100009,True)
active,fade,radius,ready,follow,col=range(4,10)
for slot,rva in enumerate((0x3a14458,0x3a143d8,0x3a18fd8,0x3a94510,0x3a25018,0x3a19098),4):
    put(B+rva,'I',71+slot)
def field(p,slot,num,kind=13):
    prop(p,slot,0)
    put(p+0x700+16*slot,'dII',float(num),0,kind)
def iid(p):return read(p+0xb4,'I')
def bind(p,c,wrong=False,returned=True,source=spell):
    field(p,active,0)
    args,out=0x147000,0x148000
    for i,v in enumerate((32,64,18,4361717,iid(p),1)):
        ptr(args+i*8,args+256+16*i)
        put(args+256+16*i,'dII',float(v),0,13 if i==5 else 0)
    ptr(sp+40,args)
    before=bytes(m.mem_read(args,352))
    objs=bytes(m.mem_read(caster,6*4096))
    pc=B+mark+5+wrong
    z=start(dest(mark),B+0x1c4fee0,p,source,out,6,ret=pc)
    assert [m.reg_read(reg) for reg in R]==[p,source,out,6] and read(z+40,'Q')==args
    # Supply the ID returned by the native warning script, or an undefined value.
    put(out,'QII',0x0400000100000000|iid(c),0,15 if returned else 5)
    saved=bytes(m.mem_read(out,16))
    m.reg_write(UC_X86_REG_RAX,out);m.reg_write(UC_X86_REG_RSP,z+8)
    m.emu_start(read(z,'Q'),pc,count=30000)
    assert m.reg_read(UC_X86_REG_RIP)==pc and m.reg_read(UC_X86_REG_RAX)==out
    assert m.mem_read(args,352)==before and m.mem_read(out,16)==saved
    assert m.mem_read(caster,6*4096)==objs
    field(p,active,1)
def shot5(p,x,y=64.,half=False,*,wrong=False,sprite=801,scale=1.,alpha=.2):
    def bits(f):return struct.unpack('<I',struct.pack('<f',f))[0]
    m.reg_write(UC_X86_REG_XMM2,bits(2.))
    m.reg_write(UC_X86_REG_XMM3,bits(x))
    put(sp+40,'f4xf4xf4xf4xI4xf',y,scale,scale,0.,0x428df5,alpha)
    objs=bytes(m.mem_read(caster,6*4096))
    z=start(dest(glow),B+0x28fd650,p,sprite,ret=B+glow+5+wrong)
    assert m.mem_read(caster,6*4096)==objs
    assert m.reg_read(R[0])==p and m.reg_read(R[1])&0xffffffff==sprite
    assert m.reg_read(UC_X86_REG_XMM2)&0xffffffff==bits(2.)
    assert m.reg_read(UC_X86_REG_XMM3)&0xffffffff==bits(x)
    assert [read(z+i,'f') for i in (40,48,56,64)]==[y,scale,scale,0.]
    assert read(z+72,'I')==0x428df5
    assert read(z+80,'I')==bits(alpha*.5 if half else alpha),(basic,p,x,y,half,read(z+80,'f'))
def next_scene(depth=1):
    put(va('fxRainDepth'),'I',depth)
    ptr(va('fxRainEpoch'),read(va('fxRainEpoch'),'Q')+1)
def pair(half):
    next_scene();shot5(p1,0);shot5(p2,32,half=half)
for p,c in [(p1,c1),(p2,c2)]:
    prop(p,0,100009,True);prop(p,1,21);prop(c,0,iid(p),True)
    for a in (p,c):field(a,radius,18,0);field(a,fade,0,0)
    field(c,ready,1);field(c,follow,1);field(c,col,4361717,0)
put(va('v5Tick'),'I',70)
put(va('fxLevels')+8,'BBB',100,100,0xab)
pair(False) # same sprite, wrong creation path
bind(p1,c1);bind(p2,c2)
put(va('v5Tick'),'I',85)
pair(True)
next_scene();shot5(p2,32);shot5(p2,32);shot5(p1,0,half=True)
for x,y in ((36,64),(32,96),(300,64),(float('nan'),64)):
    next_scene();shot5(p1,0);shot5(p2,x,y)
for opts in (dict(wrong=True),dict(sprite=802),dict(scale=.5),dict(alpha=.5)):
    next_scene();shot5(p1,0);shot5(p2,32,**opts)
for depth in (0,2):
    next_scene(depth);shot5(p1,0);shot5(p2,32)
for mode in (0xaa,0,0xff):
    put(va('fxLevels')+10,'B',mode);pair(False)
put(va('fxLevels')+8,'BBB',10,25,0xab);pair(True)
for p,key,val,kind in [(p2,active,0,13),(p1,fade,1,13),(c2,fade,1,13),
                      (c2,ready,0,13),(c2,follow,0,13),(p2,radius,17,0),
                      (c2,radius,17,0),(c2,col,42,0),(p2,active,1,5)]:
    addr=p+0x700+16*key
    saved=bytes(m.mem_read(addr,16));field(p,key,val,kind);pair(False);m.mem_write(addr,saved)
for p,slot,val,inst in [(p2,1,17,False),(c2,0,iid(p1),True),(p2,0,100000,True),
                       (caster,2,21,False),(caster,3,17,False)]:
    addr=p+0x700+16*slot
    saved=bytes(m.mem_read(addr,16));prop(p,slot,val,inst);pair(False);m.mem_write(addr,saved)
for p,off,value in [(c2,0xb0,1),(p2,0xb4,iid(p2)+1024),(c2,0xb8,551),
                    (p2,0xb8,822),(caster,0xb8,699),(caster,0x74,0)]:
    old=read(p+off,'I');put(p+off,'I',value);pair(False);put(p+off,'I',old)
for opts in (dict(returned=False),dict(source=caster)):
    bind(p2,c2,**opts);pair(False)
bind(p2,c2,wrong=True);pair(False)
bind(p2,c2);pair(True)
put(va('v5Tick'),'I',521);pair(False)
put(va('v5Tick'),'I',100);pair(True)
ptr(B+0x3dc6180,0x149800)
start(va('v5BeginStep'),B+0x27ffa30,actor(15,1411),0)
put(va('v5Tick'),'I',100);pair(False)
put(va('fxRainDepth'),'I',0)
put(va('fxLevels')+10,'B',0xaa)
print('PASS ground',basic,'stock events, bound live warnings, overlap, disabled, unknown and stale paths')
