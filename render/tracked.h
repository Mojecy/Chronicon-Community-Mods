/* One call to the original at every site. Each scope surrounds only its
   own flushed primitives. Coordinates and object IDs are read at entry.
   No engine instance pointer is dereferenced on a refresh or after Draw. */
extern void plainSprite(void*,void*);
extern void extendedSprite(void*,void*);
extern BYTE drawShadow(void*,int,float,float,float,float,float,float,UINT,float);
extern void *actorAura(void*,void*,void*,int,void*);
enum { SIMPLE=1, SPECIAL=2, DEPTH=3, LAYER=4, SHADOW=6, AURA=7, LAMP=8 };
typedef struct {
    Shift motion;
    unsigned prev,group,id;
    uintptr_t key;
} Scope;
// Tags use the drawing object's identity. Speech uses its parent's numeric
// instance ID. Only accepted body shifts from this tick may move either.
static struct {uintptr_t key[80];unsigned id[80];Shift shift[80],hero;unsigned total;} motionLabels;
static unsigned modeMask;
static int beginObject(void *a,int source,Scope *q){
    if(!a||!insideView||!valid||mirror.shift||!gpu.owner)return 0;
    const BYTE *raw=(const BYTE*)a;
    if(*(const unsigned*)(raw+0x74)!=1)return 0;
    unsigned obj=*(const unsigned*)(raw+0xb8);
    if(obj>=sizeof(typeMap))return 0;
    unsigned type=typeMap[obj];
    unsigned group=type&7u;
    if(source==SHADOW||source==AURA){
        if(obj!=699&&group!=1&&group!=2)return 0;
        group=source;
    }else if(source==LAMP){
        // Four verified with-instance iterations draw circles to the light
        // map. Stationary lights are preserved without an extra batch.
        group=LAMP;
    }else if(!group||((type&128)&&source!=SIMPLE&&source!=SPECIAL))return 0;
    const unsigned id=*(const unsigned*)(raw+0xb4);
    // A shadow, body, aura and light may all share a single instance ID.
    // Giving them separate histories avoids replacing the body's sample.
    unsigned key=obj+(group<<12);
    Track *slot=findTrack((uintptr_t)a,id,key);
    motionStats.events[group]++;
    if(source<=SPECIAL)motionStats.nativeCalls++;
    if(source==LAYER)motionStats.layerCalls++;
    if(!startShift(slot,(uintptr_t)a,id,key,group,*(const float*)(raw+0xec),*(const float*)(raw+0xf0),&q->motion))
        return 0;
    if(group>=SHADOW&&accessoryCount>=48){motionStats.limited++;return 0;}
    if(group==LAMP&&(!mirror.queued||mirror.primary))return 0;
    flushBatch();
    if(mirror.failed)return 0;
    q->key=(uintptr_t)a;q->id=id;q->prev=mirror.shifted;q->group=group;
    mirror.shift=&q->motion;mirror.lighting=group==LAMP;
    return 1;
}
static void endObject(Scope *q){
    flushBatch();
    mirror.shift=0;mirror.lighting=0;
    if(q->group>=SHADOW)accessoryCount++;else depthCount++;
    if(mirror.shifted>q->prev){
        if((q->group==1||q->group==2)&&motionLabels.total<80){
            unsigned j=motionLabels.total++;
            motionLabels.key[j]=q->key;
            motionLabels.id[j]=q->id;
            motionLabels.shift[j]=q->motion;
        }
        changes++;motionStats.actors[q->group]++;
        modeMask|=1u<<q->group;
    }
}
BYTE sampleInstance(void *a,void *b,int evt,int sub){
    Scope q;
    int apply=evt==8&&!sub&&beginObject(a,DEPTH,&q);
    BYTE value=eventPerform(a,b,evt,sub);
    if(apply)endObject(&q);
    return value;
}
extern BYTE layerEvent(void*,void*,int,int);
BYTE sampleLayer(void *a,void *b,int evt,int sub){
    Scope q;
    int apply=evt==8&&!sub&&beginObject(a,LAYER,&q);
    BYTE value=layerEvent(a,b,evt,sub);
    if(apply)endObject(&q);
    return value;
}
void sampleSprite(void *sprite,void *a){
    Scope q;
    int apply=beginObject(a,SIMPLE,&q);
    plainSprite(sprite,a);
    if(apply)endObject(&q);
}
void sampleExtended(void *sprite,void *a){
    Scope q;
    int apply=beginObject(a,SPECIAL,&q);
    extendedSprite(sprite,a);
    if(apply)endObject(&q);
}
BYTE sampleShadow(void *a,int image,float frame,float x,float y,float sx,float sy,
                  float angle,UINT colour,float opacity){
    Scope q;
    int apply=beginObject(a,SHADOW,&q);
    BYTE value=drawShadow(a,image,frame,x,y,sx,sy,angle,colour,opacity);
    if(apply)endObject(&q);
    return value;
}
void *sampleAura(void *a,void *b,void *out,int count,void *argv){
    Scope q;
    int apply=count==1&&beginObject(a,AURA,&q);
    void *value=actorAura(a,b,out,count,argv);
    if(apply)endObject(&q);
    return value;
}
UiValue *sampleLamp(void *a,void *b,UiValue *out,int count,unsigned fn,UiValue **argv){
    Scope q;
    int apply=count==6&&beginObject(a,LAMP,&q);
    UiValue *value=dispatch(a,b,out,count,fn,argv);
    if(apply)endObject(&q);
    return value;
}
