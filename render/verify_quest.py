"""CPU test of questTrackerRefresh in each linked UI executable.
Run after linking UI, UI+motion and both corresponding FX templates.
Only local build products are read. Use synthetic RValues for strings, with
fixture text heights and no graphics, character, process or save access.
"""
from pathlib import Path
from hashlib import sha256
from itertools import product
import json, struct
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_64, UC_HOOK_CODE
from unicorn.x86_const import *
if not __debug__: raise RuntimeError('Assertions required')
here=Path(__file__).resolve().parent
Q=0x19f7300
# Expected files with just the quest fix reverted. RC6 changes the UI
# templates independently, so also compare the restored script with RC2.
oldhash={
 'UI':'4f27f9f0b1d6e61f3ffe282cfefcda7c3540c3d937e6cdc8c8980fd8f3083d9c',
 '':'ee84091613b1ba1188cbc7bdb038f1414a77e6f67daf08601687f443e01415ff',
 'Fx2':'0b036545da5ee9f5e25b982b029ba99badd545d08afe7fbc8f7a470df3f7eff6',
 'Fx3':'de30567512789d7a233b46bb4d2ed530665f8f7c62e19702b6b0c159be65dffe'}
def exercise(raw,old):
    pe=pefile.PE(data=raw,fast_load=True)
    base=pe.OPTIONAL_HEADER.ImageBase
    q=base+Q
    vm=Uc(UC_ARCH_X86,UC_MODE_64)
    vm.mem_map(base,(pe.OPTIONAL_HEADER.SizeOfImage+4095)&~4095)
    for s in pe.sections:
        if s.SizeOfRawData:vm.mem_write(base+s.VirtualAddress,s.get_data())
    sp=0x208000
    bp=sp+0x100
    vm.mem_map(0x200000,0x10000)
    rd,wr=vm.reg_read,vm.reg_write
    def load(p,fmt='Q'):
        return struct.unpack('<'+fmt,vm.mem_read(p,struct.calcsize('<'+fmt)))[0]
    def real(p,x):
        vm.mem_write(p,struct.pack('<dII',x,0,0))
    def val(p):
        k=load(p+12,'I')
        assert k in [0,7],(hex(p),k)
        return load(p,'i' if k==7 else 'd')
    def args(n,select=None):
        assert rd(UC_X86_REG_R9)==n
        p=load(sp+0x20)
        return [val(load(p+i*8)) for i in (range(n) if select is None else select)]
    title,body=501,502
    measures=[]
    draws=[]
    surfaces=[]
    def intercept(vm,addr,size,user):
        site=addr-q
        # RValues 501 and 502 stand for title and objective. The empty
        # predicate returns the native bool in AL before MOVZX EBX,AL.
        if site==0x13c4:
            wr(UC_X86_REG_RAX,int(bodyh!=0))
            real(bp+0x238,0)
            wr(UC_X86_REG_RIP,q+0x13e4)
            return
        if site in [0x1348,0x148e,0x1613,0x1724,0x14fd,0x1793]:
            a=load(sp+0x28)
            token=val(load(a))
            assert token in (title,body)
            ret=rd(UC_X86_REG_R8)
            if site in (0x14fd,0x1793):
                assert val(load(a+8))==-1
                assert val(load(a+16))==(660 if token==title else 648)
                measures.append(token)
                real(ret,titleh if token==title else bodyh)
            else:real(ret,token)
            wr(UC_X86_REG_RAX,ret)
        elif site in [0x13b7,0x168f]:
            x,y,token,_,alpha,width=args(6)
            assert (x,token,alpha,width)==((36,title,1,660) if site==0x13b7 else (44,body,1,648)),args(6)
            draws.append((token,y))
        elif site==0x2811:surfaces.append(args(3)[1:])
        elif site==0x295e:surfaces.append(args(6,(2,3)))
        elif site!=0x27f1:raise AssertionError(hex(site))
        wr(UC_X86_REG_RIP,addr+size)
    for pos in [0x13c4,0x1348,0x148e,0x1613,0x1724,0x14fd,0x1793,0x13b7,0x168f,0x2811,0x295e,0x27f1]:
        vm.hook_add(UC_HOOK_CODE,intercept,begin=q+pos,end=q+pos)
    def run(start,end):
        vm.emu_start(q+start,q+end,count=4000)
        assert rd(UC_X86_REG_RIP)==q+end and rd(UC_X86_REG_RSP)==sp
    def case(rows):
        nonlocal titleh,bodyh
        vm.mem_write(sp,b'\0'*0x600)
        for reg,x in [(UC_X86_REG_RBP,bp),(UC_X86_REG_RSP,sp),(UC_X86_REG_RDI,0),(UC_X86_REG_R13,0)]:wr(reg,x)
        # Use original tracker offsets for heading, inset, and row arithmetic.
        run(0x59d,0x5a8)
        run(0x65f,0x670)
        run(0x9d0,0x9de)
        y=74
        for titleh,bodyh in rows:
            assert val(bp-0x40)+val(bp+0x80)==y
            draws.clear(); measures.clear()
            real(bp+0xa0,title)
            real(bp+0x60,body)
            run(0x12c5,0x17c1)
            assert draws==[(title,y)]+([(body,y+titleh+3)] if bodyh else [])
            assert measures==([body] if old and not bodyh else [title,body])
            y+=(titleh+3 if bodyh or not old else 0)+bodyh+28
        surfaces.clear()
        vm.mem_write(bp+0x1d0,struct.pack('<Q',sp+0x500))
        run(0x2774,0x2816)
        run(0x2867,0x2963)
        assert surfaces==[[720,y],[720,y]],(surfaces,y)
        return int(120+y)
    titleh=bodyh=0
    # q_dlc1_2 followed by q_dlc3_5 (objective1 is empty). 120 px top banner.
    bottom=case([(54,54),(54,0)])
    assert bottom==(361 if old else 418),bottom
    if old:return bottom,1
    count=0
    for n in range(1,6):
        for heights in product([0,54,108],repeat=n):
            rows=[(54,b) for b in heights]
            assert case(rows)==194+sum(85+b for b in heights)
            count+=1
    for b in [0,54,108]:
        assert case([(108,b),(54,54)])==194+139+b+139
        count+=1
    return bottom,count
for suffix,original in oldhash.items():
    raw=(here/f'Chronicon{suffix}.exe').read_bytes()
    meta=json.loads((here/f'map{suffix}.json').read_text())
    assert sha256(raw).hexdigest()==meta['hash']
    old=bytearray(raw)
    off=pefile.PE(data=raw,fast_load=True).get_offset_from_rva(Q)
    assert sha256(raw[off:off+0x2c6f]).hexdigest()=='5d74d2159da3646588729897d445d0044f1956d0eb1b389ddee747a3ddc3367b'
    old[off+0x13f3:off+0x13fb]=bytes.fromhex('84db0f8499020000')
    old[off+0x1531:off+0x1539]=bytes.fromhex('c74424604a000000')
    assert sha256(old).hexdigest()==original
    assert sha256(old[off:off+0x2c6f]).hexdigest()=='c371d4383ed08164c618f45769618f27fabdd0b5986f49995b65fe03423a575c'
    before,_=exercise(bytes(old),True)
    after,n=exercise(raw,False)
    print('PASS',suffix or 'Both','RC2 script',before,'current',after,'additional layouts',n)
