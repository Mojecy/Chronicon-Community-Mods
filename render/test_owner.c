/* Synthetic CInstance, RValue and ID bucket fixture. No live game required. */
#include <stdint.h>
#ifdef FXO_COMPILE_ONLY
#include <windows.h>
extern BYTE *image(void);
#include "fx_owner.h"
int owner_if_known(const void *p) {
    return fxHasOwner(p) && fxHasTarget(p) && fxSide(p) == 17 ? fxOwner(p) : 0;
}
#else
typedef unsigned char BYTE;
static _Alignas(16) BYTE fake_image[0x3ab5450];
static BYTE *image(void) { return fake_image; }
static const void *test_find(const void *, unsigned);
#define FX_OWNER_TEST_FIND test_find
#include "fx_owner.h"
typedef struct Fixture {
    _Alignas(16) BYTE inst[0xc0], node[32], map[24];
    FxOwnerValue vars[4];
    unsigned absent;
} Fixture;
static Fixture actors[8];
static _Alignas(16) BYTE buckets[16*8];
static void put32(BYTE *b, unsigned off, uint32_t v) { *(uint32_t *)(b+off) = v; }
static void putptr(BYTE *b, unsigned off, const BYTE *p) { *(const BYTE **)(b+off) = p; }
static const void *test_find(const void *map, unsigned key) {
    if (key < 71 || key > 74) return 0;
    for (int i=0;i<8;++i) if (actors[i].map == map)
        return actors[i].absent & (1u << (key - 71)) ? 0 : actors[i].vars+(key-71);
    return 0;
}
static FxOwnerValue ref(int instance, unsigned x) {
    FxOwnerValue v = { .u.bits = (instance ? 0x0400000100000000ull : 0x0100000000000000ull) | x,
                       .flags = 0, .kind = 15 };
    return v;
}
static FxOwnerValue real(double d) {
    FxOwnerValue v = { .u.real = d, .flags = 0, .kind = 0 };
    return v;
}
static uint32_t idof(unsigned index) {return 100000+index*8;}
static Fixture *make(unsigned index,unsigned k,unsigned owner) {
    Fixture *a = &actors[index];
    putptr(a->inst,8,a->map);
    put32(a->inst,0x74,1);
    put32(a->inst,0xb4,idof(index));
    put32(a->inst,0xb8,k);
    putptr(a->map,0x10,(const BYTE *)a->vars);
    put32(a->node,0x10,idof(index));
    putptr(a->node,0x18,a->inst);
    putptr(a->node,8,fxoPtr(buckets,0));
    putptr(buckets,0,a->node);
    a->vars[0] = ref(1,idof(owner));
    a->vars[1] = ref(0,17);
    a->vars[2] = ref(0,21);
    a->vars[3] = ref(0,17);
    return a;
}
#define CHECK(x) do { if (!(x)) return __LINE__; } while(0)
int main(void) {
    putptr(image(),FXO_REGISTRY,buckets);
    put32(image(),FXO_MASK,7);
    put32(image(),FXO_PAPI,71);
    put32(image(),FXO_TAR,72);
    put32(image(),FXO_FRIEND,73);
    put32(image(),FXO_FOE,74);
    Fixture *player=make(0,699,0), *pet=make(1,674,0), *enemy=make(2,682,2);
    Fixture *rocket=make(3,1043,0), *effect=make(4,1277,0), *proxy=make(5,1040,0);
    BYTE *s=effect->inst;
    CHECK(fxSide(s)==17 && fxHasOwner(s) && fxHasTarget(s) && fxOwner(s)==2);
    put32(s,0xb8,1083);
    CHECK(fxOwner(s)==1);
    effect->vars[0]=ref(1,idof(1));
    CHECK(fxOwner(s)==2);
    put32(pet->inst,0xb8,683);
    CHECK(!fxOwner(s));
    effect->vars[0]=ref(1,idof(2));
    CHECK(!fxOwner(s));
    enemy->vars[2]=ref(0,17);
    enemy->vars[3]=ref(0,21);
    effect->vars[1]=ref(0,21);
    CHECK(fxSide(s)==21 && !fxOwner(s));
    effect->vars[0]=ref(1,idof(0));
    CHECK(!fxOwner(s));
    effect->vars[1]=ref(0,17);
    player->vars[3]=ref(0,21);
    CHECK(!fxOwner(s));
    player->vars[3]=ref(0,17);
    player->absent=4;
    CHECK(!fxOwner(s));
    player->absent=0;
    effect->vars[0]=ref(1,idof(3));
    CHECK(fxOwner(s)==2);
    rocket->vars[1]=ref(0,21);
    CHECK(!fxOwner(s));
    rocket->vars[1]=ref(0,17);
    rocket->vars[0]=ref(1,idof(5));
    CHECK(fxOwner(s)==2);
    proxy->vars[0]=ref(1,idof(3));
    CHECK(!fxOwner(s));
    effect->vars[0]=ref(1,idof(7));
    CHECK(fxHasOwner(s) && !fxOwner(s));
    effect->vars[0]=ref(0,idof(0));
    CHECK(fxHasOwner(s) && !fxOwner(s));
    effect->vars[0]=real(100000.5);
    CHECK(!fxOwner(s));
    effect->vars[0]=real(100000);
    effect->vars[1]=real(17);
    CHECK(fxOwner(s)==1);
    for (unsigned k=0;k<1480;k++) {
        put32(s,0xb8,k);
        effect->vars[1]=ref(0,21);
        CHECK(fxSide(s)==21 && !fxOwner(s));
        effect->vars[1]=ref(0,17);
        effect->vars[0]=ref(1,idof(2));
        CHECK(!fxOwner(s));
        effect->vars[0]=ref(1,idof(0));
        if (k==233 || k==822 || k==983 || k==1220 || k==1381) CHECK(!fxOwner(s));
    }
    put32(s,0xb8,1083);
    put32(player->inst,0xb0,1);
    CHECK(!fxOwner(s));
    put32(player->inst,0xb0,0);
    put32(player->inst,0xb4,100003);
    CHECK(!fxOwner(s));
    put32(player->inst,0xb4,idof(0));
    put32(image(),FXO_MASK,6);
    CHECK(!fxOwner(s));
    put32(image(),FXO_MASK,7);
    CHECK(fxOwner(s)==1);
    effect->vars[0]=real(-4);
    effect->vars[1]=real(-4);
    CHECK(!fxHasOwner(s) && !fxHasTarget(s) && !fxSide(s) && !fxOwner(s));
    effect->vars[0].kind=6;
    effect->vars[1].kind=5;
    CHECK(fxHasOwner(s) && fxHasTarget(s) && !fxSide(s) && !fxOwner(s));
    effect->absent=3;
    CHECK(!fxHasOwner(s) && !fxHasTarget(s) && !fxSide(s) && !fxOwner(s));
    put32(image(),FXO_PAPI,0xffffffffu);
    put32(image(),FXO_TAR,0xffffffffu);
    CHECK(fxHasOwner(s) && fxHasTarget(s) && !fxSide(s) && !fxOwner(s));
    CHECK(fxHasOwner(0) && fxHasTarget(0) && !fxSide(0) && !fxOwner(0));
    return 0;
}
#endif
