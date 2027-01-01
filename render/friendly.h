/* Synchronous graphics adapters only. No writes to any game instance,
   palette, simulation state or graphics state. */
#include "fx_kinds.h"
extern BYTE drawShadow(void*,int,float,float,float,float,float,float,UINT,float);
extern void fxNativeSprite(void*,float,float,float,float,float,float,UINT,float);
extern int fxBeginWith(void*,void**,void**,void*);
#ifndef FX_FIXTURE
const volatile BYTE fxLevels[12]={'C','H','R','V','F','X','1','2',100,100,0xaa,0x55};
#endif
typedef struct { const void *instance; UINT id; BYTE channel, rain; } FxFlash;
enum { FX_FLASH_COUNT=4096 };
static FxFlash fxFlash[FX_FLASH_COUNT];
static FxFlash *fxFlashSlot(UINT id){return fxFlash+(id&(FX_FLASH_COUNT-1));}

static unsigned fxChannel(const void *p, int sprite) {
    if(!p || fxoWord(p,0x74)!=1)return 0;
    UINT k=fxoWord(p,0xb8);
    if(k>=1480)return 0;
    if(k==491){
        UINT id=fxoWord(p,0xb4);
        const FxFlash *f=fxFlashSlot(id);
        return f->instance==p && f->id==id ? f->channel : 0;
    }
    unsigned cls=fxKinds[k];
    if(!cls){
        /* Turrets: only the direct muzzle layer while firing. */
        if(!fxMuzzle[k] || sprite!=(int)fxMuzzle[k])return 0;
        cls=2;
    }
    int owner=fxOwner(p);
    if(owner!=1 && owner!=2)return 0;
    return cls==2 ? 2 : (unsigned)owner;
}
static unsigned fxPct(unsigned channel) {
    if(channel!=1 && channel!=2)return 100;
    unsigned v=fxLevels[7+channel];
    return v==10 || v==25 || v==50 || v==75 ? v : 100;
}
#include "hellfire.h"
static float fxFade(unsigned channel,float alpha) {
    unsigned pct=fxPct(channel);
    return pct==100 || !(alpha>0.f && alpha<=1.f) ? alpha : alpha*((float)pct/100.f);
}
BYTE fxSprite(void *p,int sprite,float frame,float x,float y,float sx,float sy,float angle,UINT colour,float alpha){
    return drawShadow(p,sprite,frame,x,y,sx,sy,angle,colour,fxFade(fxChannel(p,sprite),alpha));
}
void fxSelf(void *sprite,float frame,float x,float y,float sx,float sy,float angle,UINT colour,float alpha){
    const void *p=fxoPtr(image(),0x3ab5448);
    if(p && fxoWord(p,0x74)==1){
        UINT k=fxoWord(p,0xb8);
        if(k==491 || k==290 || k==849 || k==997 || k==1151 || k==1386){
            unsigned channel=fxChannel(p,-1);
            /* fxChannel verified the exact instance and ID for this flash. */
            if(k==491 && channel && fxFlashSlot(fxoWord(p,0xb4))->rain &&
               fxRainOver(p,channel,1))return;
            alpha=fxFade(channel,alpha);
        }
    }
    fxNativeSprite(sprite,frame,x,y,sx,sy,angle,colour,alpha);
}
/* Only observe the stock 'with (instance_create(..., obj_explosion))'
   transition. A collision discards the old association. Never traverse
   a cached pointer, and explicitly invalidate the slot for hostile FX. */
int fxExplosion(void *state,void **current,void **other,void *result){
    unsigned channel=0;
    if(current && *current && fxoWord(*current,0x74)==1 && fxoWord(*current,0xb8)!=491)
        channel=fxChannel(*current,-1);
    BYTE rain=channel && fxoWord(*current,0xb8)==218;
    int count=fxBeginWith(state,current,other,result);
    if(count==1 && current && fxoLive(*current) && fxoWord(*current,0xb8)==491){
        UINT id=fxoWord(*current,0xb4);
        FxFlash *f=fxFlashSlot(id);
        f->channel=(BYTE)channel;
        f->rain=rain;
        f->id=id;
        f->instance=*current;
    }
    return count;
}
static int fxColour(const UiValue *src,UiValue *dst,unsigned pct){
    /* Some YYC numeric temporaries (notably both Expulsion branches)
       initialize only the value and type. Never inspect or copy their
       unused flags. Construct a fresh, canonical numeric colour instead. */
    if(!src)return 0;
    unsigned kind=src->kind&0xffffffu;
    UINT c;
    if(!kind){
        if(!(src->real>=0. && src->real<=16777215.))return 0;
        c=(UINT)src->real;
        if(src->real!=(double)c)return 0;
    }else if(kind==7){
        c=(UINT)src->number;
        if(c>0xffffffu)return 0;
    }else return 0;
    if(!c)return 0;
    UINT rgb=(((c&255)*pct+50)/100)
            |(((((c>>8)&255)*pct+50)/100)<<8)
            |(((((c>>16)&255)*pct+50)/100)<<16);
    dst->flags=0;
    dst->kind=kind;
    dst->real=0.;
    if(!kind)dst->real=(double)rgb;
    else dst->number=(int)rgb;
    return 1;
}
#ifndef FX_FIXTURE
#include "density.h"
static unsigned v5Light(const void*,uintptr_t);
#endif
UiValue *fxLamp(void *p,void *other,UiValue *out,int count,unsigned fn,UiValue **argv){
    UiValue *local[6], colour;
    if(count==6 && argv){
#ifdef FX_FIXTURE
        unsigned channel=fxChannel(p,-1);
#else
        unsigned channel=v5Light(p,(uintptr_t)__builtin_return_address(0)-(uintptr_t)image());
#endif
        unsigned pct=fxPct(channel);
        /* Leave a small pool of terrain light. Only the two spell loops
           call this adapter. Neither the player nor ambient lamp does. */
        if(pct<100 && fxColour(argv[3],&colour,20+4*pct/5)){
#ifndef FX_FIXTURE
            v5Tint(&colour,argv,V5_LAMP,channel,pct);
#endif
            for(int i=0;i<6;i++)local[i]=argv[i];
            local[3]=&colour;
            argv=local;
        }
    }
#if FX_BASIC & 1
    return sampleLamp(p,other,out,count,fn,argv);
#else
    return dispatch(p,other,out,count,fn,argv);
#endif
}
