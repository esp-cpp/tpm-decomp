#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001F9CC);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001FA84);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001FAB0);
#else
/* Trails behind what moves: sixteen that go with something, 32 lists of what is left of them. */
typedef struct {
    /* 0x00 */ s32 xy; /* on the screen */
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 on;
    /* 0x0C */ s32 unkC[2];
    /* 0x14 */ s32 cue; /* (the GTE's, by its depth) */
    /* 0x18 */ u32 packets; /* the last one of its list */
    /* 0x1C */ void* first;
    /* 0x20 */ SVec at;
    /* 0x28 */ u32 mode;
    /* 0x2C */ s32 unk2C[5];
} Trail; /* size = 0x40 */
typedef struct {
    void* trail;
    void* points;
} TrailList;
extern Trail D_800B4250[16];
extern TrailList D_800B4650[32];
extern u32 D_800B4750; /* a bit for each that is used */
typedef struct {
    /* 0x0 */ u32* last;
    /* 0x4 */ void* first;
    /* 0x8 */ s32 cue;
    /* 0xC */ s32 at;
} TrailDraw; /* size = 0x10 */
extern TrailDraw D_800B4754[16];
s32 RotTransPers(SVec* v, s32* xy, s32* p, s32* flag);
void* func_8005B67C(u32* used, TrailList* lists, void* packets);
/* the packets from `packets` on: where they end; how many lists, and the lists */
void* func_8001FAB0(void* packets, s32 unused, TrailDraw** lists, s32* count) {
    s32 flag;
    s32 i, n;
    u32 before;
    u32* p;
    func_80084368();
    for (i = 0; i < 16; i++) {
        if (D_800B4250[i].on) {
            RotTransPers(&D_800B4250[i].at, &D_800B4250[i].xy, &D_800B4250[i].cue, &flag);
        }
        D_800B4250[i].packets = 0;
        D_800B4250[i].first = NULL;
    }
    before = D_800B4750;
    p = func_8005B67C(&D_800B4750, D_800B4650, ADDR24(packets));
    before ^= D_800B4750;
    for (i = 0; i < 32; i++) {
        if (before & (1 << i)) {
            func_80011DC4(D_800B4650[i].points);
            D_800B4650[i].points = NULL;
        }
    }
    n = 0;
    for (i = 0; i < 16; i++) {
        Trail* t = &D_800B4250[i];
        if (t->first != NULL) {
            s32 at;
            p[0] = TAG(1, t->packets);
            p[1] = t->mode;
            D_800B4754[n].last = p;
            D_800B4754[n].first = t->first;
            D_800B4754[n].cue = t->cue;
            at = func_800848A4(&t->at) - 16;
            p += 2;
            if (at < 0) {
                at = 0;
            } else if (at >= 0x40E) {
                at = 0x40D;
            }
            D_800B4754[n].at = at;
            n++;
        }
    }
    if (count != NULL) {
        *count = n;
    }
    if (lists != NULL) {
        *lists = D_800B4754;
    }
    return p;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001FD00);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001FF0C);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001FF90);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002003C);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800201C4);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80020350);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800206EC);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80020768);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80020798);
#else
/* Particles: sixteen places they come from, each with a list of its own. */
typedef struct Particle {
    /* 0x00 */ struct Particle* next;
    /* 0x04 */ u32 from, to; /* colors (its life counts down) */
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s16 x, y;
    /* 0x14 */ s16 vx, vy;
    /* 0x18 */ s16 dragX, dragY; /* what is left of the speed, of 256 */
    /* 0x1C */ s16 z;
    /* 0x1E */ s16 life;
    /* 0x20 */ s16 aging;
    /* 0x22 */ s16 swayX, swayY; /* angles */
    /* 0x26 */ s16 swaySpeedX, swaySpeedY;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s16 vz;
    /* 0x2E */ s16 swaySizeX, swaySizeY;
} Particle; /* size = 0x34 */
SIZE(Particle, 0x34);
typedef struct {
    /* 0x00 */ s32 every, count; /* so many frames, so many at a time */
    /* 0x08 */ s16 x, unkA;
    /* 0x0C */ s16 y, unkE;
    /* 0x10 */ s16 z, unk12;
    /* 0x14 */ s16 randomX, unk16, randomY, unk1A, randomZ, unk1E; /* (masks) */
    /* 0x20 */ s16 life, aging;
    /* 0x24 */ s16 randomLife, randomAging;
    /* 0x28 */ s16 sway[6];       /* swayX, swayY, their speeds, their sizes */
    /* 0x34 */ s16 randomSway[6];
    /* 0x40 */ s16 size, randomSize;
    /* 0x44 */ s16 vz, randomVz;
    /* 0x48 */ u32 from, to;
    /* 0x50 */ s16 turnX, turnY;  /* added to swayX, swayY with each */
    /* 0x54 */ s16 dragX, dragY;
} ParticleKind;
AT(ParticleKind, dragX, 0x54);
typedef struct {
    /* 0x00 */ s32 unk0[2];
    /* 0x08 */ struct { s16 x, y, z; u16 flags; }* source; /* what they come from; 1: it is gone */
    /* 0x0C */ s32 on;
    /* 0x10 */ s32 timer;
    /* 0x14 */ s16 x, y, z; /* where that was */
    /* 0x1A */ u16 flags;   /* 4: once */
    /* 0x1C */ s16 vx, vy;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 at[2];
    /* 0x2C */ ParticleKind* kind;
    /* 0x30 */ Particle* first;
} ParticleSource; /* size = 0x34 */
SIZE(ParticleSource, 0x34);
extern ParticleSource D_800B4F08[16];
extern s32 D_800B4EF8; /* how many there are */
#define PARTICLES_MOST 256
extern struct {
    u8* packets;
    s32 unk4[2];
    s32 depth;
} D_800B5248;
extern s16 D_8007B03C[512]; /* sines: a turn and a quarter, and more */
/* pictures the billboards are of */
typedef struct {
    /* 0x00 */ s32 unk0[3];
    /* 0x0C */ s16 unkC;
    /* 0x0E */ u16 unkE;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 first;
} Picture; /* size = 0x18 */
extern Picture D_80078FEC[];
/* they move on, and are drawn */
void func_80020798(void) {
    s32 i;
    for (i = 0; i < 16; i++) {
        ParticleSource* src = &D_800B4F08[i];
        Particle* p = src->first;
        Particle* last = NULL;
        Billboard* b = SCRATCH(0);
        s32 n = 0;
        s32 depth;
        D_800B5248.packets = D_80088A08;
        depth = func_800848A4(src->at) - 6;
        if (depth < 0) {
            depth = 0;
        } else if (depth >= 1024) {
            depth = 1023;
        }
        D_800B5248.depth = depth;
        while (p != NULL) {
            Particle* next = p->next;
            s32 life = p->life;
            s32 sway;
            u32 size;
            if (life > 255) {
                life = 255;
            }
            sway = 63 - (life >> 2);
            b->x = p->x + (sway * (D_8007B03C[(p->swayX * 2) & 0x1FE] * p->swaySizeX) >> 19);
            b->y = p->y + (sway * (D_8007B03C[(p->swayY * 2 + 128) & 0x1FF] * p->swaySizeY) >> 19);
            b->z = p->z;
            /* small, big in the middle of its life, small */
            b->size = life < 128 ? life + 32 : 287 - life;
            if (b->size == 0) {
                b->size = 1;
            }
            size = b->size * src->kind->size;
            b->size = size > 0xFFFE ? 0xFFFE : size;
            b->picture = ((life >> 4) + D_80078FEC[7].first) << 12;
            func_8005D970(p->from, p->to, life);
            b->color = func_8005DA3C();
            b++;
            if (++n == BILLBOARDS) {
                b = SCRATCH(0);
                func_80084AF8(b, BILLBOARDS);
                n = 0;
            }
            if (life < p->aging) {
                if (last != NULL) {
                    last->next = next;
                } else {
                    src->first = next;
                }
                func_80011DC4(p);
                D_800B4EF8--;
            } else {
                s32 vx = p->vx;
                s32 vy = p->vy;
                last = p;
                p->x += vx;
                p->y += vy;
                p->vx = vx * p->dragX >> 8;
                p->vy = vy * p->dragY >> 8;
                p->swayX += p->swaySpeedX;
                p->swayY += p->swaySpeedY;
                p->life -= p->aging;
                p->z += p->vz;
            }
            p = next;
        }
        if (n != 0) {
            func_80084AF8(SCRATCH(0), n);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80020B40);
#else
void func_80020798(void);
/* new ones, between where a source was and where it is now */
void func_80020B40(void) {
    s32 i, k;
    func_80084368();
    for (i = 0; i < 16; i++) {
        ParticleSource* src = &D_800B4F08[i];
        if (!src->on) {
            continue;
        }
        if (src->source->flags & 1) {
            src->on = 0;
        } else {
            ParticleKind* kind = src->kind;
            src->timer++;
            if (src->timer == kind->every) {
                s32 x = src->x << 8;
                s32 y = src->y << 8;
                s32 z = src->z << 8;
                s32 dx = ((src->source->x << 8) - x) / kind->count;
                s32 dy = ((src->source->y << 8) - y) / kind->count;
                s32 dz = ((src->source->z << 8) - z) / kind->count;
                src->timer = 0;
                for (k = 0; k < kind->count; k++) {
                    Particle* p;
                    u32 r;
                    if (D_800B4EF8 >= PARTICLES_MOST) {
                        break;
                    }
                    p = func_80011CFC(sizeof(Particle));
                    if (p == NULL) {
                        break;
                    }
                    D_800B4EF8++;
#define RANDOM(MASK) ((MASK) & (r & 0x7FFF))
                    RND_START(r);
                    p->x = kind->x + (x >> 8) + RANDOM(kind->randomX);
                    RND_NEXT(r);
                    p->y = kind->y + (y >> 8) + RANDOM(kind->randomY);
                    RND_NEXT(r);
                    p->z = kind->z + (z >> 8) + RANDOM(kind->randomZ);
                    RND_NEXT(r);
                    p->life = kind->life + RANDOM(kind->randomLife);
                    RND_NEXT(r);
                    p->aging = kind->aging + RANDOM(kind->randomAging);
                    RND_NEXT(r);
                    p->swayX = kind->sway[0] + RANDOM(kind->randomSway[0]);
                    RND_NEXT(r);
                    p->swayY = kind->sway[1] + RANDOM(kind->randomSway[1]);
                    RND_NEXT(r);
                    p->swaySpeedX = kind->sway[2] + RANDOM(kind->randomSway[2]);
                    RND_NEXT(r);
                    p->swaySpeedY = kind->sway[3] + RANDOM(kind->randomSway[3]);
                    RND_NEXT(r);
                    p->swaySizeX = kind->sway[4] + RANDOM(kind->randomSway[4]);
                    RND_NEXT(r);
                    p->swaySizeY = kind->sway[5] + RANDOM(kind->randomSway[5]);
                    RND_NEXT(r);
                    p->unkC = kind->size + RANDOM(kind->randomSize);
                    RND_NEXT(r);
                    p->vz = kind->vz + RANDOM(kind->randomVz);
                    RND_NEXT(r);
                    RND_END(r);
                    p->vx = src->vx;
                    p->vy = src->vy;
                    p->dragX = kind->dragX;
                    p->dragY = kind->dragY;
                    p->from = kind->from;
                    p->to = kind->to;
                    kind->sway[0] += kind->turnX;
                    kind->sway[1] += kind->turnY;
                    x += dx;
                    y += dy;
                    z += dz;
                    p->next = src->first;
                    src->first = p;
                }
            }
            src->x = src->source->x;
            src->y = src->source->y;
            src->z = src->source->z;
        }
        if (src->flags & 4) {
            src->on = 0;
        }
    }
    func_80020798();
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80021188);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002135C);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80021378);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002138C);
#else
typedef struct {
    s32 id;
    s32 unk4[12];
} Unk800B546C; /* size = 0x34 */
extern Unk800B546C D_800B546C[16];
extern u32 D_800B57AC; /* a bit for each that is used */
s32 func_8002138C(s32 id) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if ((D_800B57AC & (1 << i)) && D_800B546C[i].id == id) {
            return 1;
        }
    }
    return 0;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800213E8);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800214FC);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002155C);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800217C4);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800218DC);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80021938);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800219AC);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80021C70);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80021D10);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800220AC);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800220E8);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022108);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002212C);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022150);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022174);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022194);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800221B4);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800221F4);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022280);
#else
/* Rings that grow, like a wave in water. */
typedef struct {
    /* 0x00 */ s16 x, y, z, pad;
    /* 0x08 */ s32 time, life;
    /* 0x10 */ u32 color;
} Ring; /* size = 0x14 */
extern Ring D_800B58B0[32];
extern u32 D_80078FE8; /* a bit for each that is used */
#define RING_POINTS 16
void func_80022280(void) {
    SVec* const points = SCRATCH(0);
    u32* const xy = SCRATCH(0);
    u32* const colors = SCRATCH(0x80);
    s32 i, k;
    func_80084368();
    for (i = 0; i < 32; i++) {
        Ring* r = &D_800B58B0[i];
        if (!(D_80078FE8 & (1 << i))) {
            continue;
        }
        r->time += D_800B7780 >> 1;
        if (r->time <= r->life) {
            s32 size;
            u32 color;
            u32* ot;
            u32* mode;
            u32* p;
            s32 fade = (r->time << 12) / r->life;
            s32 depth = func_800848A4(r) - 8;
            if ((u32)depth >= 1024) {
                break;
            }
            color = func_8005DA0C(r->color, fade * 2);
            for (k = 0; k < RING_POINTS; k++) {
                colors[k] = func_8005DA0C(color, k * 16);
            }
            size = (r->time * r->life) >> 12;
            for (k = 0; k < RING_POINTS; k++) {
                points[k].x = r->x + (func_80084ADC(k * 256) * size >> 17);
                points[k].y = r->y + (func_80084AD8(k * 256) * size >> 17);
                points[k].z = r->z;
            }
            func_80084448(points, xy, RING_POINTS);
            mode = (u32*)D_80088A08;
            D_80088A08 += 8;
            mode[0] = TAG(1, mode + 2);
            mode[1] = 0xE1000220;
            for (k = 0; k < RING_POINTS; k++) {
                p = (u32*)D_80088A08;
                D_80088A08 += 20;
                p[0] = TAG(4, p + 5);
                p[1] = colors[k] | 0x52000000;
                p[2] = xy[k];
                p[3] = colors[(k + 1) & (RING_POINTS - 1)];
                p[4] = xy[(k + 1) & (RING_POINTS - 1)];
            }
            ot = &D_80088A14[depth];
            p[0] = *ot | 4 << 24;
            *ot = TAG(0, mode);
        } else {
            D_80078FE8 &= ~(1 << i);
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800225D4);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022704);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022BA0);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_80023070);

INCLUDE_ASM("asm/us/nonmatchings/effects", func_800230B0);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002331C);
#else
/* Pictures that fly: 32, each with a speed of its own and somebody to ask whether it goes on. */
typedef struct Flyer {
    /* 0x00 */ s16 x, y, z;
    /* 0x06 */ u16 flags; /* 1: it is over */
    /* 0x08 */ u32 to, from;
    /* 0x10 */ s32 time;
    /* 0x14 */ s32 size, sizeSpeed; /* << 16 */
    /* 0x1C */ s16 kind, unk1E;
    /* 0x20 */ s32 angle, angleSpeed; /* << 16 */
    /* 0x28 */ s16 vx, vy, vz, unk2E;
    /* 0x30 */ s16 ax, ay, az, unk36;
    /* 0x38 */ s32 (*step)(struct Flyer* f); /* 0: enough */
} Flyer; /* size = 0x3C */
SIZE(Flyer, 0x3C);
extern Flyer D_800B5B40[32];
extern u32 D_8007916C; /* a bit for each that is used */
typedef struct {
    /* 0x00 */ s32 picture;
    /* 0x04 */ s32 life;
    /* 0x08 */ s32 unk8[2];
    /* 0x10 */ s32 speed;
    /* 0x14 */ u16 frames, unk16;
} FlyerKind; /* size = 0x18 */
extern FlyerKind D_80079170[];
void func_8002331C(s32 time) {
    Billboard* b = SCRATCH(0);
    s32 n = 0;
    s32 i;
    func_80084368();
    for (i = 0; i < 32; i++) {
        Flyer* f = &D_800B5B40[i];
        FlyerKind* kind;
        if (!(D_8007916C & (1 << i))) {
            continue;
        }
        kind = &D_80079170[(u16)f->kind];
        f->time += time;
        if (f->time <= kind->life) {
            Picture* picture = &D_80078FEC[kind->picture];
            s32 frame = (f->time * kind->frames * kind->speed + 0x800) >> 16;
            if (frame > kind->frames - 1) {
                frame = kind->frames - 1;
            }
            func_8005D970(f->to, f->from, f->time * kind->speed >> 8);
            f->x += f->vx * time >> 12;
            f->y += f->vy * time >> 12;
            f->z += f->vz * time >> 12;
            f->vx += f->ax * time >> 12;
            f->vy += f->ay * time >> 12;
            f->vz += f->az * time >> 12;
            b->x = f->x;
            b->y = f->y;
            b->z = f->z;
            b->size = f->size >> 16 > 0 ? f->size >> 16 : 1;
            b->color = func_8005DA3C();
            b->picture = (picture->unkE == 0) << 31 | (frame + picture->first) << 12 | ((f->angle >> 16) & 0xFFF);
            b++;
            n++;
            f->angle += f->angleSpeed * time;
            f->size += f->sizeSpeed * time;
            if (f->step != NULL && f->step(f) == 0) {
                D_8007916C &= ~(1 << i);
                f->flags |= 1;
            }
        } else {
            D_8007916C &= ~(1 << i);
            f->flags |= 1;
        }
    }
    if (n != 0) {
        func_80084AF8(SCRATCH(0), n);
    }
}
#endif
