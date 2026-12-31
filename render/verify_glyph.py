"""Execute the actual plain-text glyph positioning instructions on synthetic
metrics, including the detached buff count and unscaled control cases."""
import sys, struct
from pathlib import Path
from itertools import product
from glyph_y import GLYPH_RVA, ORIGINAL, CORRECTED
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_64
from unicorn.x86_const import *

if not __debug__: raise ValueError('Enable assertions')
HERE = Path(__file__).resolve().parent
def check(path, ui):
    pe = pefile.PE(str(path), fast_load=True)
    # Start at the signed bearing load. Stop once both triangles are complete.
    code = pe.get_data(GLYPH_RVA-4, 0x2a52c98 - 0x2a52bab)
    assert code[4:].startswith(CORRECTED if ui else ORIGINAL)
    m = Uc(UC_ARCH_X86, UC_MODE_64)
    m.mem_map(0x10000, 0x6000)
    m.mem_write(0x10000, code)
    def xmm(r, v):
        m.reg_write(r, int.from_bytes(struct.pack('<f', v), 'little'))
    n = 0
    for x,y,s,bearing,pad,edge in product([1896, 0, -15.5], [790, 0, -10.5, 1234],
                               [0.25, 0.5, 1., 1.5], [0, -3, 18], [0, 2], [0.,.5]):
        for r,v in [(UC_X86_REG_RBX,0x11000),(UC_X86_REG_RSP,0x12000),
                    (UC_X86_REG_RDX,0x13000),(UC_X86_REG_RDI,0x14000)]:
            m.reg_write(r,v)
        m.mem_write(0x11006, struct.pack('<hhhhh', 28, 40, 0, 0, bearing))
        m.mem_write(0x14110, struct.pack('<fff',s,s,edge))
        for r,v in [(UC_X86_REG_XMM9,y),(UC_X86_REG_XMM7,pad),
                    (UC_X86_REG_XMM6,x),(UC_X86_REG_XMM8,edge)]:
            xmm(r,v)
        m.emu_start(0x10000,0x10000+len(code),count=64)
        assert m.reg_read(UC_X86_REG_RIP)==0x10000+len(code)
        def get(at): return struct.unpack('<f',m.mem_read(0x13000+at,4))[0]
        xx=x-pad*s-2*edge
        yy=(y+(bearing-pad)*s if ui else (y+bearing-pad)*s)-2*edge
        assert all(get(i)==xx for i in (12,108,132))
        assert all(get(i)==yy for i in (16,40,136))
        assert all(get(i)==xx+30*s+2*edge for i in (36,60,84))
        assert all(get(i)==yy+42*s+2*edge for i in (64,88,112))
        if (x,y,s,bearing,pad,edge)==(1896,790,.25,0,0,0.):
            print('stack edges',get(12),get(16),get(60),get(64))
        n+=1
    pe.close()
    print('PASS',path.name,n,'glyph positions','fixed' if ui else 'original')

if __name__=='__main__':
    if len(sys.argv)>1:
        check(Path(sys.argv[1]),False)
    for suffix in ('UI','','FPS','Fx0','Fx1','Fx2','Fx3'):
        check(HERE/('Chronicon'+suffix+'.exe'),suffix in ('','UI','Fx2','Fx3'))
