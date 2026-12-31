/* Offline adapter tests. Use the production owner lookup over synthetic instances. */
#define main run_owner_tests
#include "test_owner.c"
#undef main
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#undef CHECK
#define CHECK(x) do { if(!(x)) {printf("FAIL at line %d\n",__LINE__);exit(1);} }while(0)
typedef unsigned UINT;
typedef struct {union{double real; int number;}; unsigned flags,kind;} UiValue;
static volatile BYTE fxLevels[12];
#define FX_FIXTURE 1
static UiValue *dispatch(void*,void*,UiValue*,int,unsigned,UiValue**);
#define sampleLamp dispatch
#include "friendly.h"
static unsigned sprites,explosions,lamps;
static float alpha;
static UiValue *original[6];
static double lamp;
BYTE drawShadow(void *a,int sprite,float frame,float x,float y,float sx,float sy,float angle,UINT colour,float opacity) {
    CHECK(frame==1 && x==2 && y==3 && sx==4 && sy==5 && angle==6 && colour==0x100abc);
    ++sprites;alpha=opacity;return 83;
}
void fxNativeSprite(void *s,float frame,float x,float y,float sx,float sy,float angle,UINT colour,float opacity){
    CHECK(s==(void*)0x1234);
    drawShadow(NULL,0,frame,x,y,sx,sy,angle,colour,opacity);
}
static float shot(BYTE *p, int sprite){
    unsigned n=sprites;
    CHECK(fxSprite(p,sprite,1,2,3,4,5,6,0x100abc,.5f)==83 && sprites==n+1);
    return alpha;
}
static float show(BYTE *p){
    putptr(image(),0x3ab5448,p);
    unsigned n=sprites;
    fxSelf((void*)0x1234,1,2,3,4,5,6,0x100abc,.5f);
    CHECK(sprites==n+1);
    return alpha;
}
int fxBeginWith(void *state,void **p,void **other,void *result){
    ++explosions;
    *other=*p;*p=result;
    return 1;
}
static UiValue *dispatch(void *a,void *b,UiValue *out,int count,unsigned fn,UiValue **v){
    CHECK(count==6 && fn==81);
    for(int i=0;i<6;++i)if(i!=3)CHECK(original[i]==v[i]);
    lamp=v[3]->real;
    ++lamps;
    return out;
}
static double light(BYTE *p){
    UiValue values[6]={{0}},out={0};
    values[3].real=0xffffff;
    for(int i=0;i<6;++i)original[i]=values+i;
    unsigned n=lamps;
    CHECK(fxLamp(p,NULL,&out,6,81,original)==&out && lamps==n+1);
    CHECK(values[3].real==0xffffff && original[3]==values+3);
    return lamp;
}
int main(void){
    CHECK(!run_owner_tests());
    memset(actors,0,sizeof actors);memset(buckets,0,sizeof buckets);
    put32(image(),FXO_TAR,72); put32(image(),FXO_PAPI,71);
    make(0,699,0);make(1,674,0);make(2,682,2);
    Fixture *fx=make(3,331,0),*blast=make(4,491,0);
    BYTE *s=fx->inst;
    const unsigned levels[]={10,25,50,75,100};
    for(unsigned i=0;i<5;i++)for(unsigned j=0;j<5;j++){
        unsigned a=levels[i], b=levels[j];
        fxLevels[8]=a;fxLevels[9]=b;
        put32(s,0xb8,331);
        fx->vars[0]=ref(1,idof(0)); CHECK(shot(s,25)==a/200.f);
        fx->vars[0]=ref(1,idof(1)); CHECK(shot(s,25)==b/200.f);
        fx->vars[0]=ref(1,idof(0));
        put32(s,0xb8,1138); CHECK(shot(s,25)==a/200.f);
        put32(s,0xb8,1134); CHECK(light(s)==((20+4*a/5)*255+50)/100*0x010101u);
        put32(s,0xb8,1277); CHECK(shot(s,25)==b/200.f);
        put32(s,0xb8,1182); CHECK(shot(s,25)==b/200.f);
        put32(s,0xb8,1039); CHECK(shot(s,514)==b/200.f && shot(s,513)==.5f && shot(s,512)==.5f);
        put32(s,0xb8,1040); CHECK(shot(s,517)==b/200.f && shot(s,516)==.5f);
        CHECK(light(s)==0xffffff);
        put32(s,0xb8,849); CHECK(show(s)==a/200.f);
        for(unsigned k=0;k<1480;++k){
            put32(s,0xb8,k);
            fx->vars[0]=ref(1,idof(0));fx->vars[1]=ref(0,21);
            CHECK(shot(s,fxMuzzle[k])==.5f && show(s)==.5f && light(s)==0xffffff);
            fx->vars[0]=ref(1,idof(2));fx->vars[1]=ref(0,17);
            CHECK(shot(s,fxMuzzle[k])==.5f && show(s)==.5f && light(s)==0xffffff);
            fx->vars[0]=real(-4);
            CHECK(shot(s,fxMuzzle[k])==.5f && light(s)==0xffffff);
        }
        fx->vars[0]=ref(1,idof(0));
    }
    fxLevels[8]=50;fxLevels[9]=25;
    int excluded[]={233,491,699,822,924,1039,1220,1246,1247,1379,1381};
    for(unsigned k=0;k<sizeof excluded/sizeof(int);++k){
        put32(s,0xb8,excluded[k]);
        CHECK(shot(s,25)==.5f && show(s)==.5f && light(s)==0xffffff);
    }
    put32(s,0xb8,740);
    CHECK(light(s)==0x999999);
    void *self=s,*other=NULL;
    CHECK(fxExplosion(NULL,&self,&other,blast->inst)==1 && self==blast->inst && other==s);
    CHECK(show(blast->inst)==.25f && light(blast->inst)==0x999999);
    put32(s,0xb8,1277);self=s;
    CHECK(fxExplosion(NULL,&self,&other,blast->inst)==1 && show(blast->inst)==.125f && light(blast->inst)==0x666666);
    put32(blast->inst,0xb4,idof(4)+512); CHECK(show(blast->inst)==.5f);
    put32(blast->inst,0xb4,idof(4)); fx->vars[1]=ref(0,21);self=s;
    CHECK(fxExplosion(NULL,&self,&other,blast->inst)==1 && show(blast->inst)==.5f && light(blast->inst)==0xffffff);
    CHECK(show(NULL)==.5f && shot(NULL,0)==.5f);
    printf("PASS all 25 level pairs x 1480 class IDs. %u sprite, %u light, %u explosion submissions.\n",sprites,lamps,explosions);
    return 0;
}
