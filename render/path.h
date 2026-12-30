/* The sample grid advances by 60/rate of a logic step per refresh.
   Quantise absolute screen coordinates once. No interpolation of colours,
   shadow opacity, animation frames, simulation time or control positions. */
enum { LOGIC_HZ=60, MIN_POSES=2, MAX_POSES=4,
       MIN_GRID=MIN_POSES*LOGIC_HZ, MAX_GRID=MAX_POSES*LOGIC_HZ };
typedef struct {int x,y;} Point;
typedef struct {Point pixels[MAX_POSES];int active;} Shift;
typedef struct {
    float x,y,w,h;
    uintptr_t room;
    int id;
    unsigned surfaceWidth,surfaceHeight;
} Camera;
typedef struct {
    Point delta,pan[MAX_POSES];
    double sx,sy;
    int enabled,index,count,cameraMoving,rate;
    Camera from,to;
} Path;
static int phases(int first,int index) {
    return first+LOGIC_HZ*index;
}
static int poseCount(int first,int rate) {
    return (rate-first+LOGIC_HZ-1)/LOGIC_HZ;
}
static int pixel(double v){
    // floor(v+0.5), also for negative coordinates and negative ties.
    double d=v+.5;
    int i=(int)d;
    return i-(i>d);
}
static double magnitude(double v){return v<0?-v:v;}
static int similarView(const Camera *a,const Camera *b){
    return a->room && a->room==b->room && a->id==b->id && a->w==b->w && a->h==b->h &&
           a->w>=16 && a->h>=16 && magnitude((double)b->x-a->x)<=b->w*.045 &&
           magnitude((double)b->y-a->y)<=b->h*.06;
}
static int makePath(Path *p,const Camera *from,const Camera *to,int phaseIndex,
                    unsigned w,unsigned h,int rate){
    p->enabled=0;p->cameraMoving=0;
    if(rate<MIN_GRID||rate>MAX_GRID||phaseIndex<0||phaseIndex>=LOGIC_HZ)return 0;
    if(w<64||h<64||w>8192||h>8192||!similarView(from,to))return 0;
    p->sx=w/(double)to->w;p->sy=h/(double)to->h;
    if(p->sx>64||p->sy>64)return 0;
    p->index=phaseIndex;p->rate=rate;p->count=poseCount(phaseIndex,rate);
    p->from=*from;p->to=*to;
    double a=from->x*p->sx, b=from->y*p->sy, x=to->x*p->sx, y=to->y*p->sy;
    p->delta.x=pixel(x)-pixel(a);p->delta.y=pixel(y)-pixel(b);
    for(int i=0;i<p->count;i++){
        double t=phases(phaseIndex,i)/(double)rate;
        int dx=pixel(x)-pixel(a+(x-a)*t),dy=pixel(y)-pixel(b+(y-b)*t);
        p->pan[i].x=dx;p->pan[i].y=dy;
        p->cameraMoving|=(dx!=0||dy!=0);
    }
    p->enabled=1;
    return 1;
}
static int positionShift(const Path *p,Shift *s,double ox,double oy,double x,double y,int projectile){
    s->active=0;
    if(!p->enabled||(ox==x&&oy==y))return 0;
    // Do not connect a teleport or a discontinuity. Coordinates outside
    // the view margin do not justify extra work or a forced batch flush.
    if(!(magnitude(x-ox)<=p->to.w*(projectile?.09:.045) &&
         magnitude(y-oy)<=p->to.h*(projectile?.14:.07) &&
         magnitude(x-p->to.x-.5*p->to.w)<=p->to.w*.75 &&
         magnitude(y-p->to.y-.5*p->to.h)<=p->to.h*.85))return 0;
    double a=(ox-p->from.x)*p->sx,b=(oy-p->from.y)*p->sy;
    double u=(x-p->to.x)*p->sx,v=(y-p->to.y)*p->sy;
    for(int i=0;i<p->count;i++){
        double t=phases(p->index,i)/(double)p->rate;
        // Compose will add pan to the entire world. Account for it here
        // so an actor followed exactly by the camera stays fixed on screen.
        int dx=pixel(a+(u-a)*t)-pixel(u)-p->pan[i].x;
        int dy=pixel(b+(v-b)*t)-pixel(v)-p->pan[i].y;
        s->pixels[i].x=dx;s->pixels[i].y=dy;
        s->active|=dx!=0||dy!=0;
    }
    return s->active;
}
