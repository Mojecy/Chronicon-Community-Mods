"""Build small forward-only deltas. Inputs and local game copies never enter a release."""
import argparse,gzip,hashlib,io,struct,sys
from pathlib import Path
import numpy as np
from dataclasses import dataclass

HERE=Path(__file__).resolve().parent
ORIGINAL='3ce417f8c2d1a254f8b6bf4636d8143a4b3dc2a9e96e7f8e2a41ea2a343a1e57'
STOCK_DATA='fef0c379e104e55e154aab12bd8dc8311846c568456f7d8bb1decb793f10e643'
UI_DATA='83f8d8f65ed2fe9a71d3ae28368952290d949861f2fa6b8681342b18de52860a'
UI_EXE='5ed988a8f5bba1d0736a3d8ff78e89cae78e7067d481a215da4ebec74c8d2501'
def sha(buf):return hashlib.sha256(buf).hexdigest()
def u(buf,k):return struct.unpack_from('<I',buf,k)[0]
def font_offsets(buf):
    return list(struct.unpack_from('<%dI'%u(buf,522376),buf,522380))

class Delta:
    def __init__(self,source,target):
        self.a=source;self.b=target;self.pos=0;self.ops=[]
    def inherited(self,start,stop,exact=False):
        size=stop-self.pos
        assert 0<=start and 0<size<=len(self.a)-start
        # Copy all identical blocks. Otherwise store only the signed
        # byte differences (mod 256) over the local player's bytes.
        for j in range(0,size,131072):
            n=min(131072,size-j)
            orig=self.a[start+j:start+j+n];new=self.b[self.pos:self.pos+n]
            same=orig==new
            if exact:assert same
            payload=b'' if same else (np.frombuffer(new,'u1')-np.frombuffer(orig,'u1')).tobytes()
            self.ops.append((0 if same else 1,start+j,n,payload))
            self.pos+=n
    def added(self,stop):
        assert self.pos<stop<=len(self.b)
        self.ops.append((2,0,stop-self.pos,self.b[self.pos:stop]))
        self.pos=stop
    def pair(self,start,n,stop):
        self.inherited(start,min(self.pos+n,stop))
        if self.pos<stop:self.added(stop)
    def resources(self):
        assert sha(self.a)==STOCK_DATA and sha(self.b)==UI_DATA
        old=font_offsets(self.a)+[956480]
        new=font_offsets(self.b)+[1249072]
        assert len(old)==15 and len(new)==21
        self.pair(0,old[0],new[0])
        for i in range(14):
            self.pair(old[i],old[i+1]-old[i],new[i+1])
        self.added(new[-1]) # new font tables only
        self.inherited(956480,2462112)
        self.pair(2169520,8128,2470256)
        self.pair(2177648,2280780-2177648,2573404)
        self.inherited(2280780,2573404+3220808-2280780,True) # stock strings
        self.added(3513600) # four added font names and alignment
        self.inherited(3220864,3514112)
        self.inherited(3221376,62493408,True) # original 14 texture pages
        self.added(67595776) # generated monochrome font atlas and padding
        self.inherited(62200672,67598924) # audio offset table, no samples
        self.inherited(62203820,len(self.b),True) # every original audio payload
    def binary(self):
        assert sha(self.a)==ORIGINAL
        def sections(buf):
            pe=u(buf,60)
            count=struct.unpack_from('<H',buf,pe+6)[0]
            start=pe+24+struct.unpack_from('<H',buf,pe+20)[0]
            return [struct.unpack_from('<8sxxxx xxxx II',buf,start+40*i) for i in range(count)]
        x=sections(self.a);y=sections(self.b)
        assert len(x)==8 and len(y) in (9,10,11)
        if len(y)==9:assert sha(self.b)=='f8d4984c676d8ecf1e5469749d243de73d699325751e1ed28dbc82bf495472c0'
        self.inherited(0,x[0][2])
        for i,(title,size,off) in enumerate(x):
            assert y[i][0]==title and self.pos==y[i][2]
            self.inherited(off,self.pos+size,exact=i>=4)
            assert size<=y[i][1]
            if size<y[i][1]:
                assert title.startswith(b'.pdata')
                self.added(self.pos+y[i][1]-size)
        assert self.pos==y[len(x)][2] and len(self.b)-self.pos<512000
        self.added(len(self.b)) # linker-produced code and readonly constants
    def save(self,file):
        assert self.pos==len(self.b)
        msg=io.BytesIO()
        msg.write(struct.pack('<IIII',0x314d4843,len(self.a),len(self.b),len(self.ops)))
        for k,pos,size,payload in self.ops:
            msg.write(struct.pack('<III',k,pos,size))
            msg.write(payload)
        raw=gzip.compress(msg.getvalue(),compresslevel=9,mtime=0)
        file.write_bytes(raw)
        print(file.name,len(raw),'bytes. Target',sha(self.b), 'ops',len(self.ops))
        return sha(self.b)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('clean_exe',type=Path)
    parser.add_argument('clean_data',type=Path)
    parser.add_argument('new_data',type=Path)
    parser.add_argument('--ui-data-only',action='store_true')
    args=parser.parse_args()
    assert __debug__
    build=HERE/'pieces';build.mkdir(exist_ok=True)
    def data():
        d=Delta(args.clean_data.read_bytes(),args.new_data.read_bytes())
        d.resources();d.save(build/'atlas.gz')
    data()
    if args.ui_data_only:return
    clean=args.clean_exe.read_bytes()
    hashes=[ORIGINAL]
    for key,suffix in [('motion','FPS'),('ui','UI'),('both','')]:
        d=Delta(clean,(HERE/'render'/('Chronicon'+suffix+'.exe')).read_bytes())
        if key=='ui':assert sha(d.b)==UI_EXE
        d.binary();hashes.append(d.save(build/(key+'.gz')))
    assert len(set(hashes))==4
    cs='namespace ChroniconCommunity { internal static class Catalog {\n'
    cs+='internal static readonly string[] Exe = new string[] { '+', '.join('"'+x+'"' for x in hashes)+' };\n'
    cs+='internal static readonly string[] Data = new string[] { "'+STOCK_DATA+'", "'+UI_DATA+'" };\n} }\n'
    (HERE/'installer'/'Catalog.cs').write_text(cs,encoding='ascii')
if __name__=='__main__':
    if not __debug__:raise RuntimeError('Assertions must be enabled')
    main()
