"""Execute the patched render call sites in a relocated private CPU emulator.
Completely stub graphics and clock callbacks; scene_test.c tests real pixel output.
No gameplay methods run and no graphics or interaction occurs here."""
from pathlib import Path
from collections import Counter
import argparse,hashlib,struct,json,sys
here=Path(__file__).resolve().parent
from unicorn import Uc,UC_ARCH_X86,UC_MODE_64,UC_HOOK_CODE
from unicorn.x86_const import *
import pefile
if not __debug__:raise ValueError('Enable assertions')
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--fps',action='store_true',help='Use the FPS-only executable and symbol map')
parser.add_argument('image',type=Path,nargs='?')
args=parser.parse_args()
suffix='FPS' if args.fps else ''
meta=json.loads((here/('map'+suffix+'.json')).read_text())
x=args.image or here/('Chronicon'+suffix+'.exe')
raw=x.read_bytes()
assert hashlib.sha256(raw).hexdigest()==meta['hash']
pe=pefile.PE(data=raw,fast_load=True)
B=0x190000000
m=Uc(UC_ARCH_X86,UC_MODE_64)
m.mem_map(B,pe.OPTIONAL_HEADER.SizeOfImage)
m.mem_map(0x100000,0x400000)
write=m.mem_write
for sec in pe.sections:
 write(B+sec.VirtualAddress,sec.get_data())
pack=lambda fmt,*args:struct.pack('<'+fmt,*args)
def ptr(a,x):write(a,pack('Q',x))
def d(a):return int.from_bytes(m.mem_read(a,4),'little')
def q(a):return int.from_bytes(m.mem_read(a,8),'little')
def va(name):return B+meta['symbols'][name]
def read(name):return d(va(name))
def setg(addr,f,v):write(B+addr,pack(f,v))
rd,wr=m.reg_read,m.reg_write
clock=12000000
block_us=6250
foreground=127
monitor_hz=160
reject_bank=False
timestamps=[]
vars={}
for i,n in enumerate(['dev','ctx','sc','rt','world','back','tex','dc','commands','view','srv','shader','buf','blend']):
 vars[n]=0x150000+i*0x800
 ptr(vars[n],vars[n]+0x100)
frame_count=Counter()
vcoords=[];bindings=[];viewports=[]
present_hr=0
player_enabled=True
def hook(m,addr,sz,key):
 global clock
 rcx,rdx,r8,r9=[rd(x) for x in [UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9]]
 stack=rd(UC_X86_REG_RSP)
 assert stack%16==8,(key,hex(stack))
 arg5=q(stack+40)
 frame_count[key]+=1
 wr(UC_X86_REG_RAX,0)
 if key=='drawScene':
  assert rcx==123
  assert rd(UC_X86_REG_XMM1)&0xffffffff==0x44700000 and rd(UC_X86_REG_XMM2)&0xffffffff==0x44070000
  # Skip the synthetic player call on scenes with no visible player.
  if not player_enabled:wr(UC_X86_REG_RIP,addr+len(prolog)+6)
 elif key=='eventPerform':
  assert (rcx,rdx,r8,r9&0xffffffff)==(0x242000,456,8,0)
  wr(UC_X86_REG_RAX,1)
 elif key=='playerDraw':
  assert (rcx,rdx,r8,r9&0xffffffff,arg5)==(123,456,789,3,0x230000)
  wr(UC_X86_REG_RAX,0x1abcde)
 elif key in ('lightingDraw','drawBar'):
  assert (rcx,rdx,r8,r9&0xffffffff,arg5)==(123,456,789,2 if key=='drawBar' else 0,456789)
  wr(UC_X86_REG_RAX,0x1bcd)
 elif key=='sc.stats':
  write(rdx,pack('III4xQQ',frame_count['sc.present'],frame_count['sc.present'],0,clock,0))
 elif key=='drawGUI':
  assert (rcx,rdx,r8,r9&0xffffffff,arg5)==(123,456,789,0,456789)
  wr(UC_X86_REG_RAX,r8)
 elif key=='checkPresent':assert rcx&0xffffffff==present_hr
 elif key=='GetModuleHandleW':wr(UC_X86_REG_RAX,B)
 elif key=='GetForegroundWindow':wr(UC_X86_REG_RAX,foreground)
 elif key=='QueryPerformanceCounter':
  ptr(rcx,clock);clock+=4;wr(UC_X86_REG_RAX,1)
 elif key=='QueryPerformanceFrequency':ptr(rcx,1000000);wr(UC_X86_REG_RAX,1)
 elif key=='Sleep':clock+=1000*rcx
 elif key=='dev.level':wr(UC_X86_REG_RAX,0xb000)
 elif key=='dev.uav':ptr(r9,vars['view'])
 elif key in ('ctx.getshader','ctx.getvertex'):ptr(rdx,vars['shader'])
 elif key in ('ctx.getlayout','ctx.getrs'):ptr(rdx,0)
 elif key=='ctx.primitive':write(rdx,pack('I',4))
 elif key=='ctx.getvb':
  assert rdx==0 and r8==2
  write(r9,bytes(r8*8));write(arg5,bytes(8));write(q(stack+48),bytes(8))
 elif key=='ctx.empty':write(r9,bytes(r8*8))
 elif key=='dc.viewports':
  assert rdx==1
  viewports.append(struct.unpack('<2f',bytes(m.mem_read(r8,8))))
 elif key=='ctx.getvp':
  assert d(rdx)==1
  write(r8,pack('6f',0,0,3840,2160,0,1))
 elif key=='ctx.map':
  assert r8==0 and r9==1 and d(stack+40)==0x100000
  wr(UC_X86_REG_RAX,0x887a000a)
 elif key=='ctx.vp':
  assert rdx==1
  viewports.append(struct.unpack('<2f',bytes(m.mem_read(r8,8))))
 elif key=='dev.defer':ptr(r8,vars['dc'])
 elif key in ('dev.ps','dev.vs','dev.cs'):ptr(arg5,vars['shader'])
 elif key=='dev.cb':ptr(r9,vars['buf'])
 elif key=='dev.tex':
  if reject_bank and d(rdx+32)==0x28:
   ptr(r9,0);wr(UC_X86_REG_RAX,0x8007000e) # E_OUTOFMEMORY
  else:ptr(r9,vars['tex'])
 elif key=='dev.srv':ptr(r9,vars['srv'])
 elif key=='dev.rtv':ptr(r9,vars['view'])
 elif key=='dev.blend':ptr(r8,vars['blend'])
 elif key=='ctx.getrt':
  assert rdx in (1,8)
  write(r8,pack('Q',vars['rt'])+bytes((rdx-1)*8))
  if r9:ptr(r9,0)
 elif key=='ctx.getblend':
  ptr(rdx,0);write(r8,bytes(16));write(r9,pack('I',0xffffffff))
 elif key=='ctx.draw':assert rdx==6 and r8==0
 elif key=='ctx.bindrt':
  assert rdx==1 and q(r8) in (vars['view'],vars['rt'])
  bindings.append(q(r8))
 elif key=='rt.resource':ptr(rdx,vars['world'])
 elif key=='world.dim':write(rdx,pack('I',3))
 elif key in ('world.desc','back.desc'):
  write(rdx,pack('11I',3840,2160,1,1,28 if key=='world.desc' else 87,1,0,0,32,0,0))
 elif key=='sc.get':ptr(r9,vars['back'])
 elif key=='sc.desc':
  write(rdx,pack('7I2I2I4xQ4I',3840,2160,monitor_hz,1,87,0,0,1,0,32,2,127,1,3,2,0))
 elif key=='sc.present':
  assert (rdx,r8)==(1,0)
  timestamps.append(clock)
  clock+=block_us;wr(UC_X86_REG_RAX,present_hr)
 elif key=='dc.constants':
  assert d(arg5+24)==0x3f800000
  vcoords.append(struct.unpack('<6f',bytes(m.mem_read(arg5,24))))
 elif key=='dc.finish':ptr(r8,vars['commands'])
def stub(a,n):
 write(a,b'\xc3');m.hook_add(UC_HOOK_CODE,hook,n,begin=a,end=a)
for n in ('drawScene','eventPerform','playerDraw','drawBar','lightingDraw','drawGUI','flushBatch','nativePresent','checkPresent'):
 stub(B+meta['targets'][n],n)
# Enter the original patched player call inside the synthetic world event.
# Only the emulator's stand-in for drawScene and continuation are replaced.
entry=B+meta['targets']['drawScene']
actor=B+0x21cdaa2
prolog=bytes.fromhex('4883ec38 b900202400 bac8010000 41b808000000 4533c9')
dispatch=B+0x281fd3d
write(entry,prolog+b'\xe9'+pack('i',dispatch-entry-len(prolog)-5)+b'\x90\xc3')
join=bytes.fromhex('880425 08001a00 b97b000000 bac8010000 41b815030000 41b903000000 48c7442420 00002300')
write(dispatch+5,join+b'\xe9'+pack('i',actor-dispatch-10-len(join)))
write(actor+5,bytes.fromhex('48890425 00001a00 4883c438 c3'))
# Exercise the real patched Draw call from inside playerDraw, with a
# normal Win64 call stack and six vertices in the original batch.
event=B+meta['targets']['playerDraw']
draw=B+0x2aa22c8
prefix=bytes.fromhex('4883ec28 48b9')+pack('Q',vars['ctx'])+bytes.fromhex('ba06000000 4533c0')
write(event,prefix+b'\xe9'+pack('i',draw-event-len(prefix)-5))
write(draw+6,bytes.fromhex('b8 debc1a00 4883c428 c3'))
for i,n in enumerate(('GetModuleHandleW','GetForegroundWindow','IsIconic','QueryPerformanceFrequency','QueryPerformanceCounter','Sleep','GetModuleFileNameW')):
 a=0x120000+i*16
 ptr(B+meta['targets']['__imp_'+n],a);stub(a,n)
def methods(obj,table):
 for idx,method in table.items():
  a=vars[obj]+0x500+idx
  ptr(vars[obj]+0x100+idx*8,a)
  stub(a,obj+'.'+method)
for n in vars:methods(n,{2:'release'})
methods('dev',{3:'cb',5:'tex',7:'srv',8:'uav',9:'rtv',12:'vs',15:'ps',18:'cs',20:'blend',27:'defer',37:'level'})
methods('rt',{7:'resource'})
methods('world',{1:'addref',7:'dim',10:'desc'})
methods('back',{10:'desc'})
methods('ctx',{14:'map',15:'unmap',46:'partial',44:'vp',95:'getvp',89:'getrt',47:'copy',58:'execute',50:'clear',91:'getblend',35:'setblend',33:'bindrt',13:'draw'})
methods('dc',{41:'dispatch',51:'clearuav',67:'cssrv',68:'uav',69:'cs',48:'constants',33:'bindrt',44:'viewports',24:'topology',11:'vs',9:'ps',8:'srvs',16:'params',13:'draw',114:'finish'})
methods('ctx',{72:'empty',73:'empty',74:'getshader',75:'empty',76:'getvertex',77:'empty',78:'getlayout',79:'getvb',83:'primitive',94:'getrs'})
methods('dc',{7:'vcb',10:'samplers',17:'layout',18:'vb',35:'blend',43:'rs',47:'copy',110:'clearstate'})
methods('sc',{8:'present',9:'get',12:'desc',16:'stats'})
def call(at,argc=0):
 sp=0x4e0000
 wr(UC_X86_REG_RSP,sp)
 ptr(sp+32,456789)
 for k,v in ((UC_X86_REG_RCX,123),(UC_X86_REG_RDX,456),(UC_X86_REG_R8,789),(UC_X86_REG_R9,argc),
             (UC_X86_REG_XMM1,0x44700000),(UC_X86_REG_XMM2,0x44070000)):
  wr(k,v)
 try:m.emu_start(B+at,B+at+5,count=100000)
 except:
  print('CPU stopped',hex(rd(UC_X86_REG_RIP)),hex(q(rd(UC_X86_REG_RSP))),frame_count)
  raise
 assert rd(UC_X86_REG_RIP)==B+at+5 and rd(UC_X86_REG_RSP)==sp
setg(0x3900388,'f',160)
setg(0x3dc6180,'Q',0x210000);setg(0x3dc7f90,'Q',0x200000)
setg(0x3dd2550,'Q',127)
for at,n in [(0x3dd23b0,'dev'),(0x3dd23c0,'ctx'),(0x3dd2400,'sc')]:setg(at,'Q',vars[n])
setg(0x38fe668,'I',1);setg(0x3900369,'B',1);setg(0x3900380,'I',60)
write(0x242074,pack('I',1));write(0x2420b4,pack('II',100022,104))
write(0x2420ec,pack('ff',300,150))
def step(x,cut=1):
 for i,r in enumerate((x+480.,270.,1.)):
  ptr(0x230000+8*i,0x231000+16*i)
  write(0x231000+16*i,pack('dII',r,0,0))
 write(0x1a0008,b'\0')
 write(0x200188,pack('4f',x,0,960,540))
 ptr(0x1a0000,0)
 call(0x2a8530d)
 assert d(0x1a0008)==int(player_enabled)
 assert q(0x1a0000)==(0x1abcde if player_enabled else 0)
 if cut==1:
  call(0x281b280)
  assert rd(UC_X86_REG_RAX)==0x1bcd
 if cut<=2:
  call(0x281cea5,2)
  assert rd(UC_X86_REG_RAX)==0x1bcd
 call(0x281d69c)
 assert rd(UC_X86_REG_RAX)==789
 call(0x2a3e74b)
for i in range(60):step(i*2,i%3+1)
print('Simulation:',frame_count)
assert read('submitted')==frame_count['sc.present']==160
assert read('moving')==59 and read('drawn')==157
assert d(B+0x3dd255c)==60 and frame_count['drawScene']==frame_count['drawGUI']==frame_count['checkPresent']==60
assert not frame_count['nativePresent']
assert frame_count['playerDraw']==60 and frame_count['lightingDraw']==20 and frame_count['drawBar']==40
assert frame_count['ctx.draw']==60 and frame_count['ctx.bindrt']==0 and frame_count['dc.draw']==59+157+157
assert frame_count['dc.clearstate']==216
assert frame_count['eventPerform']==60 and frame_count['dc.dispatch']==59
assert bindings.count(vars['rt'])==0 and viewports.count((0.,0.))==59+157
assert frame_count['sc.stats']==7 and frame_count['flushBatch']==240
assert vcoords==[(8.,0.,3840.,2160.,8-(3*n%8),0.) for n in range(3,160)]
assert [(x,0.) for x,y in viewports if x]!=[]
assert [(x,y) for x,y in viewports if x]==[(-dx,0.) for _,_,_,_,dx,dy in vcoords]
for hz,vs in [(360,1),(160,0),(60,1)]:
 setg(0x3900388,'f',hz);setg(0x3900369,'B',vs);step(100)
assert frame_count['nativePresent']==3 and not read('history')
setg(0x3900388,'f',160);setg(0x3900369,'B',1)
step(120);step(800)
assert read('moving')==59
present_hr=0x087a0001
step(802)
assert read('retry')==120 and not read('history')
step(804);assert frame_count['nativePresent']==4
present_hr=0
for i in range(119):step(804)
player_enabled=False
before=len(vcoords)
step(806);step(808)
assert not read('history') and len(vcoords)==before
player_enabled=True
step(810);assert len(vcoords)==before
step(812);assert len(vcoords)>before
print('PASS: relocated XV, 60 player and depth calls + private target controls, 3 lighting / overhead / GUI paths, 60 game scenes + 157 independent poses + 59 controls + 60 HUD + 160 synchronized submissions, phases, cut, 60/360 Hz, vsync off and occlusion.')

# If the driver does not wait at all, absolute slot pacing still prevents
# 3-present bursts and a 160 Hz simulation.
setg(0x3900369,'B',0);step(2)
setg(0x3900369,'B',1);block_us=0
timestamps.clear()
for i in range(60):
 clock+=4000
 step(i*2)
dt=[b-a for a,b in zip(timestamps,timestamps[1:])]
assert len(dt)==159 and min(dt)>=4000 and max(dt)<=7400
print("Non-blocking driver + 4 ms work: %d calls, %.3f ms, gaps %.3f to %.3f ms"%(len(timestamps),(timestamps[-1]-timestamps[0])/1000,min(dt)/1000,max(dt)/1000))

# Switch grids in place, without a focus change, menu or reset. Each new
# mode starts with a complete source scene. Validate every subsequent
# camera offset against an independent, absolute screen-space calculation.
for reported,hz in [(119.88,120),(143.97,144),(160,160),(165,165),(180,180),(181,181),
                    (200,200),(220,220),(237,237),(239.76,240),(137,137)]:
 monitor_hz=hz
 setg(0x3900388,'f',reported)
 block_us=round(1e6/hz)
 before=frame_count.copy()
 points=len(vcoords)
 for j in range(60):
  step((j+60)*2)
  assert frame_count['sc.present']-before['sc.present']==((j+1)*hz+59)//60,(hz,j)
 for key in ('drawScene','playerDraw','drawGUI','checkPresent'):
  assert frame_count[key]-before[key]==60,(hz,key)
 assert frame_count['nativePresent']==before['nativePresent']
 assert vcoords[points:]==[(8.,0.,3840.,2160.,8-(8*(60*n%hz)+hz//2)//hz,0.) for n in range((hz+59)//60,hz)],hz
 print('PASS: %g Hz reported, 60 logic calls, %d synchronized submissions, %d checked camera positions'%(reported,hz,len(vcoords)-points))
before=frame_count.copy()
foreground=0
step(240)
foreground=127
for at,fmt,invalid,restore in [(0x3900380,'I',30,60),(0x3dc1d20,'I',1,0),(0x38fe668,'I',0,1)]:
 setg(at,fmt,invalid);step(242);setg(at,fmt,restore)
assert frame_count['nativePresent']==before['nativePresent']+4 and not read('history')
assert frame_count['sc.present']==before['sc.present']
print('PASS: background, non-60 logic, frameskip and unsupported mode use native presentation.')

# Exercise split presentation on two-, three- and four-slot steps.
# Arm through the fixture's private copy of flight.armed. No state is
# written to the candidate file or to a running program.
for hz in (120,144,165,180,181,200,220,240,160):
 monitor_hz=hz
 setg(0x3900388,'f',hz)
 block_us=round(1e6/hz)
 count=frame_count['sc.present']
 step(0)
 assert not read('flight') and frame_count['sc.present']-count==(hz+59)//60
 write(va('flight')+4,pack('I',90))
 for j in range(1,16):
  step(j*2)
  assert read('flight')==1,(hz,j)
  assert frame_count['sc.present']-count+1==((j+1)*hz+59)//60,(hz,j)
count=frame_count['sc.present']
setg(0x3900369,'B',0);step(32);setg(0x3900369,'B',1)
assert not read('flight') and frame_count['sc.present']==count
print('PASS: deferred last image, 120/144/165/180/181/200/220/240/160 Hz mode switches and cancellation on VSync off.')

# Exceed three refresh periods at 240 Hz. Skip the two oldest poses,
# keep the tail and retire it without ever presenting an old-grid image.
monitor_hz=240
setg(0x3900388,'f',240)
block_us=4167
step(0);step(2)
before=read('dropped')
count=frame_count['sc.present']
clock+=14000
step(4)
assert read('dropped')==before+2 and read('flight') and frame_count['sc.present']==count+1
assert [p[4] for p in vcoords[-2:]]==[4.,2.]
monitor_hz=120
setg(0x3900388,'f',120)
block_us=8333
step(6)
assert read('dropped')==before+3 and not read('flight') and frame_count['sc.present']==count+3
print('PASS: overload dropped two stale images at 240 Hz; monitor switch discarded the pending tail.')

# Simulate a memory-constrained device refusing an auxiliary render target.
# Require the unmodified native presentation, a cooldown and recovery.
reject_bank=True
count=frame_count['nativePresent']
step(8)
assert read('retry')==300 and not read('history') and frame_count['nativePresent']==count+1
reject_bank=False
for i in range(300):step(10)
assert frame_count['nativePresent']==count+301
step(12);step(14)
assert read('history') and not read('retry') and frame_count['nativePresent']==count+301
print('PASS: render-target allocation refusal, native fallback and recovery.')

# Probe the actual call-site transfers for all XV additions. The C fixture
# exercises the active branches. Here the private VM uses no scene, the
# original renderer endpoints are stubs and forwarding must be bit-exact.
def forward(name,rva,ints,real,extra,result):
 seen=[]
 def original(m,addr,sz,key):
  stack=rd(UC_X86_REG_RSP)
  assert stack%16==8
  for i,want in enumerate(ints):
   have=rd([UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9][i])
   if want is not None:assert have&0xffffffff==want,(name,hex(have),want)
  for idx,bits in real.items():assert rd([UC_X86_REG_XMM0,UC_X86_REG_XMM1,UC_X86_REG_XMM2,UC_X86_REG_XMM3][idx])&0xffffffff==bits
  for j,n in enumerate(extra):assert d(stack+40+j*8)==n
  if result:wr(UC_X86_REG_RAX,result)
  seen.append(key)
 address=B+meta['targets'][name]
 write(address,bytes([195]))
 entry=m.hook_add(UC_HOOK_CODE,original,name,begin=address,end=address)
 sp=0x4e0000
 wr(UC_X86_REG_RSP,sp)
 for j,x in enumerate(extra):ptr(sp+32+j*8,x)
 for k,x in enumerate(ints):
  if x is not None:wr([UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9][k],x)
 for k,x in real.items():wr([UC_X86_REG_XMM0,UC_X86_REG_XMM1,UC_X86_REG_XMM2,UC_X86_REG_XMM3][k],x)
 m.emu_start(B+rva,B+rva+5,count=10000)
 assert seen==[name] and rd(UC_X86_REG_RIP)==B+rva+5 and rd(UC_X86_REG_RSP)==sp
 if result:assert rd(UC_X86_REG_RAX)&255==result
 m.hook_del(entry)
from label_sites import SITES
from speech_sites import SITES as SPEECH_SITES
SITES = (*SITES, *SPEECH_SITES)
for at,dest,old,new,argc,prefix in SITES:
 assert meta['targets'][old]==dest
 args=[0x230000] if old!='dispatch' else [1234,0x230000]
 # drawBar also has a pre-existing mock from the gameplay loop above.
 if old=='drawBar':forward(old,at,[123,456,789,argc],{},[456789],89)
 else:forward(old,at,[0x242000,0x21a000,0x250000,argc],{},args,89)
print('PASS:',len(SITES),'label and card sites, original calls, argument counts, stack and results.')
forward('layerEvent',0x2a82e6b,[0x242000,0x242000,8,0],{},[],19)
for name,rva in [('plainSprite',0x2a82eaa),('extendedSprite',0x2a82ea0)]:forward(name,rva,[0x21a000,0x242000],{},[],0)
forward('drawShadow',0x281f6dd,[0x242000,324,None,None],{2:0x40400000,3:0x41980000},[0x42ba0000,0x3fc00000,0x3f800000,0,0xffffff,0x3f000000],1)
forward('actorAura',0x281f7ff,[0x242000,0x21a000,0x250000,1],{},[0x230000],127)
for x in (0x1012c5a,0x101362b,0x1013ffb,0x10149ee):
 forward('dispatch',x,[0x242000,0x241000,0x250000,6],{},[174,0x230000],123)
print('PASS: 9 original XV calls, script and plain sprite, shadows, aura and all 4 instance lighting loops, Win64 stack/arguments/return.')
