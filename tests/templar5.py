# Run within the x64 fixture in render/verify_fx.py.
for site,(_,wrapper) in v5_sites.items():
    assert dest(site)==va(wrapper)
put(B+0x3a2c388,'I',75)
hero,pet,enemy=0x110000,0x111000,0x112000
cord=actor(5,252)
pro=actor(6,1254)
zone=actor(7,202)
pit=actor(8,493)
prop(zone,1,21)
def sid(n):
    prop(pit,4,n)
    put(pit+0x740,'dII',float(n),0,0)
sid(263)
def send5(site,obj,secondary,pct,units=5,wrong=False,fn=83):
    ring=site==0x2640def
    n=8 if ring else 5
    args=0x143000
    for i in range(n):
        ptr(args+i*8,args+256+i*16)
        put(args+256+i*16,'dII',float(i+1 if i!=n-1 else units),0,0)
    if ring:ptr(sp+40,args)
    else:put(sp+40,'QQ',fn,args)
    saved=m.mem_read(args,400)
    end=0x1569320 if ring else 0x28c0600
    z=start(dest(site),B+end,obj,secondary,0x131000,n,ret=B+site+5+wrong)
    assert saved==m.mem_read(args,400)
    assert [m.reg_read(i) for i in R[:3]]==[obj,secondary,0x131000]
    active=pct!=100
    nv=n+int(active and not ring)
    assert m.reg_read(R[3])&0xffffffff==nv,(hex(site),obj,secondary,pct)
    a=read(z+(40 if ring else 48),'Q')
    if not ring:assert read(z+40,'I')==(82 if active else fn)
    if not active:
        assert a==args,(hex(site),obj,pct)
        return
    for j in range(n-1):assert read(a+8*j,'Q')==read(args+8*j,'Q')
    if not ring:assert read(a+40,'Q')==read(args+32,'Q')
    tint=read(a+8*(n-1),'Q')
    assert read(tint,'d')==((255*pct+50)//100)*(1 if ring else 0x010101)
    assert read(tint+8,'Q')==0
def draw5(site,obj,pct,sprite=104,frame=16,rgb=0x428df5,wrong=False):
    m.reg_write(UC_X86_REG_XMM2,struct.unpack('<I',struct.pack('<f',frame))[0])
    m.reg_write(UC_X86_REG_XMM3,0x40000000)
    put(sp+40,'f4xf4xf4xf4xI4xf',3.,1.,1.,0.,rgb,.8)
    z=start(dest(site),B+0x28fd650,obj,sprite,ret=B+site+5+wrong)
    assert read(z+72,'I')==rgb and read(z+40,'f')==3.0
    assert m.reg_read(R[0])==obj and m.reg_read(R[1])&0xffffffff==sprite
    assert abs(read(z+80,'f')-.008*pct)<1e-6,(hex(site),obj,pct,read(z+80,'f'))
def tag5(prev,result,num=1):
    ptr(0x131008,enemy)
    ptr(0x131010,prev)
    z=start(dest(0x2640247),B+0x28c0dd0,0x132000,0x131008,0x131010,result,ret=B+0x2640247+5)
    assert read(0x131008,'Q')==enemy and read(0x131010,'Q')==prev
    ptr(0x131008,result)
    ptr(0x131010,enemy)
    m.reg_write(UC_X86_REG_RAX,num)
    m.reg_write(UC_X86_REG_RSP,z+8)
    m.emu_start(read(z,'Q'),B+0x2640247+5,count=30000)
    assert m.reg_read(UC_X86_REG_RIP)==B+0x2640247+5 and m.reg_read(UC_X86_REG_RAX)==num
holy,ring,aura,bless,fire=0x596bd4,0x2640def,0x151891,0x1eddfe3,0x209e153
def lamp5(obj,pct,r=0x10149ee):
    t=0x144000
    for i in range(6):ptr(t+8*i,t+0x100+i*16)
    put(t+0x130,'dII',16777215.,0,0)
    put(sp+40,'QQ',83,t)
    z=start(dest(r),B+0x28c0600,obj,0,0x131000,6,ret=B+r+5)
    q=read(z+48,'Q')
    assert read(read(q+24,'Q'),'d')==((20+4*pct//5)*255+50)//100*0x010101
    assert read(t+0x130,'d')==16777215.
    for i in [0,1,2,4,5]:assert read(q+8*i,'Q')==read(t+8*i,'Q')
lines=(0x1c5ff77,0x1c601e7)
for a,b in pairs+[(100,100)]:
    put(va('fxLevels')+8,'BB',a,b)
    for who,owner,pct in [(hero,100000,a),(pet,100001,b),(enemy,100002,100),(0,987654,100)]:
        send5(holy,enemy,who,pct)
        draw5(aura,who,pct)
        prop(pro,0,owner,True)
        prop(pro,1,17)
        send5(ring,pro,who,pct,255)
        tag5(pro,cord)
        lamp5(pro,pct)
        lamp5(cord,pct)
        lamp5(cord,100,0x1013ffb)
        lamp5(hero,100)
        for li in lines:draw5(li,cord,pct)
        prop(pro,1,21)
        send5(ring,pro,who,100,255)
        tag5(pro,cord)
        lamp5(cord,100)
        lamp5(pro,100)
        for li in lines:draw5(li,cord,100)
        for obj,at in [(zone,bless),(pit,fire)]:
            prop(obj,0,owner,True)
            send5(at,obj,who,a if who==hero else 100,2)
            lamp5(obj,a if obj==pit and who==hero else 100)
    send5(holy,enemy,hero,100,units=4)
    send5(holy,enemy,hero,100,wrong=True)
    send5(holy,enemy,hero,100,fn=99)
    prop(hero,2,17)
    send5(holy,enemy,hero,100)
    draw5(aura,hero,100)
    prop(hero,2,21)
    for kwargs in [dict(frame=17),dict(sprite=105),dict(rgb=0xff),dict(wrong=True)]:
        draw5(aura,hero,100,**kwargs)
    prop(pro,0,100000,True)
    prop(pro,1,17)
    send5(ring,pro,hero,100,254)
    send5(ring,pro,hero,100,255,wrong=True)
    tag5(pro,cord,0)
    for li in lines:draw5(li,cord,100)
    tag5(pro,cord)
    put(cord+0xb4,'I',102053)
    for li in lines:draw5(li,cord,100)
    put(cord+0xb4,'I',100005)
    tag5(0,cord)
    for li in lines:draw5(li,cord,100)
    prop(pit,0,100000,True)
    sid(262)
    lamp5(pit,100)
    send5(fire,pit,hero,100,2)
    sid(263)
    prop(pit,1,21)
    send5(fire,pit,hero,100,2)
    prop(pit,1,17)
    prop(zone,0,100000,True)
    prop(zone,1,17)
    send5(bless,zone,hero,100,2)
    prop(zone,1,21)
# Repeated segments from the same tether share its first submission's budget.
put(va('fxLevels')+8,'BB',25,10)
put(va('fxRainDepth'),'I',1)
probes=[actor(j,252) for j in range(9,16)]
for obj in probes:tag5(pro,obj)
for scene in (1001,1002):
    put(va('fxRainEpoch'),'Q',scene)
    for i,obj in enumerate(probes):
        expected=25/(1<<min(4,max(i-2,0)))
        for li in lines+lines:draw5(li,obj,expected)
tag5(0,probes[-1])
for li in lines:draw5(li,probes[-1],100)
put(va('fxRainDepth'),'I',0)
print('PASS Templar',basic,'8 new calls + SPELL light x 25 pairs, paired tether attenuation and reset')
