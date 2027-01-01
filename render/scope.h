/* Source checks for specific 1.63.2 effects. Include after particles.h.
   No global changes to particle types, damage, actor state or blend modes. */
static unsigned v5Actor(const void *p){
    if(!fxoLive(p))return 0;
    UINT k=fxoWord(p,0xb8);
    if(k!=699 && !fxoCompanion(k))return 0;
    if(fxoInstance(fxoWord(p,0xb4))!=p ||
       fxoNumber(fxoField(p,FXO_FRIEND),0)!=21 ||
       fxoNumber(fxoField(p,FXO_FOE),0)!=17)return 0;
    return k==699 ? 1 : 2;
}
static unsigned v5Provoke(const void *s){
    return fxoLive(s) && fxoWord(s,0xb8)==1254 ? fxOwner(s) : 0;
}
static int v5Equal(const UiValue *v,int n){
    if(!v)return 0;
    switch(v->kind&0xffffffu){
        case 0:return v->real==(double)n;
        case 7:return v->number==n;
        default:return 0;
    }
}
#define V5SITE(rva) ((uintptr_t)__builtin_return_address(0)-(uintptr_t)image()==(rva)+5u)
UiValue *v5Particles(void *p,void *other,UiValue *out,int n,unsigned fn,UiValue **v){
    UiValue shade,*a[6];
    if(n==5 && v && v[0] && v[1] && v[2] && v[3] && v[4] && fxoLive(p) &&
       fn && fn<0x7fffffff && fn==fxoWord(image(),0x3a1d5b8)){
        unsigned ch=0;
        if(V5SITE(0x596bd4) && p!=other && v5Equal(v[4],5))
            ch=v5Actor(other); /* in with(foe) */
        else if(V5SITE(0x1eddfe3) && fxoWord(p,0xb8)==202 && fxSide(p)==21){
            /* Specific allied healing field only. No general tar==21 override. */
            const BYTE *aura=fxoInstance(fxoNumber(fxoField(p,FXO_PAPI),1));
            if(v5Actor(aura)==1)ch=1;
        }else if(V5SITE(0x209e153) && fxoWord(p,0xb8)==493 && fxOwner(p)==1 &&
                 fxoNumber(fxoField(p,0x3a2c388),0)==263)ch=1;
        unsigned pct=fxPct(ch),col=fxoWord(image(),0x3a18f98);
        if(pct<100 && col && col<0x7fffffff && col!=fn){
            for(int i=0;i<4;++i)a[i]=v[i];
            shade.kind=shade.flags=0;
            shade.real=(double)(((255*pct+50)/100)*0x010101u);
            v5Tint(&shade,v+1,V5SITE(0x596bd4)?V5_BURN:V5SITE(0x1eddfe3)?V5_BLESS:V5_FLOOR,ch,pct);
            a[4]=&shade;a[5]=v[4];
            return dispatch(p,other,out,6,col,a);
        }
    }
    return dispatch(p,other,out,n,fn,v);
}
extern UiValue *v5NativeReverse(void*,void*,UiValue*,int,UiValue**);
UiValue *v5Reverse(void *p,void *other,UiValue *out,int n,UiValue **v){
    UiValue shade,*a[8];
    unsigned ch=v5Provoke(p),pct=fxPct(ch);
    if(V5SITE(0x2640def) && pct<100 && n==8 && v && v5Equal(v[7],255) && fxColour(v[7],&shade,pct)){
        for(int i=0;i<7;i++)a[i]=v[i];
        v5Tint(&shade,v+2,V5_REVERSE,ch,pct);
        a[7]=&shade;v=a;
    }
    return v5NativeReverse(p,other,out,n,v);
}
/* Separate from RC4 explosion associations. Only compare cached identities;
   never dereference a saved pointer. Cap the table, replace on collision. */
typedef struct {const void *p; UINT id,scene; BYTE ch,shift;} V5Pull;
static V5Pull v5Tags[2048];
int v5Capture(void *state,void **cur,void **other,void *result){
    unsigned ch=V5SITE(0x2640247) && cur && other && *cur!=*other &&
        fxoLive(*cur) ? v5Provoke(*other) : 0;
    int n=fxBeginWith(state,cur,other,result);
    if(n==1 && cur && fxoLive(*cur) && fxoWord(*cur,0xb8)==252){
        UINT id=fxoWord(*cur,0xb4);
        V5Pull *tag=&v5Tags[id&2047];
        tag->p=*cur;tag->id=id;tag->ch=(BYTE)ch;tag->scene=0;tag->shift=0;
    }
    return n;
}
static unsigned v5TagChannel(const void *p){
    if(!fxoLive(p) || fxoWord(p,0xb8)!=252)return 0;
    UINT id=fxoWord(p,0xb4);
    const V5Pull *tag=&v5Tags[id&2047];
    return tag->id==id && tag->p==p && fxoInstance(id)==p ? tag->ch : 0;
}
static unsigned v5Light(const void *p,uintptr_t resume){
    unsigned ch=fxChannel(p,-1);
    if(ch || resume!=0x10149ee + 5u || !fxoLive(p))return ch;
    switch(fxoWord(p,0xb8)){
        case 1254:return v5Provoke(p);
        case 252:return v5TagChannel(p);
        case 493:return fxOwner(p)==1 && fxoNumber(fxoField(p,0x3a2c388),0)==263 ? 1 : 0;
        default:return 0;
    }
}
BYTE v5Draw(void *p,int sprite,float frame,float x,float y,float sx,float sy,float angle,UINT rgb,float alpha){
    unsigned ch=0;
    if(V5SITE(0x151891) && sprite==104 && frame==16.f && rgb==0x428df5)
        ch=v5Actor(p);
    else if(V5SITE(0x1c5ff77)||V5SITE(0x1c601e7)){
        ch=v5TagChannel(p);
        unsigned pct=fxPct(ch);
        if(ch && v5Low(pct) && fxRainDepth==1 && alpha>0.f && alpha<=1.f){
            V5Pull *tag=&v5Tags[fxoWord(p,0xb4)&2047];
            if(tag->scene!=(UINT)fxRainEpoch){
                tag->scene=(UINT)fxRainEpoch;
                UiValue a,b;int ix,iy;
                a.kind=b.kind=0;a.real=x;b.real=y;tag->shift=0;
                if(v5Coordinate(&a,&ix) && v5Coordinate(&b,&iy))
                    tag->shift=(BYTE)v5Shift(V5_LINE,ch,(255*pct+50)/100,ix,iy);
            }
            alpha*=1.f/(float)(1u<<tag->shift);
        }
    }
    return drawShadow(p,sprite,frame,x,y,sx,sy,angle,rgb,fxFade(ch,alpha));
}
#undef V5SITE
/* One logical tick per SYSTEM Begin Step. Forward the event in its entirety.
   An identity or room change starts a fresh epoch before any new emissions. */
static const void *v5System,*v5Room;
static UINT v5SystemId;
static void fxGroundReset(void);
extern void v5GameStep(void*,void*);
void v5BeginStep(void *p,void *other){
    const void *room=fxoPtr(image(),0x3dc6180);
    UINT id=p?fxoWord(p,0xb4):0;
    if(v5Room!=room || v5System!=p || id!=v5SystemId || v5Tick==0xffffffffu){
        v5Room=room;v5System=p;v5SystemId=id;
        v5Tick=0;
        fxGroundReset();
        for(UINT i=0;i<1024;i++)v5Grid[i].family=0;
        for(UINT i=0;i<512;i++)v5DrawGrid[i].family=0;
        for(UINT i=0;i<2048;i++)v5Tags[i].ch=0;
        for(UINT i=0;i<FX_FLASH_COUNT;i++)fxFlash[i].channel=0;
    }
    ++v5Tick;
    v5GameStep(p,other);
}
