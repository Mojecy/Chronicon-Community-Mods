/* Only confirmed friendly submissions reach these budgets. Particle emission
   history uses simulation steps. Lines and lights use their own render passes.
   No allocation, persistent instance dereference or change to gameplay state. */
enum { V5_RING=1,V5_BURN,V5_WAKE,V5_BLESS,V5_FLOOR,V5_REVERSE,V5_LINE,V5_LAMP };
static UINT v5Tick;
static UINT v5LightPass,v5LightDepth;
typedef struct {
    int x,y;
    UINT stamp,dense;
    unsigned short family,used,weight[5];
} V5Cell;
static V5Cell v5Grid[1024],v5DrawGrid[512];
static int v5Low(unsigned pct){return pct==10 || pct==25;}
static int v5Coordinate(const UiValue *v,int *cell){
    if(!v)return 0;
    double x;
    switch(v->kind&0xffffffu){
        case 0:x=v->real;break;
        case 7:x=(double)v->number;break;
        default:return 0;
    }
    if(!(x>-16777216. && x<16777216.))return 0;
    int i=(int)(x/64.);
    *cell=i-(x<(double)(i*64));
    return 1;
}
/* Four bounded probes. Only claim a cell after finding no matching key;
   a full bucket can only lose attenuation, never affect another location. */
static V5Cell *v5Cell(int x,int y,UINT family,UINT stamp,int insert){
    int paint=family>=V5_LINE;
    V5Cell *grid=paint?v5DrawGrid:v5Grid;
    UINT hash=(UINT)x*73856093u^(UINT)y*19349663u^family*83492791u;
    V5Cell *unused=NULL;
    for(unsigned i=0;i<4;i++){
        V5Cell *q=grid+((hash+i)&(paint?511:1023));
        if(q->family==family && q->x==x && q->y==y)return q;
        if(insert && !unused){
            UINT now=q->family==V5_LINE?(UINT)fxRainEpoch:q->family==V5_LAMP?v5LightPass:stamp;
            if(!q->family || now-q->stamp>(paint?0u:14u))unused=q;
        }
    }
    if(unused){
        unused->x=x;unused->y=y;unused->family=(unsigned short)family;
        unused->stamp=0;unused->dense=0;
    }
    return unused;
}
static unsigned v5Shift(unsigned family,unsigned ch,unsigned weight,int x,int y){
    int paint=family>=V5_LINE;
    UINT now=family==V5_LINE?(UINT)fxRainEpoch:family==V5_LAMP?v5LightPass:v5Tick;
    if(!now || (ch!=1 && ch!=2) || !weight)return 0;
    V5Cell *center=v5Cell(x,y,family,now,1);
    if(!center)return 0;
    unsigned current=0,history=0,tail=0,mask=0,bit=1u<<(ch-1);
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
        V5Cell *c=(i||j)?v5Cell(x+i,y+j,family,now,0):center;
        if(!c || !c->stamp)continue;
        UINT age=now-c->stamp;
        if(!age){current+=c->weight[0];mask|=c->used;}
        if(paint || age>14)continue;
        if(age<=4){
            for(UINT t=age?0:1;t+age<=4;t++)history+=c->weight[t];
        }
        /* Five ticks between dense volleys must not reopen a fresh budget
           while rays from the previous volley still persist. */
        UINT since=now-c->dense;
        if(c->dense && since>4 && since<15){
            unsigned value=192*(15-since)/11;
            if(value>tail)tail=value;
        }
    }
    if(center->stamp!=now){
        UINT d=center->stamp?now-center->stamp:5;
        for(int t=4;t>0;t--)center->weight[t]=(d<=(UINT)t && !paint)?center->weight[t-d]:0;
        center->stamp=now;center->weight[0]=0;center->used=0;
    }
    if(center->weight[0]<1024)center->weight[0]+=(unsigned short)weight;
    center->used|=(unsigned short)bit;
    if(!paint && current+weight>=384)center->dense=now;
    unsigned debt=history>=384?192:history/2;
    if(tail>debt)debt=tail;
    /* Give isolated hits and short trails their configured brightness. */
    if(!tail && history<384)debt=0;
    unsigned sum=current+debt;
    unsigned limit=(mask&bit)?7:4;
    if(paint){
        /* Secondary lights and lines keep a visible cue. Their counters
           cannot dim the first of either channel within this pass. */
        if(!(mask&bit))return 0;
        limit=4;
    }
    unsigned threshold=family==V5_RING?64:128;
    unsigned step=family==V5_RING?32:64;
    unsigned shift=sum<=threshold?0:(sum-threshold+step-1)/step;
    return shift>limit?limit:shift;
}
static void v5Tint(UiValue *c,UiValue **pos,unsigned family,unsigned ch,unsigned pct){
    if(!v5Low(pct) || !pos || (family==V5_LAMP && v5LightDepth!=1))return;
    int x,y;
    if(!v5Coordinate(pos[0],&x)||!v5Coordinate(pos[1],&y))return;
    UINT rgb=c->kind?(UINT)c->number:(UINT)c->real;
    unsigned peak=rgb&255u,g=(rgb>>8)&255u,b=(rgb>>16)&255u;
    if(g>peak)peak=g;
    if(b>peak)peak=b;
    unsigned n=v5Shift(family,ch,peak,x,y);
    if(!n)return;
    UINT out=(rgb>>n)&((255u>>n)*0x010101u);
    if(c->kind)c->number=(int)out;
    else c->real=(double)out;
}
extern UiValue *v5GameLights(void*,void*,UiValue*,int,UiValue**);
UiValue *v5Lights(void *p,void *other,UiValue *out,int count,UiValue **argv){
    if(!v5LightDepth++)++v5LightPass;
    UiValue *result=v5GameLights(p,other,out,count,argv);
    --v5LightDepth;
    return result;
}
