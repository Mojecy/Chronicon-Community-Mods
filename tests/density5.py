"""Run inside render/verify_fx.py. Interleave real x64 adapters across simulation,
lighting and scene epochs. Never execute a game event in a live process."""
system=actor(10,1411)
bolt=actor(11,1134)
def begin(room=0x140000):
    ptr(B+0x3dc6180,room)
    q=start(va('v5BeginStep'),B+0x27ffa30,system,0x131000)
    assert m.reg_read(R[0])==system and m.reg_read(R[1])==0x131000
    assert read(q,'Q')==0x150000
    return read(va('v5Tick'),'I')
def flash(x,y,owner=100000,tar=17,kind='nova'):
    t=0x146000
    prop(bolt,0,owner,True);prop(bolt,1,tar)
    if kind=='nova':
        site,stop,n,index=0x24fd201,0x1568670,8,8
        vals=[0,0,x,y,30,1,6,20]
        pct=read(va('fxLevels')+(8 if owner==100000 else 9),'B')
        passThrough=tar!=17 or owner not in (100000,100001) or pct==100
        if passThrough:stop=0x156b300
    elif kind=='holy':
        site,stop,n,index=0x596bd4,0x28c0600,5,4
        vals=[0,x,y,0,5]
        passThrough=False
    else:
        site,stop,n,index=0x10149ee,0x28c0600,6,3
        vals=[x,y,24,0xffffff,0,0]
        passThrough=False
    for j,v in enumerate(vals):
        ptr(t+8*j,t+256+16*j)
        put(t+256+16*j,'dII',float(v),0,0)
    if kind=='nova':ptr(sp+40,t)
    else:put(sp+40,'QQ',83,t)
    p,other=(0x112000,0x110000) if kind=='holy' else (bolt,0)
    z=start(dest(site),B+stop,p,other,0x131000,n,ret=B+site+5)
    a=read(z+(40 if kind=='nova' else 48),'Q')
    if passThrough:
        assert a==t and m.reg_read(R[3])==n
        return 255
    u=read(a+index*8,'Q')
    return int(read(u,'d')) & 255
put(va('fxLevels')+8,'BB',10,25)
assert begin()==1
mixed=[flash(-1 if i%2 else 1,64,100000+i%2) for i in range(40)]
assert mixed[:4]==[26,64,13,16] and sum(mixed)==122,mixed
assert flash(128,64)==26 and flash(-256,64)==26
assert flash(float('nan'),64)==26
assert flash(0,64,100002)==flash(0,64,100000,21)==flash(0,64,999999)==255
assert flash(0,64,kind='holy')==26
assert flash(0,64,kind='lamp')==71
for n in range(2,17):
    assert begin()==n
    vals=[flash(0,64,100000+i%2) for i in range(40)]
    assert sum(vals)==5,(n,vals)
    assert flash(0,64,100002)==255
for i in range(5):begin()
assert 0<flash(0,64)<26
for i in range(16):begin()
assert flash(0,64)==26
assert begin(0x149000)==1 and flash(0,64)==26
for pct in (50,75,100):
    put(va('fxLevels')+8,'BB',pct,10)
    assert [flash(0,64) for _ in range(40)]==[(255*pct+50)//100]*40
assert flash(0,64,100001)==26
put(va('fxLevels')+8,'BB',10,25)
for r in [0xffcb2c,0x169ab1f,0x281ef2a]:
    q=start(dest(r),B+0x100fa90,system,0,0x131000,0,ret=B+r+5)
    assert read(va('v5LightDepth'),'I')==1
    saved=m.context_save(),bytes(m.mem_read(q,sp+96-q))
    vals=[flash(12,8,kind='lamp') for _ in range(20)]
    assert vals[:2]==[71,71] and vals[-1]==4,vals
    assert flash(12,8,100002,kind='lamp')==255
    m.context_restore(saved[0]);m.mem_write(q,saved[1])
    m.reg_write(UC_X86_REG_RSP,q+8);m.reg_write(UC_X86_REG_RAX,0x131000)
    m.emu_start(read(q,'Q'),B+r+5,count=20000)
    assert read(va('v5LightDepth'),'I')==0 and m.reg_read(UC_X86_REG_RAX)==0x131000
    assert flash(12,8,kind='lamp')==71
assert begin(0x140000)==1
for i in range(20):
    assert flash(32,16)==26
    begin()
print('PASS density',basic,'negative coordinates, weighted 40x16, expiry, room reset, 3 lamp passes, enemy bypass')
