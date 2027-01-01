"""Link a freestanding COFF object for the matching Steam x64 game build.
--fps links only the rendering changes to an untouched executable. Default
and --ui consume a local UI intermediate instead. Never write to the input.
Only PE-relative references. The game's original entry point, imports,
relocation entries, section permissions and unmodified native functions remain.
"""
from pathlib import Path
import struct,sys,hashlib,json,argparse
here=Path(__file__).resolve().parent
import pefile
if not __debug__:raise RuntimeError("Assertions required")
parser=argparse.ArgumentParser(description=__doc__)
mode=parser.add_mutually_exclusive_group()
mode.add_argument('--fps',action='store_true',help='Link high-refresh rendering to a clean game executable')
mode.add_argument('--ui',action='store_true',help='Link only the UI to the UI intermediate')
parser.add_argument('input',type=Path,nargs='?',help='Local game executable for --fps, or local UI intermediate')
mode.add_argument('--fxalone',action='store_true',help='FX on a clean game without UI or motion')
parser.add_argument('--fx',action='store_true',help='Include friendly effects in the chosen build')
args=parser.parse_args()
uiOnly=args.ui or args.fxalone
fpsOnly=args.fps or args.fxalone
basic=(0 if uiOnly else 1)+(0 if fpsOnly else 2)
usefx=args.fx or args.fxalone
if fpsOnly and args.input is None:parser.error('--fps requires the path to an unmodified Chronicon.exe')
game=args.input or here.parent/'Chronicon.exe'
suffix='FPS' if fpsOnly else 'UI' if uiOnly else ''
if usefx:suffix='Fx'+str(basic)
output=here/('Chronicon'+suffix+'.exe')
mapping=here/('map'+suffix+'.json')
for dest in (output,mapping):
 if dest.is_symlink() or (dest.exists() and dest.samefile(game)):parser.error('Refusing to write over the input or a link.')
src=game.read_bytes()
sha=lambda b:hashlib.sha256(b).hexdigest()
expected=('3ce417f8c2d1a254f8b6bf4636d8143a4b3dc2a9e96e7f8e2a41ea2a343a1e57' if fpsOnly else
          'f8d4984c676d8ecf1e5469749d243de73d699325751e1ed28dbc82bf495472c0')
if sha(src)!=expected:parser.error('Input hash mismatch. Check the game build and selected mode.')
pe=pefile.PE(data=src,fast_load=True)
pe.parse_data_directories(directories=[1,6])
B=pe.OPTIONAL_HEADER.ImageBase
coff=(here/(f'fx{basic}.obj' if usefx else 'ui.obj' if uiOnly else 'camera.obj' if fpsOnly else 'cameraUI.obj')).read_bytes()
codeName=b'.uitext' if uiOnly else b'.cam160'
varsName=b'.uidata' if uiOnly else b'.camdat'
def get(fmt,off):return struct.unpack_from('<'+fmt,coff,off)
def U(v):return struct.pack('<I',v)
def roundUp(n,a):return (n+a-1)//a*a
machine,n,t,j,k,opt,flags=get('HHIIIHH',0)
assert machine==0x8664 and not opt and n==7
names=j+18*k
def symname(offset):
 p,z=get("II",offset)
 return coff[names+z:coff.index(b'\0',names+z)].decode() if p==0 else coff[offset:offset+8].rstrip(b'\0').decode()
def block(i):
 name,vs,rva,size,pos,start,lp,nrel,nl,flags=get('8sIIIIIIHHI',20+(i-1)*40)
 return name.rstrip(b'\0'),bytearray(coff[pos:pos+size]) if pos else bytearray(size),[get('IIH',start+x*10) for x in range(nrel)]
rawobj={i:block(i) for i in range(1,8)}
order=[b'.text',b'.data',b'.bss',b'.rdata',b'.xdata',b'.pdata']
indices={i:order.index(b[0])+1 if b[0] in order else 7 for i,b in rawobj.items()}
obj={indices[i]:block(i) for i in range(1,8)}
assert [obj[i][0] for i in range(1,7)]==[b'.text',b'.data',b'.bss',b'.rdata',b'.xdata',b'.pdata']
assert not obj[2][1] and not obj[3][2] and not obj[7][2]
# Append RX section. Isolate the larger XV state in loader-zeroed RW memory.
data=pe.sections[2];pd=pe.sections[3];u=pe.sections[-1]
assert data.Name.startswith(b'.data') and pd.Name.startswith(b'.pdata') and u.Name.rstrip(b'\0')==(b'.reloc' if fpsOnly else b'.ui4k')
v=pe.OPTIONAL_HEADER.SizeOfImage
bss=roundUp(data.VirtualAddress+data.Misc_VirtualSize,16)
pdstart=pd.VirtualAddress+pd.Misc_VirtualSize
assert 0<len(obj[3][1])<=1024*1024
stateSize=roundUp(len(obj[3][1]),4096)
# Extend the read-only exception table within its existing virtual page.
# Only the subsequent raw file offsets change, never the original RVAs.
split=pd.PointerToRawData+pd.SizeOfRawData
extra=max(0,roundUp(pd.Misc_VirtualSize+len(obj[6][1])-pd.SizeOfRawData,512))
assert pd.VirtualAddress+pd.SizeOfRawData+extra<=pe.sections[4].VirtualAddress
assert pe.FILE_HEADER.PointerToSymbolTable==0
assert all(not (s.PointerToRelocations or s.PointerToLinenumbers) for s in pe.sections)
assert all(e.struct.PointerToRawData+e.struct.SizeOfData<=split for e in pe.DIRECTORY_ENTRY_DEBUG)
diskSize=len(src)+extra
assert pe.OPTIONAL_HEADER.DATA_DIRECTORY[3].Size==pd.Misc_VirtualSize
sections={3:bss,6:pdstart}
size=0
for i in [1,4,5]:
 size=roundUp(size,16)
 sections[i]=v+size
 size+=len(obj[i][1])
bss=sections[3]=roundUp(v+size,4096)
target={'plainSprite':0x29874f0,'extendedSprite':0x298a3f0,'layerEvent':0x2a91b90,'drawShadow':0x28fd650,'actorAura':0x14e030,'getGuiWidth':0x2a8ae50,'getGuiHeight':0x2a8adb0,'panelAlpha':0x2930880,'plusValue':0x118d70,'drawPart':0x2933f60,'eventPerform':0x290b2f0,'dispatch':0x28c0600,'lightingDraw':0xffc910,'drawBar':0xa692b0,'playerDraw':0x16f4b80,'drawScene':0x2a84190,'flushBatch':0x2aa0f70,'drawGUI':0xa08840,'nativePresent':0x2a3f9f0,'checkPresent':0x2a3f430}
imports={'__imp_'+e.name.decode():e.address-B for dll in pe.DIRECTORY_ENTRY_IMPORT if dll.dll.lower() in [b'kernel32.dll',b'user32.dll'] for e in dll.imports if e.name}
from label_sites import SITES
from speech_sites import SITES as SPEECH_SITES
SITES = (*SITES, *SPEECH_SITES)
for at,dest,old,new,argc,prefix in SITES:
 assert target.setdefault(old,dest)==dest
target.update(imports)
if usefx:
 from particle_sites import TARGETS,sites,table
 from fx5_sites import TARGETS5,CALLS5,STEP5
 target.update(TARGETS5)
 assert (here/'particle_table.inc').read_text('ascii')==table()
 target.update(TARGETS,fxNativeSprite=0x29870b0,fxBeginWith=0x28c0dd0,fxGameRainDraw=0x1f0aa20)
symbols={}
named={}
i=0
while i<k:
 off=j+18*i
 val,s,typ,sc,aux=get("IhHBB",off+8)
 name=symname(off)
 s=indices.get(s,s)
 if s in sections:
  symbols[i]=sections[s]+val
  named[name]=symbols[i]
 elif s==0:
  assert name in target,name
  symbols[i]=target[name]
 i+=1+aux
for i in [1,4,5,6]:
 name,buf,relocs=obj[i]
 for off,idx,kind in relocs:
  assert off+4<=len(buf)
  a=struct.unpack_from('<i',buf,off)[0]
  if kind==4:
   struct.pack_into('<i',buf,off,a+symbols[idx]-(sections[i]+off+4))
  elif kind==3:
   assert i==6
   struct.pack_into('<I',buf,off,a+symbols[idx])
  else:raise ValueError(kind)
last=v
for a,z,uw in struct.iter_unpack('<III',obj[6][1]):
 assert last<=a<z<=v+len(obj[1][1]) and sections[5]<=uw<sections[5]+len(obj[5][1])
 assert obj[5][1][uw-sections[5]]==1
 last=z
out=bytearray(src[:split]+bytes(extra)+src[split:])
mutations=[]
def put(f,d):
 assert not any(f<q+n and f+len(d)>q for q,n in mutations)
 mutations.append((f,len(d)))
 out[f:f+len(d)]=d
def setfield(record,field,value):put(record.get_field_absolute_offset(field),U(value))
for at,old,new in [(0x2a82e6b,'layerEvent','sampleLayer'),(0x2a82eaa,'plainSprite','sampleSprite'),
                    (0x2a82ea0,'extendedSprite','sampleExtended'),(0x281f6dd,'drawShadow','sampleShadow'),
                    (0x281f7ff,'actorAura','sampleAura'),(0x281fd3d,'eventPerform','sampleInstance'),(0x281b280,'lightingDraw','sampleLight'),(0x281cea5,'drawBar','sampleBar'),(0x21cdaa2,'playerDraw','samplePlayer'),(0x2a8530d,'drawScene','sampleScene'),(0x281d69c,'drawGUI','sampleGUI'),(0x2a3e74b,'nativePresent','showFrame')]:
 off=pe.get_offset_from_rva(at)
 call=lambda to:b'\xe8'+struct.pack('<i',to-at-5)
 assert src[off:off+5]==call(target[old])
 if usefx and old=='drawScene':put(off,call(named['fxRainScene']))
 elif not uiOnly:put(off,call(named[new]))
# Verify original destination and calling convention at every site.
# Do not intercept shared font functions, the menu, or the player's bars.
for at,dest,old,new,argc,prefix in SITES:
 off=pe.get_offset_from_rva(at)
 signature=bytes.fromhex(prefix)
 assert src[off-len(signature):off]==signature and src[off:off+5]==call(dest)
 if not uiOnly:put(off,call(named[new]))
# Light update. Skip the ambient circle, only the four instance loops.
for at in (0x1012c5a,0x101362b,0x1013ffb,0x10149ee):
 off=pe.get_offset_from_rva(at)
 assert src[off:off+5]==call(target['dispatch'])
 assert src[off-35:off-33]==b'\x8b\x05'
 assert at-29+struct.unpack_from('<i',src,off-33)[0]==0x3a163d8
 assert src[off-25:off-19]==bytes.fromhex('41b906000000')
 assert src[off-7:off]==bytes.fromhex('488b8d20040000')
 if usefx and at in (0x1013ffb,0x10149ee):put(off,call(named['fxLamp']))
 elif not uiOnly:put(off,call(named['sampleLamp']))
if usefx:
 from fx_sites import EXTENDED
 # Redirect just the registered Hellfire Draw_0. Keep the original DIR64
 # relocation on this slot, so ASLR also relocates its replacement.
 slot=0x3a64408
 label,draw=struct.unpack('<QQ',pe.get_data(slot-8,16))
 assert pe.get_string_at_rva(label-B)==b'gml_Object_o_hellfire_Draw_0'
 assert draw==B+target['fxGameRainDraw']
 pe.parse_data_directories(directories=[5])
 assert any(e.type==10 and e.rva==slot for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries)
 put(pe.get_offset_from_rva(slot),struct.pack('<Q',B+named['fxRainDraw']))
 # The SYSTEM Begin Step callback delimits a logic tick. Keep its DIR64
 # relocation. Call the original function with unmodified arguments.
 label,entry=struct.unpack('<QQ',pe.get_data(STEP5-8,16))
 assert pe.get_string_at_rva(label-B)==b'gml_Object_SYSTEM_Step_1'
 assert entry==B+target['v5GameStep']
 assert any(e.type==10 and e.rva==STEP5 for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries)
 put(pe.get_offset_from_rva(STEP5),struct.pack('<Q',B+named['v5BeginStep']))
 for at,(old,wrapper) in CALLS5.items():
  off=pe.get_offset_from_rva(at)
  assert src[off:off+5]==call(target[old]),hex(at)
  if wrapper=='v5Particles':
   assert any(src[off-j:off-j+2]==b'\x8b\x05' and
              at-j+6+struct.unpack_from('<i',src,off-j+2)[0]==0x3a1d5b8 for j in range(6,56)),hex(at)
  put(off,call(named[wrapper]))
 for at,kind,wrapper,old,argc,tint,api in sites():
  off=pe.get_offset_from_rva(at)
  assert src[off:off+5]==call(target[old]),hex(at)
  assert b'\x41\xb9'+U(argc) in src[off-48:off],hex(at)
  if api:
   assert any(src[off-j:off-j+2]==b'\x8b\x05' and
              at-j+6+struct.unpack_from('<i',src,off-j+2)[0]==api for j in range(6,56)),hex(at)
  put(off,call(named[wrapper]))
 for at in EXTENDED:
  off=pe.get_offset_from_rva(at)
  assert src[off:off+5]==call(target['drawShadow'])
  put(off,call(named['fxSprite']))
 # Only the native submission inside draw_self, with its current instance set.
 at=0x28fd565
 off=pe.get_offset_from_rva(at)
 assert pe.get_data(0x28fd50c,7)==bytes.fromhex('48891d357f1b01')
 assert src[off:off+5]==call(target['fxNativeSprite'])
 put(off,call(named['fxSelf']))
 # Record the identity of the single object created by explosionCreate.
 at=0x8df4e9
 off=pe.get_offset_from_rva(at)
 assert pe.get_data(0x8df47e,10)==bytes.fromhex('48b8eb01000000000001')
 assert src[off:off+5]==call(target['fxBeginWith'])
 put(off,call(named['fxExplosion']))
# Draw 77 first clears each intermediate surface, even on reuse.
for at in (0x2813808,0x2814086,0x281476e,0x2814c8b,0x281593c):
 off=pe.get_offset_from_rva(at)
 assert src[off:off+5]==call(target['dispatch'])
 assert src[off-27:off-25]==b'\x8b\x05'
 assert at-21+struct.unpack_from('<i',src,off-25)[0]==0x3a986f0
 assert src[off-17:off-11]==bytes.fromhex('41b902000000')
 if not uiOnly:put(off,call(named['sampleClear']))
# Original D3D11 Draw(context, vertices, 0), preserving ABI and instruction extent.
at=0x2aa22c8
off=pe.get_offset_from_rva(at)
assert src[off-6:off+6]==bytes.fromhex('45 33 c0 41 8b d5 48 8b 01 ff 50 68')
if not uiOnly:put(off,call(named['samplePrimitive'])+b'\x90')
# All changes to font metrics, controls, colours and dialogue are confined
# to UI builds. The FPS-only path retains the original UI instruction bytes.
if not fpsOnly:
 # Only measured plain-text tooltip rows. Exclude fixed widgets, menu
 # centering, coloured text, interaction rectangles and the quest tracker.
 from tooltip_sites import TIP_SITES
 for sites in TIP_SITES.values():
  for at in sites:
   off=pe.get_offset_from_rva(at)
   assert src[off:off+5]==call(target['dispatch'])
   # Verify the actual string_width_ext ID load and three-argument call.
   starts=[off-d for d in (26,27,29,34,35,40) if src[off-d:off-d+2]==bytes.fromhex('8b05')
           and src[off-d+6:off-d+16]==bytes.fromhex('8944242041b903000000')]
   assert len(starts)==1
   p=starts[0]
   assert at+(p-off)+6+struct.unpack_from('<i',src,p+2)[0]==0x3a95f00
   put(off,call(named['uiTipWidth']))
 # Plunder objective. The draw call subtracts 32 for its icon plus
 # 12 and 9 for the two insets. Use that same width for both measures.
 for rva,signature in ((0xcefade,'ba0c000000488d8dc8010000'),
                       (0xcefaf6,'ba09000000488d8d28020000'),
                       (0xcf0053,'4c8d85c8010000ba20000000'),
                       (0xcf006c,'4c8d8528020000'),
                       (0xcf0080,'4c8bc0488d95d0000000488d4de0')):
  assert pe.get_data(rva,len(signature)//2)==bytes.fromhex(signature)
 for at in (0xcf01d7,0xcf0345):
  off=pe.get_offset_from_rva(at)
  assert src[off:off+17]==bytes.fromhex('41b820000000488d95d0000000488d4de0')
  assert src[off+17:off+22]==b'\xe8'+struct.pack('<i',0x13f9b0-at-22)
  put(off+2,bytes([32+12+9]))
 # questTrackerRefresh already drew the title at +13b7. With a blank
 # objective (including q_dlc3_5, stage 1), its empty-string check also
 # skipped the title measurement. Always count the measured, wrapped title.
 # BL is the original nonempty predicate set at +13e4 and is nonvolatile
 # throughout the measurement. Move the test into the 8-byte script line
 # marker before the body draw. Keep the blank body skip and final gap.
 quest=pe.get_offset_from_rva(0x19f7300)
 assert sha(src[quest:quest+0x2c6f])=='c371d4383ed08164c618f45769618f27fabdd0b5986f49995b65fe03423a575c'
 for pos,expected in [(0x13e4,'0fb6d8'),(0x13f3,'84db0f8499020000'),
                      (0x1531,'c74424604a000000'),(0x1694,'c74424604c000000')]:
  assert src[quest+pos:quest+pos+len(expected)//2]==bytes.fromhex(expected)
 put(quest+0x13f3,bytes.fromhex('0f1f840000000000'))  # 8-byte NOP
 put(quest+0x1531,bytes.fromhex('84db0f84')+struct.pack('<i',0x1694-0x1539))
 # Keep buff stack labels at the icon, even with quarter-scale HD digits.
 from glyph_y import GLYPH_RVA, ORIGINAL, CORRECTED
 off=pe.get_offset_from_rva(GLYPH_RVA)
 assert src[off:off+len(ORIGINAL)]==ORIGINAL
 put(off,CORRECTED)
 # Measure, left-aligned draw and centred draw must make the same break.
 # r9 carries the verified local width instead of the literal argc=2. The
 # wrapper restores argc before forwarding the six original arguments.
 for at,addr,slot in [(0x766e91,'4c8d4d40','30'),(0x1c88ae5,'4c8d4df0','30'),(0x762d57,'4c8d4d70','38')]: 
  off=pe.get_offset_from_rva(at)
  assert src[off-17:off-6]==bytes.fromhex('41b9020000004c8d4424'+slot)
  assert src[off:off+5]==call(target['dispatch'])
  put(off-17,bytes.fromhex(addr+'9090'))
  put(off,call(named['uiLineEnd']))
 # The dialogue blit receives the original frame instead of zero source-left.
 at=0x726742
 off=pe.get_offset_from_rva(at)
 assert src[off-3:off]==bytes.fromhex('0f57c9') and src[off:off+5]==call(target['drawPart'])
 put(off-3,bytes.fromhex('4889ea')+call(named['displayDialogue']))
 at=0x722e10
 off=pe.get_offset_from_rva(at)
 assert src[off-8:off-4]==bytes.fromhex('f30f1005') and src[off:off+5]==call(target['panelAlpha'])
 old=at+struct.unpack_from('<i',src,off-4)[0]
 assert pe.get_data(old,4)==struct.pack('<f',.84)
 put(off-8,bytes.fromhex('4889e9')+b'\x90'*5+call(named['anchorBubble']))
 at=0x72de92
 off=pe.get_offset_from_rva(at)
 assert src[off-7:off]==bytes.fromhex('498bd4488d4d30') and src[off:off+5]==call(target['plusValue'])
 put(off,call(named['anchorInput']))
 # Thin progress rule using its own original colour scope.
 at=0x72691d
 off=pe.get_offset_from_rva(at)
 assert src[off:off+5]==b'\xb9'+U(0x404040)
 put(off+1,U(0x6088b4))
 for at in [0x72688f,0x726b3d]:
  off=pe.get_offset_from_rva(at)
  assert src[off:off+7]==bytes.fromhex('f2440f117c2460')
  # Copy the actual numeric scale to the temporary instead of doubling it.
  assert src[off+14:off+22]==bytes.fromhex('498bd5488d4c2460')
  at+=22
  assert src[off+22:off+27]==call(0x11d260)
  put(off+22,call(0x117110))
 # Actual TPAG offsets in the transparent 20x12 frames are 4,4,2,1.
 # Widths in the interaction script are 12,12,16,18. Separate the two
 # speed icons that overlapped by one unit. Start the hit range at the
 # first opaque pixel. The close icon is centred on the top of the box.
 at=0x7222c3
 off=pe.get_offset_from_rva(at)
 assert src[off:off+7]==bytes.fromhex('488d05465b2803')
 assert pe.get_data(0x39a7e10,16)==struct.pack('<dII',16.,0,0)
 assert pe.get_data(0x39a7e90,16)==struct.pack('<dII',17.,0,0)
 put(off+3,struct.pack('<i',0x39a7e90-at-7))
 for at,x,y in [(0x72dfed,73,74),(0x72eaae,6,7),(0x72eb51,6,5)]:
  off=pe.get_offset_from_rva(at)
  assert src[off:off+5]==b'\xba'+U(x)
  put(off+1,U(y))
# Extension of the runtime function table in disk slack. All new entries
# describe actual compiler prologues, including non-volatile register saves.
pdoff=pd.PointerToRawData+pd.Misc_VirtualSize
if extra:
 for record in pe.sections[4:]: setfield(record,'PointerToRawData',record.PointerToRawData+extra)
 setfield(pd,'SizeOfRawData',pd.SizeOfRawData+extra)
 setfield(pe.OPTIONAL_HEADER,'SizeOfInitializedData',pe.OPTIONAL_HEADER.SizeOfInitializedData+extra)
assert not any(out[pdoff:pdoff+len(obj[6][1])])
put(pdoff,obj[6][1])
setfield(pd,'Misc_VirtualSize',pd.Misc_VirtualSize+len(obj[6][1]))
setfield(pe.OPTIONAL_HEADER.DATA_DIRECTORY[3],'Size',pd.Misc_VirtualSize+len(obj[6][1]))
setfield(pe.OPTIONAL_HEADER,'SizeOfUninitializedData',pe.OPTIONAL_HEADER.SizeOfUninitializedData+stateSize)
end=u.get_file_offset()+40
assert end+80<=pe.OPTIONAL_HEADER.SizeOfHeaders and not any(src[end:end+80])
originalCount=8 if fpsOnly else 9
assert pe.FILE_HEADER.NumberOfSections==originalCount and u.PointerToRawData+u.SizeOfRawData==len(src)
put(pe.FILE_HEADER.get_field_absolute_offset('NumberOfSections'),struct.pack('<H',originalCount+2))
raw=roundUp(size,512)
setfield(pe.OPTIONAL_HEADER,'SizeOfCode',pe.OPTIONAL_HEADER.SizeOfCode+raw)
setfield(pe.OPTIONAL_HEADER,'SizeOfImage',bss+stateSize)
put(end+40,struct.pack('<8sIIIIIIHHI',varsName,len(obj[3][1]),bss,0,0,0,0,0,0,0xc0000080))
put(end,struct.pack('<8sIIIIIIHHI',codeName,size,v,raw,diskSize,0,0,0,0,0x60000020))
out.extend(bytes(raw))
for i in [1,4,5]:put(diskSize+sections[i]-v,obj[i][1])
out=bytes(out)
mod=pefile.PE(data=out,fast_load=True)
mod.parse_data_directories(directories=[1,3])
assert mod.OPTIONAL_HEADER.AddressOfEntryPoint==pe.OPTIONAL_HEADER.AddressOfEntryPoint
assert mod.OPTIONAL_HEADER.DllCharacteristics==pe.OPTIONAL_HEADER.DllCharacteristics
assert mod.sections[-2].Name==codeName+b'\0' and mod.sections[-1].Name==varsName+b'\0' and len(mod.sections)==originalCount+2
for i in [1,4,5,6]:assert mod.get_data(sections[i],len(obj[i][1]))==obj[i][1]
assert len(mod.DIRECTORY_ENTRY_EXCEPTION)*12==mod.OPTIONAL_HEADER.DATA_DIRECTORY[3].Size
assert mod.OPTIONAL_HEADER.SizeOfImage==bss+stateSize
assert not any(s.IMAGE_SCN_MEM_EXECUTE and s.IMAGE_SCN_MEM_WRITE for s in mod.sections)
assert len(out)==diskSize+raw
for old,s in zip(pe.sections[4:],mod.sections[4:]):
 assert s.VirtualAddress==old.VirtualAddress and s.get_data()==old.get_data()
assert mod.OPTIONAL_HEADER.DATA_DIRECTORY[3].VirtualAddress==pd.VirtualAddress
assert mod.get_data(pd.VirtualAddress,pd.Misc_VirtualSize)==pe.get_data(pd.VirtualAddress,pd.Misc_VirtualSize)
print('FPS' if fpsOnly else 'XV-UI' if uiOnly else 'XV',sha(out),len(out),'bytes. RX',size,'state',len(obj[3][1]),'unwind',len(obj[6][1])//12)
output.write_bytes(out)
mapping.write_text(json.dumps(dict(symbols=named,targets=target,hash=sha(out),edits=mutations),indent=1))
