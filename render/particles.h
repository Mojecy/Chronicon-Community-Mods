/* Direct visual calls only. The table comes from the same list link.py
   validates against the original executable. It never contains a shared
   particle constructor, a target marker or an enemy warning routine. */
typedef struct { UINT resume; unsigned short object; BYTE argc; UINT tint; } FxSite;
static const FxSite fxSites[]={
#include "particle_table.inc"
};
static const FxSite *fxSite(const void *caller,int argc){
    uintptr_t pc=(uintptr_t)caller-(uintptr_t)image();
    unsigned lo=0,hi=sizeof(fxSites)/sizeof(*fxSites);
    while(lo<hi){
        unsigned mid=lo+(hi-lo)/2;
        const FxSite *q=fxSites+mid;
        if(pc==q->resume)return argc==q->argc?q:NULL;
        if(pc<q->resume)hi=mid;
        else lo=mid+1;
    }
    return NULL;
}
static unsigned fxEmission(const FxSite *site,const void *p){
    if(!site)return 0;
    /* Only dedicated player procs (verified by the direct call chain).
       'self' can be the marked target for these, not the caster. */
    if(!site->object)return 1;
    if(!fxoLive(p) || fxoWord(p,0xb8)!=site->object)return 0;
    unsigned owner=fxOwner(p);
    if(owner==1 && fxKinds[site->object]==2)owner=2;
    return owner;
}
#define FX_CALL_SITE() fxSite(__builtin_return_address(0),count)
#define FX_ARGS void *p,void *other,UiValue *out,int count,UiValue **argv
extern UiValue *fxGameNova(FX_ARGS);
extern UiValue *fxGameColour(FX_ARGS);
extern UiValue *fxGameSimple(FX_ARGS);

/* The plain and tinted rings share the same emission loop. Only convert
   specifically audited white, additive rings. The extra argument is RGB.
   No sampling, particle thinning, extra draws or changes to shared types. */
UiValue *fxNova(FX_ARGS){
    UiValue *args[9], tint;
    unsigned channel=fxEmission(FX_CALL_SITE(),p),pct=fxPct(channel);
    if(pct<100 && count==8 && argv){
        for(int i=0;i<8;i++)args[i]=argv[i];
        tint.flags=tint.kind=0;
        tint.real=(double)(((255*pct+50)/100)*0x010101u);
        v5Tint(&tint,argv+2,V5_RING,channel,pct);
        args[8]=&tint;
        return fxGameColour(p,other,out,9,args);
    }
    return fxGameNova(p,other,out,count,argv);
}
#define FX_TINTED(name,original,n) \
UiValue *name(FX_ARGS){ \
    UiValue *args[n], tint; \
    unsigned channel=fxEmission(FX_CALL_SITE(),p),pct=fxPct(channel); \
    if(pct<100 && count==n && argv && fxColour(argv[n-1],&tint,pct)){ \
        for(int i=0;i<n-1;i++)args[i]=argv[i]; \
        v5Tint(&tint,argv+2,V5_RING,channel,pct); \
        args[n-1]=&tint; \
        argv=args; \
    } \
    return original(p,other,out,count,argv); \
}
FX_TINTED(fxSimple,fxGameSimple,8)
FX_TINTED(fxRingColour,fxGameColour,9)
#undef FX_TINTED
#undef FX_ARGS

/* Direct trails use the six-argument runtime dispatcher, unlike the ring
   scripts. For plain single-colour trails preserve the stock count at [5].
   The name lookup indices are initialized by the original runner. */
UiValue *fxTrail(void *p,void *other,UiValue *out,int count,unsigned fn,UiValue **argv){
    UiValue *args[6], src,tint;
    const FxSite *site=FX_CALL_SITE();
    unsigned channel=fxEmission(site,p),pct=fxPct(channel);
    if(argv && pct<100 && fn<0x7fffffffu){
        unsigned color=fxoWord(image(),0x3a12ec8),colour=fxoWord(image(),0x3a18f98);
        unsigned plain=fxoWord(image(),0x3a1d5b8);
        src.flags=src.kind=0;
        src.real=(double)site->tint;
        int add=count==5 && site->tint && fn==plain && colour && colour<0x7fffffffu && plain!=colour;
        if((add || (count==6 && (fn==color || fn==colour) && fn!=plain)) &&
           fxColour(add?&src:argv[4],&tint,pct)){
            for(int i=0;i<4;i++)args[i]=argv[i];
            v5Tint(&tint,argv+1,V5_WAKE,channel,pct);
            args[4]=&tint;
            args[5]=argv[count-1];
            if(add)fn=colour;
            count=6;
            argv=args;
        }
    }
    return dispatch(p,other,out,count,fn,argv);
}
#undef FX_CALL_SITE
