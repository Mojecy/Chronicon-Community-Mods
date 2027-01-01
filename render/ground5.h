/* 1.63.2, build 27687625. One monster spell and one additive duplicate.
   The warning, first lava sprite, blend changes and alarms remain native. */
extern UiValue *fxGameGroundCircle(void*,void*,UiValue*,int,UiValue**);
enum {
    FXG_ACTIVE=0x3a14458, FXG_FADE=0x3a143d8, FXG_RANGE=0x3a18fd8,
    FXG_READY=0x3a94510, FXG_FOLLOW=0x3a25018, FXG_COL=0x3a19098
};
typedef struct {
    const void *pit,*circle;
    UINT id,marker,caster,born;
} FxGroundPair;
static FxGroundPair fxGroundPairs[1024];
static struct {UINT id;float x,y;} fxGroundSeen[512];
static UINT fxGroundCount;
static uint64_t fxGroundScene;
static void fxGroundReset(void){
    for(UINT i=0;i<1024;i++)fxGroundPairs[i].id=0;
    fxGroundCount=0;
}
static int fxGroundFlag(const void *p,UINT field,int expected){
    const FxOwnerValue *v=fxoField(p,field);
    if(!v)return 0;
    switch(v->kind&0xffffffu){
        case 0:case 13:return v->u.real==(double)expected;
        case 7:return v->u.small==(UINT)expected;
        default:return 0;
    }
}
/* Re-resolve IDs from the live registry. Never dereference stored pointers.
   The circle follows its own pit, not the caster or a nearby target. */
static const void *fxGroundCheck(const void *p,UINT id,UINT caster,UINT marker,int active){
    const BYTE *enemy=fxoInstance(caster),*circle=fxoInstance(marker);
    if(!enemy || !circle || fxoInstance(id)!=p || fxoWord(circle,0xb8)!=822)return 0;
    UINT k=fxoWord(enemy,0xb8);
    if(k==699 || fxoCompanion(k) || fxoDrone(k) ||
       fxoNumber(fxoField(enemy,FXO_FRIEND),0)!=17 ||
       fxoNumber(fxoField(enemy,FXO_FOE),0)!=21 ||
       fxSide(p)!=21 || fxoNumber(fxoField(p,FXO_PAPI),1)!=caster ||
       !fxGroundFlag(p,FXG_ACTIVE,active) || !fxGroundFlag(p,FXG_FADE,0) ||
       fxoNumber(fxoField(p,FXG_RANGE),0)!=18 ||
       fxoNumber(fxoField(circle,FXO_PAPI),1)!=id ||
       fxoNumber(fxoField(circle,FXG_RANGE),0)!=18 ||
       fxoNumber(fxoField(circle,FXG_COL),0)!=4361717 ||
       !fxGroundFlag(circle,FXG_FOLLOW,1) || !fxGroundFlag(circle,FXG_READY,1) ||
       !fxGroundFlag(circle,FXG_FADE,0))return 0;
    return circle;
}
UiValue *fxGroundMark(void *p,void *other,UiValue *out,int n,UiValue **args){
    /* spell_the_floor_is_lava_Other_10 calls this inside with(new pit).
       Let the original create the warning and return its actual instance ID. */
    UiValue *result=fxGameGroundCircle(p,other,out,n,args);
    if(fxLevels[10]!=0xab || (uintptr_t)__builtin_return_address(0)-(uintptr_t)image()!=0x2758b43 ||
       !fxoLive(p) || fxoWord(p,0xb8)!=551)return result;
    UINT id=fxoWord(p,0xb4);
    FxGroundPair *pair=&fxGroundPairs[id&1023];
    pair->id=0;
    if(!v5Tick || !out || result!=out || n!=6 || !args || !fxoLive(other) ||
       fxoWord(other,0xb8)!=1361)return result;
    FxOwnerValue value;
    __builtin_memcpy(&value,result,sizeof(value));
    UINT marker=fxoNumber(&value,1),caster=fxoNumber(fxoField(other,FXO_PAPI),1);
    const void *circle=fxGroundCheck(p,id,caster,marker,0);
    if(circle){
        pair->pit=p;pair->id=id;pair->caster=caster;
        pair->circle=circle;pair->marker=marker;pair->born=v5Tick;
    }
    return result;
}
static int fxGroundOverlap(const void *p,float x,float y){
    if(!fxoLive(p) || fxoWord(p,0xb8)!=551 ||
       !(x>-16777216.f && x<16777216.f && y>-16777216.f && y<16777216.f))return 0;
    UINT id=fxoWord(p,0xb4);
    const FxGroundPair *pair=&fxGroundPairs[id&1023];
    /* Stock alarm[0] is 420 ticks plus the 15-tick arm delay. */
    if(pair->id!=id || pair->pit!=p || v5Tick-pair->born>435u ||
       fxGroundCheck(p,id,pair->caster,pair->marker,1)!=pair->circle)return 0;
    if(fxGroundScene!=fxRainEpoch){fxGroundScene=fxRainEpoch;fxGroundCount=0;}
    if(fxGroundCount>=512)return 0;
    /* Up to 25 x 15 floor tiles, on a 32-unit grid. Compare the actual
       radius-18 disks, not the larger halos. Keep the first at full power. */
    int overlap=0;
    for(UINT i=0;i<fxGroundCount;i++){
        if(fxGroundSeen[i].id==id)return 0;
        float dx=x-fxGroundSeen[i].x,dy=y-fxGroundSeen[i].y;
        if(dx*dx+dy*dy<36.f*36.f)overlap=1;
    }
    fxGroundSeen[fxGroundCount].id=id;
    fxGroundSeen[fxGroundCount].x=x;
    fxGroundSeen[fxGroundCount++].y=y;
    return overlap;
}
BYTE fxGroundGlow(void *p,int sprite,float frame,float x,float y,float sx,float sy,
                  float angle,UINT rgb,float alpha){
    /* The first sprite (0x20eb8ae) never enters this adapter. The second
       uses scale 18/20 + .1 and image_alpha * .2. Forward every draw. */
    if(fxLevels[10]==0xab && fxRainDepth==1 && fxRainEpoch &&
       (uintptr_t)__builtin_return_address(0)-(uintptr_t)image()==0x20ebda3 &&
       sprite==801 && sx==1.f && sy==1.f && angle==0.f && alpha>0.f && alpha<=.2f &&
       fxGroundOverlap(p,x,y))alpha*=.5f;
    return drawShadow(p,sprite,frame,x,y,sx,sy,angle,rgb,alpha);
}
