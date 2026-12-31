"""Fixed-seed additive stress fixture using real game samples and x64 event logs.
Measures clipping in an isolated layer, not captured in-game frames.
The atlases are never written to disk. CPU emulation only, no live process.
"""
import argparse, bz2, hashlib, json, math, struct
from pathlib import Path
import numpy as np
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_64
from unicorn.x86_const import UC_X86_REG_RSP,UC_X86_REG_R12,UC_X86_REG_R14,UC_X86_REG_RBP,UC_X86_REG_RBX,UC_X86_REG_RSI,UC_X86_REG_RIP,UC_X86_REG_R8
if not __debug__:raise SystemExit('Run with assertions enabled')
def atlas(exe,win):
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='3ce417f8c2d1a254f8b6bf4636d8143a4b3dc2a9e96e7f8e2a41ea2a343a1e57'
    data=win.read_bytes()
    assert hashlib.sha256(data).hexdigest()=='fef0c379e104e55e154aab12bd8dc8311846c568456f7d8bb1decb793f10e643'
    i=lambda p:struct.unpack_from('<I',data,p)[0]
    chunks={}
    pos=8
    while pos<len(data):
        chunks[data[pos:pos+4]]=pos+8
        pos+=i(pos+4)+8
    table=lambda k,j:i(chunks[k]+4+4*j)
    pos=table(b'TXTR',2)
    _,_,size,w,h,_,start=struct.unpack_from('<7I',data,pos)
    feat=bz2.decompress(data[start+12:start+size])
    assert struct.unpack_from('<4sHHI',feat,0)==(b'fioq',w,h,len(feat)-12)
    m=Uc(UC_ARCH_X86,UC_MODE_64)
    pe=pefile.PE(data=raw,fast_load=True)
    fn=pe.OPTIONAL_HEADER.ImageBase+0x2a5d507
    target=0x30000000
    m.mem_map(fn&~4095,0x1000)
    m.mem_write(fn,pe.get_data(0x2a5d507,0x282))
    m.mem_map(0x100000,0x10000)
    m.mem_map(0x200000,(len(feat)+4095)&~4095)
    m.mem_write(0x200000,feat)
    m.mem_map(target,w*h*4)
    for reg,val in ((UC_X86_REG_RSP,0x108000),(UC_X86_REG_R12,target),(UC_X86_REG_R14,0x200000),(UC_X86_REG_RBP,w),(UC_X86_REG_RBX,0xff000000),(UC_X86_REG_RSI,0x20000c)):
        m.reg_write(reg,val)
    m.emu_start(fn+0x4a,fn+0x249,timeout=60000000)
    assert m.reg_read(UC_X86_REG_RIP)==fn+0x249
    assert m.reg_read(UC_X86_REG_R8)==target+w*h*4
    assert m.reg_read(UC_X86_REG_RSI)==0x200000+len(feat)
    def sample(j):
        spr=table(b'SPRT',j)
        sx,sy,sw,sh,dx,dy,dw,dh,width,height,page=struct.unpack_from('<11H',data,i(spr+88))
        assert page==2 and sw==dw and sh==dh
        view=np.array([np.frombuffer(m.mem_read(target+((sy+row)*w+sx)*4,sw*4),dtype=np.uint8).reshape(dw,4) for row in range(sh)],dtype=np.float64)/255.
        return view,i(spr+48)-dx,i(spr+52)-dy
    return sample(737),sample(827)

def test(exe,win,trace):
    events=json.loads(trace.read_text('utf8'))
    (nova,x0,y0),(warning,wx,wy)=atlas(exe,win)
    # 160 x 160 ROI. Test the contribution of a red warning overlay at
    # half opacity on a neutral dark floor. This is a chosen visibility
    # probe, not a claim about real layer order, camera, bloom or gamma.
    size,center=160,80
    mask=np.zeros((size,size))
    mask[center-wy:center-wy+len(warning),center-wx:center-wx+warning.shape[1]]=warning[:,:,3]
    mask*=.5
    denom=mask.sum()
    assert denom>0
    tr=events['stock']['judgment']
    assert len(tr)==50
    life=int(tr[0][1][1])
    _,speed,_,delta,_=tr[1][1]
    assert life==15 and speed==8
    # Per-angle footprint from the runner's decoded holy nova, with
    # nearest sampling in world units and the stock orientation angles.
    Y,X=np.mgrid[-32:33,-32:33]
    parts=[]
    for j in range(16):
        angle=math.radians(tr[2+j*3][1][1])
        co,si=math.cos(angle),math.sin(angle)
        _,x,y,_,col,count=tr[4+j*3][1]
        assert count==1 and col==55295
        u=np.floor(X*co-Y*si+x0+.5).astype(int)
        v=np.floor(X*si+Y*co+y0+.5).astype(int)
        inside=(u>=0)&(v>=0)&(u<nova.shape[1])&(v<nova.shape[0])
        q=nova[v[inside],u[inside]]
        parts.append((x-750,y-600,co,si,X[inside],Y[inside],q[:,0]*q[:,3]))
    result=[]
    # Distinct deterministic hit positions, in game units, all on one tick.
    rng=np.random.default_rng(27687625)
    xy=rng.permutation(np.array([(x,y) for x in range(-36,37,12) for y in range(-36,37,12)]))
    for n in [1,10,24,40]:
        centers=xy[:n] if n>1 else np.array([[0,0]])
        samples=[]
        for frame in range(life):
            dist=frame*speed+delta*frame*(frame-1)*.5
            alpha=np.interp(frame/life,[0,.5,1],[1,.9,0])
            intensity=np.zeros((size,size))
            for x,y,co,si,ix,iy,weight in parts:
                xs=ix[None,:]+round(x+co*dist)+centers[:,0,None]+center
                ys=iy[None,:]+round(y-si*dist)+centers[:,1,None]+center
                valid=(xs>=0)&(ys>=0)&(xs<size)&(ys<size)
                np.add.at(intensity,(ys[valid],xs[valid]),np.broadcast_to(weight[None,:],valid.shape)[valid]*alpha)
            samples.append(intensity)
        for level in ['100','75','50','25','10']:
            rr=[int(events[level]['judgment'][4+j*3][1][4])&255 for j in range(16)]
            assert len(set(rr))==1
            red=24/255+np.stack(samples)*rr[0]/255
            peak=(red>=1).sum(axis=(1,2))
            visible=(np.minimum(1.,red+mask)-np.minimum(1.,red)).sum(axis=(1,2))/denom
            result.append(dict(targets=n,particles=16*n,pct=int(level),max_clipped=int(peak.max()),max_fraction=round(float(peak.max()/size/size),6),mean_warning=round(float(visible.mean()),6),min_warning=round(float(visible.min()),6)))
        assert all(result[j]['max_clipped']>=result[j+1]['max_clipped'] for j in range(-5,-1))
    return result
if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for name in ('original_exe','original_data','emissions_json'):cli.add_argument(name,type=Path)
    args=cli.parse_args()
    print(json.dumps(test(args.original_exe,args.original_data,args.emissions_json),indent=1))
