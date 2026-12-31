"""Offline x64 quest tracker text height regression for the 1.63.2 HD UI.

Run with the generated UI EXE, generated data.win and stock locale/CN/quests.
Executes the runner UTF-8, wrap, font lookup and string-height code in Unicorn.
Memory allocation and deallocation are simulated, using a private font registry
with glyph records from the installed UI data file. No writes or game access.
"""
from pathlib import Path
import argparse, struct
from collections import Counter
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_64, UC_HOOK_CODE
from unicorn.x86_const import *

if not __debug__:
    raise SystemExit('Enable Python assertions')

def metrics(data):
    with data.open('rb') as f:
        def at(offset, fmt='I'):
            f.seek(offset)
            return struct.unpack('<'+fmt, f.read(struct.calcsize('<'+fmt)))
        p=8
        while True:
            name,size=at(p,'4sI')
            if name==b'FONT':break
            p+=8+size
        pos=at(p+12+4*16)[0]
        sx,sy,_,_,sdf,line,n=at(pos+32,'ffiiiii')
        assert (sx,sy,sdf,line,n)==(1.,1.,0,54,2632)
        glyphs=[at(ptr,'HhhhhhhhH') for ptr in at(pos+60,'I'*n)]
        assert not any(g[-1] for g in glyphs)
        assert sorted(glyphs)==glyphs
        return sx,sy,line,glyphs

def make_runner(exe,data):
    sx,sy,line,glyphs=metrics(data)
    pe=pefile.PE(data=exe.read_bytes(),fast_load=True)
    base=pe.OPTIONAL_HEADER.ImageBase
    assert base==0x140000000
    q=0x19f7300
    def value(off):
        src=q+off
        raw=pe.get_data(src,7)
        assert raw[:3]==b'\x48\x8d\x15'
        addr=src+7+struct.unpack_from('<i',raw,3)[0]
        num,flags,kind=struct.unpack('<dII',pe.get_data(addr,16))
        assert flags==kind==0
        return int(num)
    assert value(0x14c0)==value(0x1384)==660
    assert value(0x1756)==value(0x165c)==648
    assert value(0x173e)==-1
    m=Uc(UC_ARCH_X86,UC_MODE_64)
    def put(a,fmt,*values):
        m.mem_write(a,struct.pack('<'+fmt,*values))
    for s in pe.sections:
        addr=base+s.VirtualAddress
        content=s.get_data()
        m.mem_map(addr,(max(s.Misc_VirtualSize,len(content))+4095)&~4095)
        if content: m.mem_write(addr,content)
    font=0x610000
    registry=0x608000
    table=0x620000
    glyph=0x630000
    stack=0x6efff8
    text=0x680000
    stop=0x600010
    m.mem_map(0x600000,0x100000)
    put(0x14390ad58,'I',16)
    put(0x143dd28f8,'Q',registry)
    put(0x143dd2908,'I',17)
    put(registry+16*8,'Q',font)
    put(font+0x104,'iii ff',line,0,len(glyphs),sx,sy)
    put(font+0x28,'Q',table)
    for index,row in enumerate(glyphs):
        put(table+8*index,'Q',glyph+24*index)
        put(glyph+24*index,'HhhhhhhhH',*row)
    start=0x142a4b660
    alloc=0x1428c2bf0
    release=0x1428c3090
    heap=0x690000
    def mem(cpu,addr,size,ctx):
        nonlocal heap
        if addr==alloc:
            sz=cpu.reg_read(UC_X86_REG_RCX)
            cpu.reg_write(UC_X86_REG_RAX,heap)
            assert heap+sz<0x6c0000
            cpu.mem_write(heap,bytes(sz))
            heap+=(sz+15)&~15
    for addr in [alloc,release]:
        m.mem_write(addr,b'\xc3')
        m.hook_add(UC_HOOK_CODE,mem,begin=addr,end=addr)
    def measure(string,width):
        nonlocal heap
        heap=0x690000
        put(stack,'Q',stop)
        m.mem_write(text,string.encode('utf8')+bytes(8))
        for reg,v in [(UC_X86_REG_RSP,stack),(UC_X86_REG_RCX,text),
                      (UC_X86_REG_RDX,0xffffffff),(UC_X86_REG_R8,width)]:
            m.reg_write(reg,v)
        try:
            m.emu_start(start,stop,count=1000000)
        except Exception:
            print(repr(string),hex(m.reg_read(UC_X86_REG_RIP)))
            raise
        assert m.reg_read(UC_X86_REG_RIP)==stop and m.reg_read(UC_X86_REG_RSP)==stack+8
        return m.reg_read(UC_X86_REG_EAX)
    return measure

def run(exe,data,quests):
    height=make_runner(exe,data)
    labels=dict((k,v.strip('"')) for row in quests.read_text('utf-8-sig').splitlines()
                if '=' in row for k,v in [row.split('=',1)])
    assert labels['q_dlc3_5_objective1']==''
    assert labels['q_dlc3_5_nm']=='又回来了'
    assert labels['q_dlc1_2_nm']=='杀戮时间'
    checks=[('',648,0),(labels['q_dlc3_5_nm'],660,54),(labels['q_dlc1_2_nm'],660,54),
            ('0/1  '+labels['q_dlc1_2_objective1'],648,54),('0/1  '+labels['q_dlc3_5_objective2'],648,54),
            ('又回来了\n又回来了',660,108),('杀戮时间\n又回来了',648,108)]
    for s,w,h in checks:
        got=height(s,w)
        print('height',w,repr(s),got)
        assert h==got
    titles=Counter(height(s,660) for key,s in labels.items() if key.endswith('_nm'))
    measured={key:height(('0/1  ' if s else '')+s,648) for key,s in labels.items() if '_objective' in key}
    objectives=Counter(measured.values())
    print('titles',titles,'objectives',objectives)
    assert titles=={54:105}
    assert objectives=={0:5,54:193,108:1}
    for key,size in measured.items():
        if size!=54:
            print(key,labels[key.split('_objective')[0]+'_nm'],size)
        assert (size==0)==(not labels[key])
    print('PASS UTF-8, x64 text wrapping and string height using HD font 16')
if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for name in ('exe','data','quests'):
        cli.add_argument(name,type=Path)
    args=cli.parse_args()
    run(args.exe,args.data,args.quests)
