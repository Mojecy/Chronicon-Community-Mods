/* The runner's depth list issues event_perform(self, other, 8, 0) in
   depth order. Track numeric identities only. No pointer is dereferenced
   after the current call, and nothing is written to the instance. */
#include "classes.h"
extern BYTE eventPerform(void*,void*,int,int);
typedef struct {
    uintptr_t identity;
    unsigned id,obj,tick;
    double x,y;
} Track;
static Track tracks[2048],protagonist;
static unsigned changes,heroMotion,unsafeStep,depthCount,accessoryCount,wantHero;
static struct {
    unsigned actors[9],events[9],nativeCalls,layerCalls,recoveryPan,cuts,limited,unlinked,unsafe,ready,requests,swaps,clears,draws,shifted,reason[10],issues[5];
    unsigned hudDraws,hudMasks,hudMiss,watch,restricted,samples,panChanged,still,reverse,quantized;
    int priorReady,priorX,priorY;
} motionStats;
static struct {unsigned bad,quiet,heroOnly;} quality;
static Track *findTrack(uintptr_t key,unsigned id,unsigned obj){
    unsigned pos=((unsigned)(key>>5)^id*0x9e3779b9u^obj*0x45d9f3bu^(obj>>12)*379u)&2047;
    Track *empty=0;
    for(unsigned i=0;i<16;i++){
        Track *q=&tracks[(pos+i)&2047];
        if(q->identity==key&&q->id==id&&q->obj==obj)return q;
        if(!empty&&(!q->identity||stepNumber+1-q->tick>1))empty=q;
    }
    return empty;
}
static int startShift(Track *q,uintptr_t key,unsigned id,unsigned kind,unsigned type,
                      double x,double y,Shift *s){
    if(!q||!key||!(magnitude(x)<10000000&&magnitude(y)<10000000))return 0;
    if(q->identity==key&&q->id==id&&q->obj==kind&&q->tick==stepNumber+1)return 0;
    int contiguous=path.enabled&&q->identity==key&&q->id==id&&q->obj==kind&&q->tick==stepNumber;
    int shift=contiguous&&positionShift(&path,s,q->x,q->y,x,y,type>=3&&type!=6&&type!=7);
    if(type==0&&path.enabled&&(!contiguous||
         magnitude(x-q->x)>cam.w*.045||magnitude(y-q->y)>cam.h*.07)){
        unsafeStep=1;motionStats.cuts++;
    }
    q->identity=key;q->id=id;q->obj=kind;q->tick=stepNumber+1;q->x=x;q->y=y;
    if(!type)wantHero=shift;
    if(!shift||unsafeStep||!mirror.context||mirror.failed||quality.quiet)return 0;
    if(type&&quality.heroOnly)return 0;
    if(type&&type<6&&depthCount>=80){motionStats.limited++;return 0;}
    return 1;
}
static double coordinate(const UiValue *v){
    if(!v)return 1e10;
    unsigned kind=v->kind&0xffffff;
    if(kind==0)return v->real;
    if(kind==7)return v->number;
    if(kind==10)return (double)*(const long long*)v;
    return 1e10;
}
#include "tracked.h"
static void beforePlayer(void);
void *samplePlayer(void *a,void *b,void *out,int count,void *argv){
    if(!insideView||!valid||++players!=1||count!=3||retry||!enabled())
        return playerDraw(a,b,out,count,argv);
    flushBatch();
    int have=beginPlayer(DEVICE,CTX);
    const Shift *outer=mirror.shift;
    Shift shift;
    int move=0;
    motionStats.events[0]++;
    if(have&&argv&&a&&!outer){
        const UiValue *const *values=(const UiValue *const*)argv;
        double x=coordinate(values[0]),y=coordinate(values[1]);
        if(!(magnitude(x)<10000000&&magnitude(y)<10000000))unsafeStep=1;
        else{
            // obj_player Draw's live self. Keep the ID for speech, never a
            // reference to a script value or a deferred instance lookup.
            const BYTE *raw=(const BYTE*)a;
            unsigned id=(uintptr_t)a>=65536 && *(const unsigned*)(raw+0x74)==1 &&
                *(const unsigned*)(raw+0xb8)==699 ? *(const unsigned*)(raw+0xb4) : 0;
            move=startShift(&protagonist,(uintptr_t)a,id,699,0,x,y,&shift);
        }
    }else unsafeStep=1;
    if(have&&!unsafeStep&&path.enabled)beforePlayer();
    if(move)mirror.shift=&shift;
    unsigned old=mirror.shifted;
    void *r=playerDraw(a,b,out,count,argv);
    if(have){
        flushBatch();
        prepared=endPlayer(DEVICE,CTX);
    }
    mirror.shift=outer;
    if(move){
        if(mirror.shifted>old){
            motionLabels.hero=shift;
            heroMotion=1;modeMask|=1;changes++;motionStats.actors[0]++;
        }
        else unsafeStep=1;
    }
    return r;
}
static void beginWorld(void){
    motionLabels.total=0;
    changes=heroMotion=unsafeStep=depthCount=accessoryCount=modeMask=wantHero=0;
    path.enabled=path.cameraMoving=0;
    if(!valid||retry||!enabled())return;
    if(!startGPU(DEVICE)){retry=120;return;}
    if(quality.quiet){quality.quiet--;motionStats.watch++;}
    if(quality.heroOnly){quality.heroOnly--;motionStats.restricted++;}
    if(history&&last.surfaceWidth==gpu.final.width&&last.surfaceHeight==gpu.final.height&&
       makePath(&path,&last,&cam,cycle.phase,gpu.final.width,gpu.final.height,cycle.rate)){
        armReplay(CTX,path.count,gpu.final.width,gpu.final.height);
        mirror.captureHUD=path.cameraMoving;
    }
}
static void observePanAt(int x,int y,int inner,int moving,int dxCam,int dyCam){
    if(motionStats.priorReady){
        motionStats.samples++;
        int dx=x-motionStats.priorX,dy=y-motionStats.priorY;
        if(dx||dy)motionStats.panChanged++;
        else if(moving)motionStats.still++;
        if(inner&&(dx*dxCam<0||dy*dyCam<0))motionStats.reverse++;
    }
    motionStats.priorX=x;motionStats.priorY=y;motionStats.priorReady=1;
}
static void observePan(int index,int motion){
    if(!path.enabled||!motion){motionStats.priorReady=0;return;}
    observePanAt(pixel(cam.x*path.sx)-path.pan[index].x,pixel(cam.y*path.sy)-path.pan[index].y,
                  index,path.cameraMoving,path.delta.x,path.delta.y);
}
