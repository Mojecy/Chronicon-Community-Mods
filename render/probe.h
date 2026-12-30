/* Delayed observations of actual back-buffer RGB, never copies of desktop
   content. Only counters go to disk. Map with DO_NOT_WAIT, never Flush. */
enum { PROBE_SLOTS=8, GRID_COLS=3, GRID_ROWS=3, GRID_W=64, GRID_H=4 };
typedef struct {
    ID3D11Texture2D *pixels;
    ID3D11Buffer *control;
    unsigned hasPixels,hasControl,serial,moving,subject,inner;
    unsigned origin,mask,wanted;
} Probe;
static struct {
    Probe ring[PROBE_SLOTS];
    unsigned format,width,height,next,serial;
    unsigned lastSerial,prior[GRID_ROWS*GRID_COLS],ready,disabled;
    unsigned read,changed,motion,motionChanged,centre,seen,missed,accepted,rejected,rejectedTiles;
    unsigned inner,innerChanged,failStreak;
    unsigned extra,extraChanged,eligible,verified,verifiedChanged,verifiedRaw;
    unsigned first,good,goodKnown,passed[9],queueOK,directOK,panOnly,innerHero,innerHeroActive;
} probes;
static void breakSamples(void){
    probes.ready=probes.failStreak=probes.goodKnown=0;
    // A stale staging copy from before a focus/room change should not
    // appear as a changed frame or a control failure in the next room.
    for(int i=0;i<PROBE_SLOTS;i++)probes.ring[i].hasPixels=probes.ring[i].hasControl=0;
}
static void forgetProbes(void){
    breakSamples();
    for(unsigned i=0;i<PROBE_SLOTS;i++){
        Probe *s=probes.ring+i;
        DROP(s->pixels);DROP(s->control);
        s->hasPixels=s->hasControl=0;
    }
    probes.width=probes.height=probes.format=probes.disabled=probes.ready=probes.next=0;
}
static void readProbe(ID3D11DeviceContext *c,Probe *s){
    D3D11_MAPPED_SUBRESOURCE m;
    if(s->hasPixels&&!s->inner){
        probes.goodKnown=0;
        probes.good=s->origin;
    }
    if(s->hasControl){
        if(ID3D11DeviceContext_Map(c,(ID3D11Resource*)s->control,0,D3D11_MAP_READ,
                                     D3D11_MAP_FLAG_DO_NOT_WAIT,&m)==S_OK){
            unsigned failed=*(unsigned*)m.pData;
            ID3D11DeviceContext_Unmap(c,(ID3D11Resource*)s->control,0);
            if(failed){++probes.rejected;probes.rejectedTiles+=failed;probes.failStreak++;}
            else {
                ++probes.accepted;probes.failStreak=0;
                probes.goodKnown=1;
                if(s->mask&512u)probes.queueOK++;else probes.directOK++;
                for(unsigned i=0;i<9;i++)if(s->mask&(1u<<i))probes.passed[i]++;
            }
        }else ++probes.missed;
        s->hasControl=0;
    }
    if(s->hasPixels){
        s->hasPixels=0;
        if(ID3D11DeviceContext_Map(c,(ID3D11Resource*)s->pixels,0,D3D11_MAP_READ,
                                      D3D11_MAP_FLAG_DO_NOT_WAIT,&m)!=S_OK){
            ++probes.missed;probes.ready=0;return;
        }
        int consecutive=probes.ready && s->serial==probes.lastSerial+1;
        unsigned different=0,mid=0;
        for(int i=0;i<GRID_COLS*GRID_ROWS;i++){
            unsigned hash=2166136261u;
            for(int j=0;j<GRID_H;j++){
                const unsigned *line=(const unsigned*)((BYTE*)m.pData+(i*GRID_H+j)*m.RowPitch);
                for(int x=0;x<GRID_W;x++)hash=(hash^(line[x]&0x00ffffffu))*16777619u;
            }
            unsigned diff=hash!=probes.prior[i];
            probes.prior[i]=hash;
            if(i==4)mid=diff;
            different+=diff;
        }
        ID3D11DeviceContext_Unmap(c,(ID3D11Resource*)s->pixels,0);
        if(consecutive){
            ++probes.read;
            probes.changed+=different!=0;
            if(s->inner){
                probes.extra++;
                probes.extraChanged+=different!=0;
                if(s->wanted)probes.eligible++;
                // A motion request can be rejected asynchronously. Credit
                // the pose only after its own control passed, never just
                // because the simulator scheduled a presentation.
                int used=s->moving&&(!(s->mask&511u)||(probes.goodKnown&&s->origin==probes.good));
                if(used){
                    ++probes.verified;
                    probes.verifiedChanged+=different!=0;
                    if(!(s->mask&511u))probes.panOnly++;
                    if(s->mask&1u){probes.innerHero++;probes.innerHeroActive+=mid;}
                }
            }
            if(s->moving){
                if(s->inner){++probes.inner;probes.innerChanged+=different!=0;}
                ++probes.motion;
                probes.motionChanged+=different!=0;
            }
            if(s->subject){++probes.seen;probes.centre+=mid;}
        }
        probes.lastSerial=s->serial;probes.ready=1;
    }
}
static void recordProbe(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,
                          Snapshot *s,ID3D11Buffer *gate,int motion,int subject,int inner,unsigned mask,int wanted){
    if(s->width<256||s->height<128)return;
    if(probes.format!=s->format||probes.width!=s->width||probes.height!=s->height){
        forgetProbes();
        probes.format=s->format;probes.width=s->width;probes.height=s->height;
    }
    if(probes.disabled)return;
    Probe *to=&probes.ring[probes.next];
    readProbe(c,to);
    if(!to->pixels){
        D3D11_TEXTURE2D_DESC desc={GRID_W,GRID_H*GRID_ROWS*GRID_COLS,1,1,s->format,
                                {1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
        if(FAILED(ID3D11Device_CreateTexture2D(d,&desc,0,&to->pixels))){probes.disabled=1;return;}
    }
    if(gate){
        if(!to->control){
            D3D11_BUFFER_DESC desc={4,D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0,0};
            ID3D11Device_CreateBuffer(d,&desc,0,&to->control);
        }
        if(to->control){
            ID3D11DeviceContext_CopyResource(c,(ID3D11Resource*)to->control,(ID3D11Resource*)gate);
            to->hasControl=1;
        }
    }
    for(unsigned y=0;y<GRID_ROWS;y++)for(unsigned x=0;x<GRID_COLS;x++){
        unsigned a=(x+1)*s->width/4-GRID_W/2;
        unsigned b=(y+1)*s->height/4-GRID_H/2;
        D3D11_BOX box={a,b,0,a+GRID_W,b+GRID_H,1};
        ID3D11DeviceContext_CopySubresourceRegion(c,(ID3D11Resource*)to->pixels,0,0,(x+GRID_COLS*y)*GRID_H,0,
                                                  (ID3D11Resource*)back,0,&box);
    }
    to->hasPixels=1;to->moving=motion;to->subject=subject;to->inner=inner;
    to->serial=++probes.serial;
    if(!inner)probes.first=to->serial;
    to->origin=probes.first;
    to->mask=mask;
    to->wanted=wanted;
    probes.next=(probes.next+1)%PROBE_SLOTS;
}
