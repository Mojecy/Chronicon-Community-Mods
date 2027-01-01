"""Offline tooltip layout tests for local 1.63.2 UI builds.
Run original x64 width, GML measurement and outlined text scripts. Simulate
the object context, RValue helpers, string APIs and capture draw calls.
"""
from pathlib import Path
import struct,math,re,hashlib,json
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_64, UC_HOOK_CODE
from unicorn.x86_const import *

if not __debug__:
    raise SystemExit("Assertions required")
a=0x140000000
sp,ip,ax,cx,dx,r8,r9,x0,x2=UC_X86_REG_RSP,UC_X86_REG_RIP,UC_X86_REG_RAX,UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9,UC_X86_REG_XMM0,UC_X86_REG_XMM2
P=lambda fmt,*v:struct.pack('<'+fmt,*v)
I=lambda fmt,b:struct.unpack('<'+fmt,b)[0]
Q=lambda n:P('Q',n)
D=lambda v:P('dII',v,0,0)

def metrics(data,fid):
    with data.open('rb') as f:
        def at(offset, fmt='I'):
            f.seek(offset)
            return struct.unpack('<'+fmt, f.read(struct.calcsize('<'+fmt)))
        p=8
        while True:
            name,size=at(p,'4sI')
            if name==b'FONT':break
            p+=8+size
        pos=at(p+12+4*fid)[0]
        sx,sy,_,_,sdf,line,n=at(pos+32,'ffiiiii')
        assert sdf==0 and n>2500
        glyphs=[at(ptr,'HhhhhhhhH') for ptr in at(pos+60,'I'*n)]
        assert not any(g[-1] for g in glyphs)
        assert sorted(glyphs)==glyphs
        return sx,sy,line,glyphs

def make_runner(exe,data,fid):
    sx,sy,line,glyphs=metrics(data,fid)
    pe=pefile.PE(data=exe.read_bytes(),fast_load=True)
    base=pe.OPTIONAL_HEADER.ImageBase
    assert base==0x140000000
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
    put(0x14390ad58,'I',fid)
    put(0x143dd28f8,'Q',registry)
    put(0x143dd2908,'I',21)
    put(registry+fid*8,'Q',font)
    put(font+0x104,'iii ff',line,0,len(glyphs),sx,sy)
    put(font+0x28,'Q',table)
    for index,row in enumerate(glyphs):
        put(table+8*index,'Q',glyph+24*index)
        put(glyph+24*index,'HhhhhhhhH',*row)
    start=0x142a4ba50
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
                      (UC_X86_REG_RDX,0xffffffff),(UC_X86_REG_R8,width&0xffffffff),(UC_X86_REG_XMM3,0)]:
            m.reg_write(reg,v)
        try:
            m.emu_start(start,stop,count=1000000)
        except Exception:
            print(repr(string),hex(m.reg_read(UC_X86_REG_RIP)))
            raise
        assert m.reg_read(UC_X86_REG_RIP)==stop and m.reg_read(UC_X86_REG_RSP)==stack+8
        return m.reg_read(UC_X86_REG_EAX)
    return measure

class Script:
    # Pure interpreter of actual GML/YYC loops in the local native build.
    # Mock string, array, numeric and draw APIs with RValues. Compiled
    # string_height_actual_ext and draw_text_outline are both run.
    def __init__(self,exe,data,fid):
        source=exe.read_bytes()
        meta=json.loads(exe.with_name('map'+exe.stem[9:]+'.json').read_text())
        assert hashlib.sha256(source).hexdigest()==meta['hash']
        pe=pefile.PE(data=source,fast_load=True)
        self.measure=make_runner(exe,data,fid)
        glyph={g[0]:g[5] for g in metrics(data,fid)[3]}
        ratio={8:3,15:3,16:1,17:4,19:4.5}[fid]
        self.width=lambda s:math.ceil(sum(glyph.get(ord(c),0) for c in s)/ratio)
        self.line={8:14,15:14,16:54,17:14,19:14}[fid]
        vm=self.vm=Uc(UC_ARCH_X86,UC_MODE_64)
        vm.mem_map(a,(pe.OPTIONAL_HEADER.SizeOfImage+4095)&~4095)
        vm.mem_map(0x100000,0x300000)
        self.rd,self.wr,self.put,self.get=vm.reg_read,vm.reg_write,vm.mem_write,vm.mem_read
        self.ptr=lambda p:I('Q',self.get(p,8))
        self.num=lambda p:I('I',self.get(p,4))
        self.st={}
        self.ids={}
        self.idx=0x280000
        for sec in pe.sections:
            self.put(a+sec.VirtualAddress,sec.get_data())
        self.put(a+meta['symbols']['imageBase'],Q(a))
        self.tx=0x160000
        self.put(a+0x390ad58,P('I',fid))
        self.put(a+0x3aa6e78,Q(0x101000))
        self.put(0x101000,Q(0x102000))
        self.put(0x102008,Q(0x103000))
        self.put(0x104000,D(self.line))
        self.put(0x104010,D(1))
        self.put(a+0x3a16b68,P('I',1))
        self.put(a+0x3a95f20,P('I',2))
        # Compiled script-local constants are populated by the runner on launch.
        for off,s in [(0x3e19228,'\n'),(0x3e19218,' '),(0x3e19248,'\n'),(0x3e19238,' '),(0x3e60218,''),(0x3e60228,'\n'),(0x3e60208,' ')]:
            self.store(a+off,s)
        self.ids={0x3a91c30:'string_hash_to_newline',0x3a1bb68:'string_pos',0x3a1bcc8:'string_length',
                  0x3a1bac8:'string_copy',0x3a16b88:'string_width',0x3a1bcb8:'string_char_at',
                  0x3a97440:'string_delete',0x3a97430:'draw_text_ext_transformed',
                  0x3a1cbb8:'floor',0x3a1c498:'round',0x3a95f00:'string_width_ext'}
        for ix in self.ids:self.put(a+ix,P('I',ix))
        targets=(0x116dc0,0x116e60,0x116f90,0x117110,0x117750,0x118d70,0x11d040,0x11d260,0x127d80,
                0x2898ea0,0x2899240,0x289a870,0x289a9e0,0x289b190,0x28bd810,0x28bd8c0,0x28c01c0,
                0x28c0600,0x28ce7d0,0x29308d0,0x2ce7058,0x2ce7378)
        for addr in [a+v for v in targets]+[0x103000]:
            self.put(addr,b'\xc3')
            vm.hook_add(UC_HOOK_CODE,self.hook,begin=addr,end=addr)
        self.idx0=self.idx
    def val(self,p):
        kind=self.num(p+12)&0xffffff
        if kind==0:return I('d',self.get(p,8))
        if kind==1:return self.st[self.ptr(p)]
        if kind==5:return None
        if kind==7:return I('i',self.get(p,4))
        if kind==10:return I('q',self.get(p,8))
        if kind==13:return I('d',self.get(p,8))
        raise ValueError(hex(p),hex(kind))
    def store(self,p,v):
        if isinstance(v,str):
            self.idx+=32
            assert self.idx<0x370000
            self.st[self.idx]=v
            self.put(p,P('QII',self.idx,0,1))
            bs=v.encode('utf8')
            self.put(self.idx,P('QII',self.tx,2,len(bs)))
            self.put(self.tx,bs+b'\0');self.tx+=len(bs)+1
            assert self.tx<0x27ff00
        else:self.put(p,D(v))
    def hook(self,vm,addr,length,_):
        fn=addr-a
        rd=self.rd; rsp=rd(sp); ret=self.ptr(rsp)-a
        v=self.val
        c,d,e,g=map(rd,[cx,dx,r8,r9])
        result=c
        if addr==0x103000:
            assert d in (1,2)
            result=0x104000+(d-1)*16
        elif fn==0x2ce7378:
            assert d==16 and e<128
            self.put(c,P('QII',0,0,5)*e)
        elif fn in [0x2ce7058,0x28bd810,0x28bd8c0,0x29308d0]:pass
        elif fn==0x116e60:self.put(c,P('QII',0,0,5))
        elif fn in (0x116dc0,0x116f90,0x117110):self.put(c,bytes(self.get(d,16)))
        elif fn==0x2898ea0:
            assert d<1024
            self.put(c,P('QII',0x120000,0,2))
            self.put(0x120000,Q(0x120000)+Q(0x125000))
            self.put(0x120024,P('I',1024))
            result=0x125000+d*16
        elif fn in (0x289a870,0x289a9e0):result=int(v(c))
        elif fn==0x2899240:result=int(bool(v(c)))
        elif fn==0x289b190:self.wr(x0,I('Q',P('d',float(v(c)))))
        elif fn==0x28ce7d0:
            left,right=v(c),v(d)
            result=int(left>right)-int(left<right)
        elif fn in (0x118d70,0x11d040,0x11d260,0x127d80):
            left,right=v(c),v(d)
            self.store(c,{0x118d70:lambda:left+right,0x11d040:lambda:left-right,0x11d260:lambda:left*right,0x127d80:lambda:left/right}[fn]())
        elif fn==0x28c0600:
            key=self.ids[self.num(rsp+40)]
            pp=self.ptr(rsp+48)
            args=[v(self.ptr(pp+8*j)) for j in range(g)]
            val=args[0]
            if self.trace:print(hex(ret),key,repr(args)[:135])
            if key=='string_hash_to_newline':out=val.replace('#','\n')
            elif key=='string_pos':out=args[1].find(val)+1
            elif key=='string_length':out=len(val)
            elif key=='string_copy':out=val[max(0,int(args[1])-1):max(0,int(args[1])-1)+max(0,int(args[2]))]
            elif key=='string_delete':
                pos=max(0,int(args[1])-1); out=val[:pos]+val[pos+max(0,int(args[2])):]
            elif key=='string_char_at':out=val[int(args[1])-1] if 0<args[1]<=len(val) else ''
            elif key=='round':out=round(val)
            elif key=='floor':out=math.floor(val)
            elif key=='string_width_ext':out=self.measure(val,int(args[2]))
            elif key=='string_width':
                out=max([self.width(z) for z in val.split('\n')])
            elif key=='draw_text_ext_transformed':
                if ret in (0x768662,0x764847):self.lines.append(args)
                out=0
            else:raise ValueError(key)
            self.store(e,out)
            result=e
        else:raise ValueError(hex(fn),hex(ret))
        self.wr(ax,result&0xffffffffffffffff)
    def call(self,fn,args):
        stk=0x3efff8
        app=0x110000
        out=0x113000
        self.put(stk-0x2000,b'\0'*0x2400)
        self.put(stk,Q(0x10f000))
        self.put(stk+40,Q(app))
        self.put(out,P('QII',0,0,5))
        for i,x in enumerate(args):
            self.put(app+i*8,Q(app+128+i*16))
            self.store(app+128+i*16,x)
        for reg,m in [(sp,stk),(cx,0x101000),(dx,0x101000),(r8,out),(r9,len(args))]:
            self.wr(reg,m)
        try:self.vm.emu_start(a+fn,0x10f000,count=4500000)
        except Exception:
            print(hex(self.rd(ip)-a),args[:4]);raise
        assert self.rd(ip)==0x10f000,(hex(self.rd(ip)-a),args[:4])
        assert self.rd(sp)==stk+8
        return self.val(out)
    def run(self,s,limit=200,trace=False):
        self.trace=trace
        self.lines=[]
        self.idx=self.idx0; self.tx=0x161000
        self.height=self.call(0x1c885f0,[s,limit])
        self.call(0x7667e0,[4,100,s,0xd2f2ff,1,limit])
        return self.height,self.lines

    def panel(self,s,width,at=0xca5081,kind=0):
        self.trace=False
        self.idx=self.idx0;self.tx=0x161000
        stk,app,out=0x3eff00,0x110000,0x113000
        self.put(stk+32,Q(0x3a95f00)+Q(app))
        self.put(out,P('QII',0,0,5))
        for i,x in enumerate((s,-1,width)):
            self.put(app+i*8,Q(app+128+i*16))
            self.store(app+128+i*16,x)
        if kind in (7,10):
            self.put(app+160,P('qII',width,0,kind))
        for reg,v in [(sp,stk),(cx,0x101000),(dx,0x101000),(r8,out),(r9,3)]:
            self.wr(reg,v)
        self.vm.emu_start(a+at,a+at+5,count=300000)
        assert self.rd(ip)==a+at+5 and self.rd(sp)==stk and self.rd(ax)==out
        return self.val(out)

def verify_calls(pe,sites,target):
    # Every string_width_ext ID load and its call in this build, including
    # the adjacent pair using different registers. No global detour.
    code=pe.sections[0]
    raw=code.get_data()
    found=set()
    for m in re.finditer(rb'\x8b[\x05\x0d]',raw):
        p=m.start()
        at=code.VirtualAddress+p
        if at+6+struct.unpack_from('<i',raw,p+2)[0]!=0x3a95f00:continue
        assert raw[p+10:p+16]==bytes.fromhex('41b903000000')
        candidates=[]
        for d in (26,27,29,34,35,40):
            if raw[p+d]!=0xe8:continue
            dest=at+d+5+struct.unpack_from('<i',raw,p+d+1)[0]
            if dest in (0x28c0600,target):candidates.append((at+d,dest))
        assert len(candidates)==1
        pos,dest=candidates[0]
        assert dest==(target if pos in sites else 0x28c0600)
        found.add(pos)
    assert len(found)==125 and set(sites)<=found
    assert set(sites).isdisjoint({0xc3812f,0xc38180,0xc5c937,0xc5de1a,0xd02049,0xd02ade})

def verify_metrics(fid,data):
    header,name=('tooltip.h','3x') if fid in (8,15) else ('flow.h',str(fid))
    table=Path(__file__).with_name(header).read_text(encoding='utf8')
    digits=re.search('advance'+name+r'\[95\]=\{([^}]+)\}',table)[1]
    adv=list(map(int,digits.split(',')))
    assert len(adv)==95
    glyphs=metrics(data,fid)[3]
    for c,_,_,_,_,step,*_ in glyphs:
        predicted=(adv[c-32] if 32<=c<127 else adv[16] if 0xa3<=c<=0xa5
                   else adv[ord('W')-32] if c in (0xbd,0x2014) else 36)
        assert predicted==step,(fid,c,predicted,step)
    return len(glyphs)

def check(t,s,cap,at=0xca5081):
    text=s.replace('#','\n')
    w=t.panel(text,cap,at)
    h,rows=t.run(text,cap)
    rendered=[r[2] for r in rows]
    assert ''.join(rendered)==text,(text,rendered)
    assert h==len(rows)*t.line,(text,h,rows)
    for i,r in enumerate(rows):
        assert r[1]==100+i*t.line and r[4]==cap
        assert t.width(r[2].rstrip())<=w,(s,cap,w,r[2])
    return w,rendered

def verify(exe,data,cn,previous=None):
    import gc
    from tooltip_sites import TIP_SITES
    def labels(name):
        return dict(re.findall(r'^([^=\n]+)="([^"]*)"',(cn/name).read_text(encoding='utf-8-sig'),re.M))
    dlc=labels('dlc')
    assert dlc['blessing_name_63']=='超凡冲刺'
    sample=dlc['blessing_desc_63'].replace('AMOUNT','100')
    assert sample.endswith('持续7秒.')
    sites=[v for group in TIP_SITES.values() for v in group]
    assert len(sites)==len(set(sites))==90 and 0xca5081 in sites
    names=['UI','','Fx2','Fx3']
    if previous:
        before=Script(previous,data,8)
        width=before.panel(sample,248)
        h,old=before.run(sample,248)
        assert width==212 and before.width(old[0][2])==246 and old[1][2]=='秒.'
        print('RC5',width,old[0][2],old[1][2])
        del before
        gc.collect()
    for suffix in names:
        linked=exe.parent/('Chronicon'+suffix+'.exe')
        pe=pefile.PE(data=linked.read_bytes(),fast_load=True)
        meta=json.loads(linked.with_name('map'+suffix+'.json').read_text())
        verify_calls(pe,sites,meta['symbols']['uiTipWidth'])
        for rva in (0xcf01d7,0xcf0345):
            assert pe.get_data(rva,6)==bytes.fromhex('41b835000000')
        del pe
        t=Script(linked,data,8)
        assert t.measure(sample,248)==212 and t.measure(sample,-1)==262
        for at in sites:
            assert t.panel(sample,248,at)==248,hex(at)
            assert t.panel('持续 7 秒',248,at)==t.width('持续 7 秒')
        for kind in (7,10):
            assert t.panel(sample,248,kind=kind)==248
        width,rows=check(t,sample,248)
        assert rows==[sample[:-5],sample[-5:]] and rows[1]=='持续7秒.',rows
        assert width==248
        # 21 full-size CJK characters require 252 units, between the
        # former 268-unit measure and the actual 247-unit column.
        test='中'*21
        assert t.run(test,268)[0]==14 and check(t,test,247,0xcf0243)[1]==['中'*20,'中']
        print('PASS',linked.name,len(sites),'sites, plunder inset, sample',width,rows)
        del t
        gc.collect()
    n=0
    for fid in (8,15,17,19):
        n+=verify_metrics(fid,data)
        t=Script(exe,data,fid)
        for cap in (40,80,120,174,200,247,248,254,300,384):
            for text in (sample,sample.replace('100','10'),sample.replace('7秒','12.5秒'),
                         '标题\n'+sample,'增益 15%\n\n持续7秒.','全'*36):
                check(t,text,cap)
        for text,lim in [(sample,39),(sample,385),(sample,999),(sample,-1),
                         ('Long English label with spaces 25% '*4,80),('移速\n移速',248)]:
            assert t.panel(text,lim)==t.measure(text,lim)
        del t
        gc.collect()
    t=Script(exe,data,16)
    assert t.panel(sample,248)==t.measure(sample,248)
    del t
    gc.collect()
    print('PASS',n,'HD glyphs, narrow and wide columns, line breaks and fallbacks')
    t=Script(exe,data,8)
    rows=[s for k,s in dlc.items() if k.startswith(('blessing_desc_','curse_desc_'))]
    assert len(rows)==89
    for value in ('7','25','100'):
        for s in rows:check(t,s.replace('AMOUNT',value).replace('NUM',value),248)
    print('PASS',len(rows),'blessing/curse descriptions with three sample amounts')
    # Stress mixed scripts using localized strings as plain input. This
    # does not simulate the renderer for rich text or a complete screen.
    total=0
    for pack in ('skills','items','enchants','mastery','buffs','dlc','interface','menu','quests'):
        texts=[v.replace('AMOUNT','100').replace('NUM','100') for v in labels(pack).values()
               if re.search('[一-鿿]',v) and 18<=len(v)<=90 and v[-1]!='#']
        for text in texts:
            s=text.replace('#','\n')
            # Trailing whitespace has no ink. Some explicit lines are
            # untranslated tokens and use the original word wrapping.
            extent=max(t.width(part.rstrip()) for part in s.split('\n')
                       if re.search('[一-鿿]',part))
            assert t.panel(s,248)>=min(extent,248),(pack,s,extent)
        for text in texts[::max(1,len(texts)//12)][:12]:
            check(t,text,248)
        total+=len(texts)
    print('PASS',total,'localized width samples across nine files')

if __name__=='__main__':
    import argparse
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data',type=Path)
    cli.add_argument('cn',type=Path)
    cli.add_argument('--previous',type=Path,help='Optional local RC5 ChroniconUI.exe with adjacent mapUI.json')
    args=cli.parse_args()
    verify(Path(__file__).with_name('ChroniconUI.exe'),args.data,args.cn,args.previous)
