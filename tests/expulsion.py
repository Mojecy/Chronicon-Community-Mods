"""Run the real Expulsion colour stores and both submission sequences.
Leave all state in the CPU emulator. Do not start the game."""
import json,sys,struct,hashlib
from pathlib import Path
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_64
from unicorn.x86_const import *

base=0x140000000
here=Path(__file__).resolve().parent
root=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else here.parent/'render'
if not __debug__:raise SystemExit('Run with assertions enabled')
def run(which):
    info=json.loads((root/f'mapFx{which}.json').read_text())
    raw=(root/f'ChroniconFx{which}.exe').read_bytes()
    assert hashlib.sha256(raw).hexdigest()==info['hash']
    pe=pefile.PE(data=raw,fast_load=True)
    assert pe.OPTIONAL_HEADER.ImageBase==base
    m=Uc(UC_ARCH_X86,UC_MODE_64)
    m.mem_map(base,pe.OPTIONAL_HEADER.SizeOfImage)
    for section in pe.sections:m.mem_write(base+section.VirtualAddress,section.get_data())
    m.mem_map(0x100000,0x200000)
    def put(a,fmt,*v):m.mem_write(a,struct.pack('<'+fmt,*v))
    def read(a,fmt):return struct.unpack('<'+fmt,m.mem_read(a,struct.calcsize('<'+fmt)))
    va=lambda k:base+info['symbols'][k]
    put(va('imageBase'),'Q',base)
    put(va('fxLevels')+8,'BB',10,100)
    s=base+0x1634c60
    bp=0x210000
    src=bp+0x98
    for start in (0x1bd9,0x2088):
        for bright in (0xffffff,0x428df5):
            for flags in (0,1,0xcccccccc,0xffffffff):
                put(src,'dII',-1.,flags,99)
                for reg,value in ((UC_X86_REG_RSP,bp+0x448),(UC_X86_REG_RCX,0x111000),(UC_X86_REG_RDX,0x112000),(UC_X86_REG_R8,0x114000),(UC_X86_REG_R9,6)):
                    m.reg_write(reg,value)
                # Run the original prologue including all 15 RValue constructors.
                m.emu_start(s,s+0x215,count=2000)
                assert m.reg_read(UC_X86_REG_RIP)==s+0x215
                assert m.reg_read(UC_X86_REG_RBP)==bp
                assert m.reg_read(UC_X86_REG_RSP)==bp-0x100
                assert read(src,'dII')==(0.,flags,0xffffff)
                m.reg_write(UC_X86_REG_RSI,1)
                m.emu_start(s+0x726,s+0x761,count=64)
                if bright!=0xffffff:m.emu_start(s+0x7bf,s+0x7fa,count=64)
                assert read(src,'dII')==(bright,flags,0)
                m.emu_start(s+start,base+0x156a3f0,count=3000)
                assert m.reg_read(UC_X86_REG_RIP)==base+0x156a3f0
                assert read(src,'dII')==(bright,flags,0)
                argv,=read(m.reg_read(UC_X86_REG_RSP)+40,'Q')
                colour,=read(argv+56,'Q')
                v,f,k=read(colour,'dII')
                expected=sum(((((bright>>b)&255)*10+50)//100)<<b for b in (0,8,16))
                yield dict(template=which,site=hex(start),stock=f'{bright:06x}',prior=flags,passed=f'{int(v):06x}',flags=f,kind=k,expected=f'{expected:06x}',ok=(expected==v))

if __name__=='__main__':
    data=[x for j in range(4) for x in run(j)]
    print('matches',sum(x['ok'] for x in data),'of',len(data))
    print(data[0],data[2],data[4],data[6],sep='\n')
    assert len(data)==64 and all(x['ok'] and x['flags']==0 and x['kind']==0 for x in data)
