/* Read-only origin checks for Chronicon 1.63.2 / Steam build 27687625, x64.
   Include after stdint.h, windows.h and image(). Call only from the game's
   synchronous draw path on a live CInstance and a separately vetted effect.
   Never walk a pointer supplied in a script value. */
#ifndef CHRONICON_FX_OWNER_H
#define CHRONICON_FX_OWNER_H

typedef struct FxOwnerValue {
    union { uint64_t bits; double real; uint32_t small; } u;
    uint32_t flags, kind;
} FxOwnerValue;

enum {
    FXO_PAPI = 0x3a1cf48, FXO_TAR = 0x3a1d138,
    FXO_FRIEND = 0x3a1ce58, FXO_FOE = 0x3a1ceb8,
    FXO_REGISTRY = 0x38fe228, FXO_MASK = 0x38fe230,
    FXO_FIND = 0x28a5220
};

static uint32_t fxoWord(const void *p, uint32_t offset) {
    return *(const uint32_t *)((const BYTE *)p + offset);
}
static const BYTE *fxoPtr(const void *p, uint32_t offset) {
    return *(const BYTE *const *)((const BYTE *)p + offset);
}
static int fxoLive(const void *p) {
    return p && fxoWord(p, 0x74) == 1 && !(fxoWord(p, 0xb0) & 0x100001u)
        && fxoWord(p, 0xb4) >= 100000u && fxoWord(p, 0xb8) < 1480u
        && fxoPtr(p, 8) && fxoPtr(fxoPtr(p, 8), 0x10);
}
/* CInstance::GetYYVarRef may insert a missing field. Its inner map lookup
   has no insertion path. Use only that lookup and read the result in place. */
static const FxOwnerValue *fxoField(const void *p, uint32_t global) {
    const BYTE *base = image(), *map = fxoPtr(p, 8);
    uint32_t index = fxoWord(base, global);
    if (!map || index >= 0x7fffffffu || !fxoPtr(map, 0x10)) return 0;
#ifdef FX_OWNER_TEST_FIND
    return (const FxOwnerValue *)FX_OWNER_TEST_FIND(map, index);
#else
    typedef const FxOwnerValue *(*Lookup)(const void *, int);
    return ((Lookup)(base + FXO_FIND))(map, (int)index);
#endif
}
/* Only noone (-4) and an absent variable allow a missing-field fallback.
   An unrecognized kind, a stale reference or a malformed value blocks it. */
static int fxoPresent(const FxOwnerValue *v) {
    if (!v) return 0;
    switch (v->kind & 0xffffffu) {
    case 0: return v->u.bits != 0xc010000000000000ull;
    case 7: return v->u.small != 0xfffffffcu;
    case 10: return v->u.bits != 0xfffffffffffffffcull;
    default: return 1;
    }
}
static uint32_t fxoNumber(const FxOwnerValue *v, int instance) {
    if (!v) return 0;
    switch (v->kind & 0xffffffu) {
    case 15:
        if ((uint32_t)(v->u.bits >> 32) != (instance ? 0x04000001u : 0x01000000u)) return 0;
        return v->u.small;
    case 7: return v->u.small;
    case 10: return v->u.bits <= 0x7fffffffu ? v->u.small : 0;
    case 0: {
        double d = v->u.real;
        if (!(d >= 0 && d <= 2147483647.0)) return 0;
        uint32_t n = (uint32_t)d;
        return d == (double)n ? n : 0;
    }
    default: return 0;
    }
}
/* The runner's instance-ID hash table. Reject removed and inactive owners.
   Bound traversal even on a corrupt or excessively long collision chain. */
static const BYTE *fxoInstance(uint32_t id) {
    if (id < 100000u || id > 0x7fffffffu) return 0;
    const BYTE *base = image(), *buckets = fxoPtr(base, FXO_REGISTRY);
    uint32_t mask = fxoWord(base, FXO_MASK);
    if (!buckets || !mask || mask > 0xffffffu || (mask & (mask + 1u))) return 0;
    const BYTE *node = fxoPtr(buckets, (id & mask) * 16u);
    for (unsigned i = 0; i < 32 && node; ++i, node = fxoPtr(node, 8)) {
        if (fxoWord(node, 0x10) == id) {
            const BYTE *inst = fxoPtr(node, 0x18);
            return fxoLive(inst) && fxoWord(inst, 0xb4) == id ? inst : 0;
        }
    }
    return 0;
}
/* tar is a target class, NOT the identity of the caster. 17 targets enemy,
   21 targets friendly (do not dim), 0 is missing or otherwise inconclusive. */
static int fxSide(const void *self) {
    if (!fxoLive(self)) return 0;
    uint32_t target = fxoNumber(fxoField(self, FXO_TAR), 0);
    return target == 17 || target == 21 ? (int)target : 0;
}
static int fxHasOwner(const void *self) {
    return !fxoLive(self) || fxoWord(image(), FXO_PAPI) >= 0x7fffffffu
        || fxoPresent(fxoField(self, FXO_PAPI));
}
static int fxHasTarget(const void *self) {
    return !fxoLive(self) || fxoWord(image(), FXO_TAR) >= 0x7fffffffu
        || fxoPresent(fxoField(self, FXO_TAR));
}
static int fxoCompanion(uint32_t k) {
    /* 682/683 are hostile. Never test by pet name alone. */
    return k == 477 || k == 542 || (k >= 642 && k <= 681)
        || (k >= 684 && k <= 691) || k == 798 || k == 799 || k == 875 || k == 1337;
}
static int fxoDrone(uint32_t k) {
    /* Some Mechanist drones copy their player's papi straight into shots. */
    return (k >= 1037 && k <= 1044) || k == 1182 || k == 1241 || k == 1277
        || k == 716 || k == 717 || k == 924 || k == 953 || k == 1180 || k == 1181
        || k == 1246 || k == 1247 || k == 1291 || k == 1292;
}
static int fxOwner(const void *self) {
    int drone = 0;
    /* Only known drone/turret proxies may bridge a second owner link.
       A missing target, an unknown proxy or a cycle keeps the stock draw. */
    for (unsigned depth = 0; depth < 4; ++depth) {
        if (fxSide(self) != 17) return 0;
        uint32_t k = fxoWord(self, 0xb8);
        if (fxoDrone(k)) drone = 1;
        else if (depth || k == 233 || k == 429 || k == 488 || k == 822 || k == 844
                 || (k >= 963 && k <= 983) || (k >= 1216 && k <= 1221)
                 || (k >= 1378 && k <= 1381)) return 0;
        const BYTE *p = fxoInstance(fxoNumber(fxoField(self, FXO_PAPI), 1));
        if (!p || p == self) return 0;
        uint32_t actor = fxoWord(p, 0xb8);
        if (actor == 699 || fxoCompanion(actor)) {
            if (fxoNumber(fxoField(p, FXO_FRIEND), 0) != 21
                || fxoNumber(fxoField(p, FXO_FOE), 0) != 17) return 0;
            return actor == 699 && !drone ? 1 : 2;
        }
        self = p;
    }
    return 0;
}
#endif
