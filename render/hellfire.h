/* Limit redundant friendly Hellfire layers only within a scene draw.
   The Step event still owns every particle, impact and damage roll. */
typedef struct {
    uint64_t scene;
    int x,y;
    BYTE used[2][2]; /* flight / impact, then player / summon */
} FxRainCell;
static FxRainCell fxRainCells[1024];
static uint64_t fxRainEpoch;
static unsigned fxRainDepth;

static int fxRainOver(const void *p,unsigned channel,unsigned impact){
    if(fxRainDepth!=1)return 0;
    unsigned pct=fxPct(channel);
    if(pct!=10 && pct!=25)return 0;
    float x=*(const float*)((const BYTE*)p+0xec);
    float y=*(const float*)((const BYTE*)p+0xf0);
    if(!(x>-16777216.f && x<16777216.f && y>-16777216.f && y<16777216.f))return 0;
    int ix=(int)(x/64.f),iy=(int)(y/64.f);
    ix-=x<(float)(ix*64);
    iy-=y<(float)(iy*64);
    UINT hash=(UINT)ix*73856093u ^ (UINT)iy*19349663u;
    for(unsigned i=0;i<4;i++){
        FxRainCell *cell=&fxRainCells[(hash+i)&1023u];
        if(cell->scene!=fxRainEpoch){
            cell->scene=fxRainEpoch;
            cell->x=ix;
            cell->y=iy;
            cell->used[0][0]=cell->used[0][1]=cell->used[1][0]=cell->used[1][1]=0;
        }else if(cell->x!=ix || cell->y!=iy)continue;
        BYTE *used=&cell->used[impact][channel-1];
        if(*used>=(pct==10 ? 2 : 4))return 1;
        ++*used;
        return 0;
    }
    return 0; /* Crowded hash bucket. Never cull an unrelated cell. */
}

#ifndef FX_FIXTURE
extern void fxGameRainDraw(void*,void*);
extern void drawScene(void*,float,float);
void fxRainScene(void *args,float w,float h){
    if(!fxRainDepth++)++fxRainEpoch;
#if FX_BASIC & 1
    sampleScene(args,w,h);
#else
    drawScene(args,w,h);
#endif
    --fxRainDepth;
}
void fxRainDraw(void *p,void *other){
    /* The original Draw_0 changes blend and filtering around one sprite.
       Skip the entire pair of state changes for each redundant draw. */
    if(fxRainDepth==1 && p && fxoWord(p,0xb8)==218 &&
       fxRainOver(p,fxChannel(p,-1),0))return;
    fxGameRainDraw(p,other);
}
#endif
