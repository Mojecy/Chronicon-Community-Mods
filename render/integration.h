
/* Win64 runner declarations are resolved to the version-checked original
   functions when building the executable. There is no runtime patch loader. */
extern void *playerDraw(void*,void*,void*,int,void*);
extern void *lightingDraw(void*,void*,void*,int,void*);
extern void *drawNameTag(void*,void*,void*,int,void*);
extern void *drawBar(void*,void*,void*,int,void*);
extern void drawScene(void*,float,float);
extern void flushBatch(void);
extern void *drawGUI(void*,void*,void*,int,void*);
extern void nativePresent(void);
extern void checkPresent(HRESULT);
static BYTE *imageBase;
static BYTE *image(void){
    if(!imageBase)imageBase=(BYTE*)GetModuleHandleW(NULL);
    return imageBase;
}
#define ADDR(type,rva) (*(type*)(image()+(rva)))
#define FOLLOW_DIALOGUE
#include "flow.h"
#define DEVICE ADDR(ID3D11Device*,0x3dd23b0)
#define CTX ADDR(ID3D11DeviceContext*,0x3dd23c0)
#define CHAIN ADDR(IDXGISwapChain*,0x3dd2400)
#define WINDOW ADDR(HWND,0x3dd2550)
static Camera cam,last;
static int views,valid,saved,history;
#include "clock.h"
static Timeline cycle;
static int players,prepared,hud,stage,insideView;
static unsigned int retry;
static struct {
    unsigned layers,misses,masks,primitives,illuminated,earlyBars,slow,peak,focusLost;
    unsigned observed,deltaPresent,deltaRefresh,early,steady,late;
    int statsReady;
    long long returned,lastSync,deltaTime;
    UINT lastPresent,lastRefresh;
    unsigned buckets[128],gaps;
} diag;
static long long frequency;
static unsigned stepNumber,submitted,drawn,moving,dropped;
static float mag(float n){return n<0?-n:n;}
static int enabled(void){
    // Preserve the other timing options and the game's frameskip path.
    int mode=ADDR(int,0x38fe668);
    return (mode==1 || mode==3) && ADDR(BYTE,0x3900369) &&
        ADDR(int,0x3900380)==60 && ADDR(int,0x3dc1d20)!=1 &&
        // Restart/nonblocking preferences are for nativePresent only.
        // A subframe must never cancel a previous queued subframe.
        cycle.rate && cycle.rate==refreshRate(ADDR(float,0x3900388)) &&
        DEVICE && CTX && CHAIN && WINDOW && GetForegroundWindow()==WINDOW && !IsIconic(WINDOW);
}
#include "actors.h"
// Only the five verified draw_clear_alpha(c_black,1) calls in Draw 77.
// GM clears the reusable bloom surface outside Draw(). Mirror that clear
// once, before the first dependent draw, including when a surface repeats.
UiValue *sampleClear(void *self,void *other,UiValue *out,int n,unsigned fn,UiValue **argv){
    UiValue *v=dispatch(self,other,out,n,fn,argv);
    if(mirror.context&&mirror.calls&&!mirror.failed){
        if(n==2&&argv&&coordinate(argv[0])==0&&coordinate(argv[1])==1)mirror.cleared=1;
        else mirror.failed=4;
    }
    return v;
}
static void selectRate(void);
void sampleScene(void *args,float w,float h){
    // The runner leaves its applied camera in manager.current until Draw ends.
    BYTE *camera=ADDR(BYTE*,0x3dc7f90);
    forgetPlayer();discardOverlay();discardReplay();
    players=prepared=0;
    views++;
    valid=0;
    if(views==1 && camera && w>=16 && h>=16 && w<65536 && h<65536){
        cam.x=*(float*)(camera+0x188);cam.y=*(float*)(camera+0x18c);
        cam.w=w;cam.h=h;
        cam.id=*(int*)(camera+0x1b0);
        cam.room=ADDR(uintptr_t,0x3dc6180);
        valid=cam.room && mag(cam.x)<10000000 && mag(cam.y)<10000000 && *(float*)(camera+0x1a8)==0;
    }
    selectRate();
    beginWorld();
    insideView=1;
    drawScene(args,w,h);
    insideView=0;
    if(prepared && players==1 && views==1 && valid){
        flushBatch();
        endView(DEVICE,CTX);
    }else forgetPlayer();
}
static void captureWorld(int where){
    if(valid && !saved && !retry && enabled()){
        flushBatch();
        saved=takeWorld(DEVICE,CTX)?1:-1;
        stage=where;
        if(saved<0)retry=120;
    }
}
// Ideal cut is the end of lighting. If disabled, capture before the
// player health bar; with both disabled use the main HUD boundary.
void *sampleLight(void *a,void *b,void *out,int count,void *argv){
    void *r=lightingDraw(a,b,out,count,argv);
    if(gpu.separated)captureWorld(1);
    return r;
}
// Only camera-projected scripts in the checked build. Keep their game
// logic intact, including the inactive paths and temporary text surfaces.
// Do not redirect the player's own status bars or GUI tooltip handlers.
#define CORE_LABELS(X) \
    X(sampleNameTag,drawNameTag,3,npc) \
    X(samplePortal,drawPortal,3,portal) \
    X(sampleSpeech,drawSpeech,0,speech) \
    X(sampleRTS,drawBar,2,actor)
#define OTHER_LABELS(X) \
    X(sampleFloat,drawFloat,0,number) \
    X(sampleLevi,drawLevi,0,number) \
    X(sampleLevel,drawLevel,6,level) \
    X(sampleLoot,drawLoot,1,loot) \
    X(sampleHidden,drawHidden,0,loot) \
    X(sampleInteraction,drawInteraction,0,loot) \
    X(sampleChat,drawChat,0,dialog) \
    X(sampleDialog,drawDialog,2,dialog) \
    X(sampleOverhead,drawOverhead,2,actor)
#define WORLD_LABELS(X) CORE_LABELS(X) OTHER_LABELS(X)
#define DECLARE_LABEL(sample,original,argc,stats) extern void *original(void*,void*,void*,int,void*);
WORLD_LABELS(DECLARE_LABEL)
#ifdef PRESENT_TEST
#define STUB_LABEL(sample,original,argc,stats) \
    void *original(void*a,void*b,void*out,int n,void*args){return out;}
OTHER_LABELS(STUB_LABEL)
#endif
enum { TAG_SIMPLE=1, TAG_SPEECH=2 };
static void labelOffset(const Shift *shift){
    for(int i=0;i<path.count;i++)
        overlay.correction[i]=shift?shift->pixels[i]:(Point){0,0};
}
static unsigned speakerId(const UiValue *v){
    // YYC may encode other.id as an instance reference or an exact integer.
    // Never follow pointers or treat an object resource as an instance.
    if(!v)return 0;
    if((v->kind&0xffffffu)==15){
        const unsigned long long ref=*(const unsigned long long*)v;
        return (ref>>32)==0x04000001u?(unsigned)ref:0;
    }
    double d=coordinate(v);
    return d>=100000&&d<=2147483647.0&&d==(unsigned)d?(unsigned)d:0;
}
// GUIdrawSpeech loops over SPEECH instances. The outer GUI self is not
// the speaker. SPEECH.Step copies papi.x/y, and this checked call queries
// instance_exists(papi) immediately before each bubble's first draw.
UiValue *speechOwner(void *a,void *b,UiValue *out,int n,unsigned fn,UiValue **args){
    if(overlay.inTag==TAG_SPEECH&&!overlay.failed){
        unsigned id=speakerId(n==1&&args?args[0]:0);
        const Shift *shift=0;
        if(!mirror.failed&&id>=100000&&id<=0x7fffffffu){
            if(heroMotion&&id==protagonist.id)shift=&motionLabels.hero;
            else for(unsigned j=0;j<motionLabels.total;j++)
                if(motionLabels.id[j]==id){shift=&motionLabels.shift[j];break;}
        }
        // Finish the previous speaker's backing and glyphs together.
        // Unknown and stationary speakers only inherit the camera pan.
        flushBatch();
        labelOffset(shift);
    }
    return dispatch(a,b,out,n,fn,args);
}
static int enterLabel(void *subject,unsigned *category,int correct){
    tagStats.calls++;
    // The standalone level-up event can precede SYSTEM lighting. Never
    // cut the world early for it: before the cut it already pans natively.
    if(gpu.separated&&!saved&&category!=&tagStats.level)captureWorld(4);
    if(!path.enabled||saved!=1||!correct||overlay.failed||overlay.inTag)return 0;
    int actor=category==&tagStats.actor||category==&tagStats.npc;
    int speech=category==&tagStats.speech;
    if(!path.cameraMoving&&!(actor&&motionLabels.total)&&
       !(speech&&(heroMotion||motionLabels.total)))return 0;
    if(!overlay.context||overlay.context!=CTX){
        if(path.cameraMoving){tagStats.errors++;unsafeStep=1;}
        return 0;
    }
    const Shift *follow=0;
    if(actor&&!mirror.failed){
        for(unsigned j=0;j<motionLabels.total;j++){
            if(motionLabels.key[j]!=(uintptr_t)subject)continue;
            follow=&motionLabels.shift[j];break;
        }
    }
    if(!path.cameraMoving&&!follow&&!speech)return 0;
    flushBatch();
    if(overlay.failed)return 0;
    labelOffset(follow);
    overlay.inTag=speech?TAG_SPEECH:TAG_SIMPLE;
    overlay.lockX=overlay.lockY=0;
    return follow?2:1;
}
#define WRAP_LABEL(sample,original,argc,stats) \
    void *sample(void *a,void *b,void *out,int count,void *argv){ \
        int active=enterLabel(a,&tagStats.stats,count==argc); \
        unsigned prior=tagStats.batches; \
        void *value=original(a,b,out,count,argv); \
        if(active){ \
            flushBatch();overlay.inTag=0; \
            overlay.lockX=overlay.lockY=0; \
            if(tagStats.batches!=prior){tagStats.stats++;if(active==2)tagStats.attached++;} \
        } \
        return value; \
    }
WORLD_LABELS(WRAP_LABEL)
// Item inspection also paints an edge-constrained comparison card.
// Both original blits remain in screen space, as does the mouse cursor.
UiValue *fixedCard(void *a,void *b,UiValue *out,int n,unsigned id,UiValue **args){
    if(!overlay.inTag||n!=8)return dispatch(a,b,out,n,id,args);
    int tag=overlay.inTag;
    flushBatch();overlay.inTag=0;
    UiValue *result=dispatch(a,b,out,n,id,args);
    flushBatch();overlay.inTag=tag;
    return result;
}
void *sampleBar(void *a,void *b,void *out,int count,void *argv){
    if(gpu.separated)captureWorld(2);
    return drawBar(a,b,out,count,argv);
}
void *sampleGUI(void *a,void *b,void *out,int count,void *argv){
    hud++;
    captureWorld(3);
    return drawGUI(a,b,out,count,argv);
}
static long long clockNow(void){
    LARGE_INTEGER q; QueryPerformanceCounter(&q);return q.QuadPart;
}
// Present return gaps measure queue behaviour, not proof of scanout.
// Record DXGI counters independently if this swap chain exposes them.
static void sampleStats(IDXGISwapChain *sc){
    DXGI_FRAME_STATISTICS x;
    if(IDXGISwapChain_GetFrameStatistics(sc,&x)!=S_OK || !x.SyncQPCTime.QuadPart){
        diag.statsReady=0;return;
    }
    unsigned dp=x.PresentCount-diag.lastPresent;
    unsigned dr=x.PresentRefreshCount-diag.lastRefresh;
    long long dt=x.SyncQPCTime.QuadPart-diag.lastSync;
    if(diag.statsReady && dp<=MAX_GRID && dr<=MAX_GRID && dt>=0 && dt<frequency){
        diag.deltaPresent+=dp;
        diag.deltaRefresh+=dr;
        diag.deltaTime+=dt;
    }
    diag.observed++;
    diag.lastPresent=x.PresentCount;diag.lastRefresh=x.PresentRefreshCount;
    diag.lastSync=x.SyncQPCTime.QuadPart;
    diag.statsReady=1;
}
static void sampleReturn(void){
    long long now=clockNow();
    if(diag.returned && now>diag.returned && now-diag.returned<frequency){
        unsigned us=(unsigned)((now-diag.returned)*1000000/frequency);
        if(us>diag.peak)diag.peak=us;
        unsigned bin=us?(us-1)/125:0;
        diag.buckets[bin>127?127:bin]++;diag.gaps++;
        if(us>9375)diag.slow++;
        unsigned span=us*cycle.rate;
        if(span<750000)diag.early++;else if(span<=1250000)diag.steady++;else diag.late++;
    }
    diag.returned=now;
}
static unsigned upperGap(unsigned percent){
    if(!diag.gaps)return 0;
    unsigned n=0;
    for(unsigned i=0;i<127;i++){
        n+=diag.buckets[i];
        if(n*100>=diag.gaps*percent)return (i+1)*125;
    }
    return diag.peak;
}
static char* field(char* p,const char *s,unsigned n){
    while(*s)*p++=*s++;
    char tmp[12];int k=0;
    do{tmp[k++]=(char)('0'+n%10);n/=10;}while(n);
    while(k)*p++=tmp[--k];
    *p++=' ';return p;
}
static void pace(long long deadline);
static const GUID textureIID={0x6f15aaf2,0xd208,0x4e89,{0x9a,0xb4,0x48,0x95,0x35,0xd3,0x4f,0x9c}};
#include "pipeline.h"
#include "counters.h"
static void selectRate(void){
    int rate=refreshRate(ADDR(float,0x3900388));
    if(rate==cycle.rate)return;
    // A display-mode change invalidates both the pending pose and the
    // previous grid's fractional deadline. Start with one intact scene.
    cancelTail();flight.armed=flight.heavy=0;
    // Avoid retaining optional fourth-pose textures on a slower monitor.
    if(cycle.rate>3*LOGIC_HZ&&rate<=3*LOGIC_HZ)resetGPU();
    history=0;motionStats.priorReady=0;
    diag.returned=diag.statsReady=0;
    breakSamples();resetClock(&cycle,0);cycle.rate=rate;
}
static void report(int reason,long long now){
    // One small bounded session log for local diagnosis. No player information.
    static long long start;
    static unsigned steps,frames,shifts,pans,skips,lines;
    if(!frequency || lines>=3600)return;
    if(!start){
        start=now;steps=stepNumber;frames=submitted;shifts=drawn;pans=moving;skips=dropped;
        return;
    }
    if(now-start<frequency*2)return;
    WCHAR file[512];
    DWORD n=GetModuleFileNameW(0,file,450);
    if(!n || n>=450)return;
    while(n>0 && file[n-1]!=L'\\')n--;
    if(!n)return;
#ifdef PRESENT_TEST
    const WCHAR *name=L"Chronicon-4K-Backup\\Camera160-XV.log";
#else
    const WCHAR *name=L"ChroniconModBackup-27687625\\Motion.log";
#endif
    while((*((file)+n++)=*name++)){}
    HANDLE f=CreateFileW(file,lines?FILE_APPEND_DATA:GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,
                        lines?OPEN_ALWAYS:CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(f!=INVALID_HANDLE_VALUE){
        static char buf[6144];char *p=buf;
        p=field(p,"t_ms=", (unsigned)((now-start)*1000/frequency));
        p=field(p,"frame_calls=",stepNumber-steps);
        p=field(p,"xv_presents=",submitted-frames);
        p=field(p,"moves=",moving-pans);
        p=field(p,"motion_passes=",drawn-shifts);
        p=field(p,"skips=",dropped-skips);
        p=field(p,"state=",reason);
        p=field(p,"hz=",(unsigned)ADDR(float,0x3900388));
        p=field(p,"target_hz=",cycle.rate);
        p=field(p,"mode=",ADDR(unsigned,0x38fe668));
        p=field(p,"vsync=",ADDR(BYTE,0x3900369));
        p=field(p,"views=",views);
        p=field(p,"view_valid=",valid);
        p=field(p,"w=",gpu.layer[gpu.current].width);
        p=field(p,"h=",gpu.layer[gpu.current].height);
        p=field(p,"output_w=",gpu.final.width);
        p=field(p,"output_h=",gpu.final.height);
        p=field(p,"layers=",diag.layers);
        p=field(p,"hero_frames=",diag.masks);
        p=field(p,"hero_draws=",diag.primitives);
        p=field(p,"passthrough=",diag.misses);
        p=field(p,"light_cut=",diag.illuminated);
        p=field(p,"bar_cut=",diag.earlyBars);
        p=field(p,"actors=",players);
        p=field(p,"surface_w=",gpu.rawW);
        p=field(p,"surface_h=",gpu.rawH);
        p=field(p,"cam_w=",valid?(unsigned)cam.w:0);
        p=field(p,"cam_h=",valid?(unsigned)cam.h:0);
        p=field(p,"gap_samples=",diag.gaps);
        p=field(p,"gap_p95_bound_us=",upperGap(95));
        p=field(p,"gap_p99_bound_us=",upperGap(99));
        p=field(p,"gap_max_us=",diag.peak);
        p=field(p,"gap_gt_9375=",diag.slow);
        p=field(p,"inactive=",diag.focusLost);
        p=field(p,"dxgi_samples=",diag.observed);
        p=field(p,"dxgi_present=",diag.deltaPresent);
        p=field(p,"dxgi_refresh=",diag.deltaRefresh);
        p=field(p,"dxgi_ms=",(unsigned)(diag.deltaTime*1000/frequency));
        p=motionReport(p);
        *p++='\r';*p++='\n';
        DWORD size;WriteFile(f,buf,(DWORD)(p-buf),&size,0);CloseHandle(f);
        lines++;
    }else lines=3600;
    diag.layers=diag.misses=diag.masks=diag.primitives=diag.illuminated=diag.earlyBars=diag.slow=diag.peak=diag.focusLost=0;
    for(unsigned i=0;i<128;i++)diag.buckets[i]=0;
    diag.gaps=diag.observed=diag.deltaPresent=diag.deltaRefresh=0;diag.deltaTime=0;
    start=now;steps=stepNumber;frames=submitted;shifts=drawn;pans=moving;skips=dropped;
}
static int beginTick(long long now){
    if(discontinuity(&cycle,now,frequency)){
        resetClock(&cycle,now);
        history=0;
    }
    int skip=overBudget(&cycle,now,frequency);
    nextUpdate(&cycle,frequency);
    return skip;
}
// A nominal 1 ms sleep can occupy a full system timer quantum. Above
// 180 Hz this can lose three consecutive slots. On a fast-queue driver
// yield the thread instead, without changing system timer settings.
static void waitSlice(void){
    Sleep(cycle.rate>3*LOGIC_HZ?0:1);
}
// Do not hold up an already blocking flip. Fast-queue drivers may
// accept work 2 ms before its target, never an entire extra burst.
static void pace(long long deadline){
    long long lead=cycle.rate>3*LOGIC_HZ ? frequency/(3*cycle.rate) : frequency/500;
    long long due=deadline-lead;
    long long now=clockNow();
    while(now<due && due-now<frequency/60){
        if((due-now)*10000>frequency*20)waitSlice();
        else YieldProcessor();
        now=clockNow();
    }
}
static void finishTick(void){
    long long now=clockNow(),limit=cycle.update-frequency/180-(flight.ready?frequency/cycle.rate:0);
    while(now<limit && limit-now<frequency/30){
        if((limit-now)*10000>frequency*16)waitSlice();
        else YieldProcessor();
        now=clockNow();
    }
    cycle.lastDone=now;
    if(now>cycle.update+frequency/60){
        slipDeadlines(&cycle,now-cycle.update);
        cycle.lastDone=now+frequency/80;
    }
}
static int outputTick(void){
    if(!valid || views!=1)return 1;
    if(hud!=1 || saved!=1)return saved<0?3:2;
    if(gpu.owner!=DEVICE)return 4;
    IDXGISwapChain *sc=CHAIN;
    ID3D11DeviceContext *ctx=CTX;
    ID3D11Texture2D *back=0;
    DXGI_SWAP_CHAIN_DESC desc;
    if(FAILED(IDXGISwapChain_GetDesc(sc,&desc)) || desc.SampleDesc.Count!=1 ||
       desc.OutputWindow!=WINDOW ||
       ADDR(int,0x3dd23f4)==1 ||
       ADDR(int,0x3dd23f4)==2 || ADDR(int,0x3dd23f4)==8)return 5;
    if(FAILED(IDXGISwapChain_GetBuffer(sc,0,&textureIID,(void**)&back))||!back)return 6;
    if(!takeFinal(DEVICE,ctx,back)){DROP(back);return 7;}
    float w=(float)gpu.final.width, h=(float)gpu.final.height;
    if(mag(w*cam.h-h*cam.w)>0.025f*w*cam.h){DROP(back);return 8;}
    // Require matching render surfaces for this exact step. Do not let a
    // missing capture, an extra player or a wrong-sized RT shift a pose.
    if(!gpu.separated || players!=1 || mag(w*gpu.rawH-h*gpu.rawW)>.003f*w*gpu.rawH){
        gpu.separated=0;
        diag.misses++;
    }else{
        diag.layers++;
        if(gpu.covered){diag.masks++;diag.primitives+=gpu.covered;}
        if(stage==1)diag.illuminated++;
        if(stage==2)diag.earlyBars++;
    }
    int tailSent=0;
    if(flight.ready){
        HRESULT result=presentTail(ctx,back,sc,0);
        tailSent=result==S_OK;
        if(!tailSent&&result!=S_FALSE){
            ID3D11DeviceContext_CopyResource(ctx,(ID3D11Resource*)back,(ID3D11Resource*)gpu.final.tex);
            DROP(back);resetGPU();retry=120;return 9;
        }
    }
    long long start=clockNow();
    int skip=beginTick(start);
    if(flight.armed)flight.armed--;
    if(skip&&history&&path.enabled&&motionStats.priorReady)flight.armed=360;
    Snapshot *prev=&gpu.layer[gpu.current^1];
    cam.surfaceWidth=gpu.rawW;cam.surfaceHeight=gpu.rawH;
    int linked=history&&path.enabled&&path.index==cycle.phase&&path.rate==cycle.rate&&gpu.separated&&prev->srv&&
        cam.surfaceWidth==last.surfaceWidth&&cam.surfaceHeight==last.surfaceHeight&&
        prev->width==gpu.final.width&&prev->height==gpu.final.height&&
        gpu.rawW==gpu.final.width&&gpu.rawH==gpu.final.height&&
        prev->format==gpu.layer[gpu.current].format;
    // An offscreen light pass can be drawn and subsequently skipped by
    // the level. Count it only if this world's draw stream sampled it.
    if(!mirror.lightConsumed)modeMask&=~(1u<<LAMP);
    int use=0;
    if(earlyTicks)earlyTicks--;
    if(mirror.calls||mirror.failed){
        if(!mirror.queued)passStats.oldPath++;
        motionStats.requests++;motionStats.draws+=mirror.calls;
        motionStats.swaps+=mirror.swaps;motionStats.clears+=mirror.refreshes;motionStats.shifted+=mirror.shifted;
        if(mirror.failed)motionStats.reason[mirror.failed]++;
        if(mirror.problem)motionStats.issues[mirror.problem]++;
    }
    if(overlay.calls){motionStats.hudMasks++;motionStats.hudDraws+=overlay.calls;}
    if(overlay.runs>1)tagStats.groups++;
    if(overlay.runs>tagStats.runs)tagStats.runs=overlay.runs;
    if(overlay.failed){unsafeStep=1;motionStats.hudMiss++;tagStats.errors++;}
    if(!linked){
        motionStats.unlinked++;
        motionStats.priorReady=0;
        if(!history||!path.enabled)breakSamples();
    }
    if(unsafeStep)motionStats.unsafe++;
    if(linked&&!unsafeStep&&!mirror.failed&&changes&&modeMask){
        use=validateCopy(ctx);
        if(use)motionStats.ready++;
        else motionStats.reason[8]++;
    }
    // A stationary hero belongs to world space. A blocked optional
    // effect must not prevent camera-only motion on a sound world/HUD
    // pair. Never pan a moving hero without a verified reconstruction.
    int safePan=linked&&!unsafeStep&&!wantHero&&path.cameraMoving;
    int motion=use||safePan;
    if(safePan&&!use&&(mirror.failed||modeMask||quality.quiet))motionStats.recoveryPan++;
    if(use&&safePan)mirror.panOnReject=1;
    if(motion)moving++;
    if(motion&&(cam.x!=(float)(int)cam.x||cam.y!=(float)(int)cam.y))motionStats.quantized++;
    Point zero={0,0};
    HRESULT hr=S_OK;
    int emitted=0,failed=0;
    dropped+=skip;
    // One late Present can be a driver stall even with an empty stream.
    // Do not suppress a valid group for seconds when its packets are
    // already part of the hero pass. Bound excess work at capture time.
    if(mirror.failed==6)quality.heroOnly=120;
    if(mirror.queued&&(mirror.failed==9||probes.failStreak>=2)){
        // Affected tick stays intact. Retry with the original live D3D
        // state before discarding the scene or disabling all motion.
        if(!quality.heroOnly)quality.heroOnly=45;
        earlyTicks=300;passStats.modeSwitch++;quality.bad=0;probes.failStreak=0;
    }
    if(mirror.failed||overlay.failed)quality.bad++;
    else if(linked)quality.bad=0;
    if(quality.bad>=4||probes.failStreak>=4){
        if(quality.heroOnly)quality.quiet=12;
        quality.heroOnly=90;quality.bad=0;probes.failStreak=0;
    }
    // The immutable stream remains live up to the simulation boundary.
    // The phase comes from the refresh clock, never the number of Draw events.
    for(int j=0;j<skip;j++)nextRefresh(&cycle,frequency);
    while(insideUpdate(&cycle)){
        int i=cycle.phase/LOGIC_HZ;
        if(i>=MAX_POSES||(motion&&(i>=path.count||cycle.phase!=phases(path.index,i)))){failed=1;break;}
        if(motion || emitted || tailSent){
            if(!render(ctx,back,motion?path.delta:zero,motion?path.pan[i]:zero,use?i:-1)){
                failed=1;
                if(!emitted){
                    if(tailSent)ID3D11DeviceContext_CopyResource(ctx,(ID3D11Resource*)back,(ID3D11Resource*)gpu.final.tex);
                    DROP(back);resetGPU();retry=120;return 9;
                }
                break;
            }
        }
        recordProbe(DEVICE,ctx,back,&gpu.final,use&&!emitted?gpu.gate:0,motion,use&&heroMotion,emitted>0,
                    use?modeMask|(mirror.queued?512u:0):0,
                    path.cameraMoving||wantHero||mirror.failed||modeMask||unsafeStep);
        // All references needed by a queued Draw are retained by D3D11.
        // Retire the CPU packet references before the final blocking
        // Present so this work does not eat into the next 60 Hz update.
        int staged=motion&&i+2==path.count&&prepareTail(ctx,i+1,use);
        if((staged||cycle.phase+LOGIC_HZ>=cycle.rate)&&stream.count)resetStream();
        pace(cycle.display);
        hr=IDXGISwapChain_Present(sc,1,0);
        if(hr!=S_OK)break;
        emitted++;submitted++;sampleReturn();
        observePan(i,motion);
        if(motion)drawn++;
        nextRefresh(&cycle,frequency);
        if(staged){
            flight.deadline=cycle.display;
            flight.ready=1;flight.issued++;
            nextRefresh(&cycle,frequency);
            break;
        }
    }
    DROP(back);
    if(hr!=S_OK || failed){
        cancelTail();flight.armed=flight.heavy=0;
        history=0;resetClock(&cycle,0);retry=120;resetGPU();
    }else{
        last=cam;history=gpu.separated;
        if((stepNumber&7)==0)sampleStats(sc);
    }
    if(hr!=S_OK || failed){diag.returned=diag.statsReady=0;breakSamples();}
    finishTick();
    // Mirror the runner's one-frame accounting only once for the whole batch.
    ADDR(long long,0x3dd2788)=0;
    ADDR(unsigned,0x3dd255c)++;
    checkPresent(hr);
    return (hr!=S_OK||failed)?-1:0;
}
void showFrame(void){
    if(!frequency){
        LARGE_INTEGER f;
        if(QueryPerformanceFrequency(&f))frequency=f.QuadPart;
    }
    stepNumber++;
    finishOverlay();
    int status=10;
    if(retry){retry--;status=11;}
    else if(overlay.noMemory||mirror.problem==3){
        // Resource allocation failed; keep the runner's original image,
        // evict partial targets and wait five seconds before recapturing.
        resetGPU();retry=5*LOGIC_HZ;status=13;
    }
    else if(frequency && enabled())status=outputTick();
    if(status>0){
        cancelTail();flight.armed=flight.heavy=0;
        history=0;resetClock(&cycle,0);
        diag.returned=diag.statsReady=0;
        if(status==10 && WINDOW && GetForegroundWindow()!=WINDOW)diag.focusLost++;
        breakSamples();motionStats.priorReady=0;
        quality.quiet=quality.heroOnly=quality.bad=0;
        nativePresent();
    }
    report(status<0?12:status,clockNow());
    saved=valid=views=hud=players=prepared=stage=insideView=0;
    forgetPlayer();discardOverlay();discardReplay();
}

