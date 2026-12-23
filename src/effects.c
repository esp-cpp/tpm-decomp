#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001F9CC);
#else
#ifdef TPM_PORT /* (the host has one of its own) */
#define exit func_8006456C
#endif
s32 strcmp(const char* a, const char* b);
void exit(s32 status);
/* one of the level's, by its name; without it there is no game */
void* func_8001F9CC(s32 unused, const char* name) {
    s32 i;
    for (i = 0; i < D_8009A9A0->unk18; i++) {
        if (strcmp(name, D_8009A9A0->unk1C[i]) == 0) {
            return D_8009A9A0->unk1C[i];
        }
    }
    exit(0);
    return NULL;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001FA84);
#else
/* Packets that are linked already, to go into the list at one depth: func_8004E968 */
typedef struct {
    /* 0x0 */ u32* first; /* 0: none */
    /* 0x4 */ u32* last;
    /* 0x8 */ s32 cue; /* (the GTE's, by its depth; explosions: how far they are; nobody reads it) */
    /* 0xC */ s32 depth;
} PacketList; /* size = 0x10 */
/* Sparks: up to sixteen bursts at a time, of 32 lists of sparks they share. */
typedef struct {
    /* 0x0 */ s16 x, y;   /* on the screen, from the burst's place (<< 7) */
    /* 0x4 */ s16 vx, vy;
    /* 0x8 */ s16 aging;
    /* 0xA */ s16 life;   /* 0: it is gone */
} Spark; /* size = 0xC */
#define SPARKS 16
typedef struct {
    /* 0x00 */ s32 xy; /* on the screen */
    /* 0x04 */ s32 gravity;
    /* 0x08 */ s32 lists; /* how many it still has; 0: it is over */
    /* 0x0C */ s32 narrow;
    /* 0x10 */ s32 aging;
    /* 0x14 */ s32 cue; /* (the GTE's, by its depth) */
    /* 0x18 */ u32* packets; /* the first one of its list, */
    /* 0x1C */ u32* last;    /* and the last */
    /* 0x20 */ SVec at;
    /* 0x28 */ u32 mode;
    /* 0x2C */ u32 code;     /* of the packets */
    /* 0x30 */ s32 streak;   /* lines behind them, so much longer (a shift); 0: none */
    /* 0x34 */ u32 color, streakColor;
    /* 0x3C */ s32 drag;     /* what is left of the speed, of 4096 */
} SparkBurst; /* size = 0x40 */
SIZE(SparkBurst, 0x40);
typedef struct {
    SparkBurst* burst;
    Spark* sparks;
} SparkList;
extern SparkBurst D_800B4250[16];
extern SparkList D_800B4650[32];
extern u32 D_800B4750; /* a bit for each that is used */
extern PacketList D_800B4754[16];
void func_8001FA84(void) {
    s32 i;
    for (i = 0; i < 16; i++) {
        D_800B4250[i].lists = 0;
    }
    D_800B4750 = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001FAB0);
#else
s32 RotTransPers(SVec* v, s32* xy, s32* p, s32* flag);
void* func_8005B67C(u32* used, SparkList* lists, void* packets); /* they fly on, and are drawn */
/* the packets from `packets` on: where they end; how many lists, and the lists */
void* func_8001FAB0(void* packets, s32 unused, PacketList** lists, s32* count) {
    s32 flag;
    s32 i, n;
    u32 before;
    u32* p;
    func_80084368();
    for (i = 0; i < 16; i++) {
        if (D_800B4250[i].lists) {
            RotTransPers(&D_800B4250[i].at, &D_800B4250[i].xy, &D_800B4250[i].cue, &flag);
        }
        D_800B4250[i].packets = NULL;
        D_800B4250[i].last = NULL;
    }
    before = D_800B4750;
    p = func_8005B67C(&D_800B4750, D_800B4650, ADDR24(packets));
    before ^= D_800B4750;
    for (i = 0; i < 32; i++) {
        if (before & (1 << i)) {
            func_80011DC4(D_800B4650[i].sparks);
            D_800B4650[i].sparks = NULL;
        }
    }
    n = 0;
    for (i = 0; i < 16; i++) {
        SparkBurst* b = &D_800B4250[i];
        if (b->last != NULL) {
            s32 depth;
            p[0] = TAG(1, b->packets);
            p[1] = b->mode;
            D_800B4754[n].first = p;
            D_800B4754[n].last = b->last;
            D_800B4754[n].cue = b->cue;
            depth = func_800848A4(&b->at) - 16;
            p += 2;
            if (depth < 0) {
                depth = 0;
            } else if (depth >= 0x40E) {
                depth = 0x40D;
            }
            D_800B4754[n].depth = depth;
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

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001FD00);
#else
void func_8005B958(SparkList* list, s32 narrow, s32 aging, s32 less); /* sixteen of them, with random speeds */
/* a burst: `lists` times sixteen sparks, fewer if there are no more; 0: none */
SparkBurst* func_8001FD00(s32 lists, SVec* at, s32 gravity, s32 narrow, s32 aging, s32 blend, s32 streak, u32 color,
                          u32 streakColor, s32 drag) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if (D_800B4250[i].lists == 0) {
            break;
        }
    }
    if (i < 16) {
        SparkBurst* b = &D_800B4250[i];
        SparkList* list = D_800B4650;
        s32 made = 0;
        u32 bit;
        s32 less = func_800848A4(at);
        if (less < 0) {
            less = 0;
        } else if (less >= 1024) {
            less = 1023;
        }
        less *= 2;
        if (less < 16) {
            less = 16;
        }
        for (bit = 1; bit != 0; bit <<= 1, list++) {
            if (D_800B4750 & bit) {
                continue;
            }
            list->sparks = func_80011CFC(SPARKS * sizeof(Spark));
            if (list->sparks == NULL) {
                break;
            }
            list->burst = b;
            D_800B4750 |= bit;
            made++;
            func_8005B958(list, narrow, aging, less);
            if (made == (s16)lists) {
                break;
            }
        }
        if (made != 0) {
            b->at = *at;
            b->gravity = gravity;
            b->narrow = narrow;
            b->aging = aging;
            b->lists = made;
            b->streak = streak;
            b->mode = 0xE1000200 | (blend & 3) << 5;
            b->color = color;
            b->streakColor = streakColor;
            b->drag = drag;
            b->code = blend ? 0x62000000 : 0x60000000;
            return b;
        }
    }
    return NULL;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001FF0C);
#else
void func_8001FF0C(void) {
    s32 i;
    for (i = 0; i < 32; i++) {
        if (D_800B4650[i].sparks != NULL) {
            func_80011DC4(D_800B4650[i].sparks);
            D_800B4650[i].sparks = NULL;
        }
    }
    D_800B4750 = 0;
    for (i = 0; i < 16; i++) {
        D_800B4250[i].lists = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8001FF90);
#else
/* Explosions: a square of colored cells, that go from one picture to the next. */
typedef struct {
    /* 0x00 */ s32 time; /* in pictures, 20.12; 0: it is over */
    /* 0x04 */ s32 size;
    /* 0x08 */ s32 speed;
    /* 0x0C */ s32 kind; /* 0, 1 */
    /* 0x10 */ SVec at;
} Explosion; /* size = 0x18 */
/* one that begins later */
typedef struct {
    /* 0x00 */ s32 delay; /* 0: none */
    /* 0x04 */ SVec at;
    /* 0x0C */ s32 size;
    /* 0x10 */ s32 speed;
    /* 0x14 */ s32 kind;
} LaterExplosion; /* size = 0x18 */
typedef struct {
    u8 unk0, width, height, count;
    u8 cells[4]; /* a color's number each, all of the first picture, the second, ... */
} ExplosionPictures;
extern Explosion D_800B4874[32];
extern LaterExplosion D_800B4D74[16];
extern struct {
    /* 0x00 */ u8* cells[2];
    /* 0x08 */ s32 size;      /* of a picture */
    /* 0x0C */ s32 length[2]; /* times end there */
} D_800B4854;
extern ExplosionPictures D_8005C568, D_8005CE6C;
void func_8001FF90(void) {
    s32 i;
    for (i = 0; i < 32; i++) {
        D_800B4874[i].time = 0;
    }
    for (i = 0; i < 16; i++) {
        D_800B4D74[i].delay = 0;
    }
    D_800B4854.cells[0] = D_8005C568.cells;
    D_800B4854.cells[1] = D_8005CE6C.cells;
    D_800B4854.length[0] = (D_8005C568.count << 12) - 1;
    D_800B4854.length[1] = (D_8005CE6C.count << 12) - 1;
    D_800B4854.size = D_8005C568.width * D_8005C568.height;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002003C);
#else
void func_8005BAAC(u8* cells, u8* next, s32 size, s32 part); /* the colors, between two pictures', to the scratchpad */
void* func_8005BCE0(s32 x, s32 y, s32 width, s32 height, void* packets, s32 unused, s32 half, PacketList* list);
/* an explosion's packets, from `packets` on: where they end */
void* func_8002003C(s32 time, s32 x, s32 y, s32 width, s32 height, void* packets, PacketList* list, s32 kind) {
    s32 length, last, picture, part, half, room;
    u8* cells;
    u8* next;
    time--;
    x = (x - (width >> 1)) << 16;
    y = (y - (height >> 1)) << 16;
    width <<= 12;
    height <<= 12;
    if (kind != 0) {
        length = D_800B4854.length[1];
        cells = D_800B4854.cells[1];
        last = D_8005CE6C.count - 1;
    } else {
        length = D_800B4854.length[0];
        cells = D_800B4854.cells[0];
        last = D_8005C568.count - 1;
    }
    if (time >= length) {
        time = length - 1;
    } else if (time < 0) {
        time = 0;
    }
    picture = time >> 12;
    part = time & 0xFFF;
    cells += D_800B4854.size * picture;
    next = cells + D_800B4854.size;
    if (width > 48 << 12) {
        room = 10412;
        half = 0;
    } else {
        room = 2924; /* every second cell is enough */
        half = 1;
    }
    if (D_80088A2C - (u8*)packets < room) {
        list->first = NULL;
        return packets;
    }
    func_8005BAAC(cells, picture != last ? next : NULL, D_800B4854.size, part);
    list->first = packets;
    return func_8005BCE0(x, y, width, height, packets, 0, half, list);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800201C4);
#else
extern SVec D_80079290;
struct Flyer;
s32 func_800230B0(s32 kind, SVec* at, u32 to, u32 from, s32 size, s32 sizeEnd, s32 angle, s32 angleEnd, SVec* v, SVec* a,
                  s32 (*step)(struct Flyer* f));
/* an explosion begins (in `delay` frames); a small one is a picture that flies up */
void func_800201C4(SVec* at, s32 size, s32 speed, s32 delay, s32 kind) {
    s32 i;
    if (delay != 0) {
        for (i = 0; i < 16; i++) {
            LaterExplosion* e = &D_800B4D74[i];
            if (e->delay == 0) {
                e->delay = delay;
                e->at = *at;
                e->size = size;
                e->speed = speed;
                e->kind = kind;
                return;
            }
        }
    } else if (size < 64) {
        s32 angle = (rand() & 3) << 10;
        func_800230B0(0, at, 0x181818, 0x7F7F7F, 32, 24, angle, angle, NULL, &D_80079290, NULL);
    } else {
        for (i = 0; i < 32; i++) {
            Explosion* e = &D_800B4874[i];
            if (e->time == 0) {
                e->at = *at;
                e->time = 1;
                e->size = size;
                e->speed = speed;
                e->kind = kind;
                return;
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80020350);
#else
extern PacketList D_800B4B74[32];
extern s32 D_800B4EF4; /* how many were drawn */
/* they go on, and are drawn: as func_8001FAB0 */
void* func_80020350(s32 time, void* packets, s32 unused, PacketList** lists, s32* count) {
    s16 xy[2];
    s32 p, flag;
    s32 n = 0;
    s32 i;
    D_800B4EF4 = 0;
    for (i = 0; i < 16; i++) {
        LaterExplosion* e = &D_800B4D74[i];
        if (e->delay != 0 && --e->delay == 0) {
            func_800201C4(&e->at, e->size, e->speed, 0, e->kind);
        }
    }
    func_80084368();
    for (i = 0; i < 32; i++) {
        Explosion* e = &D_800B4874[i];
        s32 z, size;
        if (e->time == 0) {
            continue;
        }
        z = RotTransPers(&e->at, (s32*)xy, &p, &flag);
        if (z < 17 || z >= 0x7FF8) {
            e->time = 0;
            continue;
        }
        size = (e->size << 8) / z;
        if (size > 1024) {
            size = 1024;
        }
        if (xy[0] - size <= 160 && xy[0] + size >= -160 && xy[1] - size <= 120 && xy[1] + size >= -120) {
            PacketList* list = &D_800B4B74[n];
            s32 depth;
            list->cue = z;
            depth = func_800848A4(&e->at) - ((size >> 2) + 16);
            if (depth < 0) {
                depth = 0;
            } else if (depth >= 0x40F) {
                depth = 0x40D;
            }
            list->depth = depth;
            D_800B4EF4++;
            packets = func_8002003C(e->time, xy[0], xy[1], size, size, packets, list, e->kind);
            n++;
            e->time += e->speed * time >> 8;
            if (e->time >= D_800B4854.length[e->kind != 0]) {
                e->time = 0;
            }
        } else if (size < 32) {
            e->time = 0; /* (nobody has seen it) */
        }
    }
    if (count != NULL) {
        *count = n;
    }
    if (lists != NULL) {
        *lists = D_800B4B74;
    }
    return packets;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800206EC);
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
    s16 x, y, z;
    u16 flags; /* 1: it is gone */
} Place;
typedef struct {
    /* 0x00 */ Place own;     /* its own place, if it does not go with something */
    /* 0x08 */ Place* source; /* where they come from */
    /* 0x0C */ s32 on;
    /* 0x10 */ s32 timer;
    /* 0x14 */ Place last;    /* where that was; flags: 4: once */
    /* 0x1C */ SVec v;        /* the particles' speed */
    /* 0x24 */ Place start;   /* they are drawn as far away as this */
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
extern s16 D_8007B03C[512]; /* sines: a turn */
/* pictures the billboards are of, each some frames in rows and columns */
typedef struct {
    /* 0x00 */ u16 u, v, width, height;
    /* 0x08 */ u16 clutX, clutY;
    /* 0x0C */ u16 colors;        /* (as in a tpage) */
    /* 0x0E */ u16 blend;         /* 0: none, or the tpage's and 1 */
    /* 0x10 */ u16 rows, columns; /* 0: one */
    /* 0x14 */ s32 first;         /* the first of its frames in D_800B62C0 */
} Picture; /* size = 0x18 */
extern Picture D_80078FEC[16];
/* all of them away; the sources forget theirs in func_80020768 */
void func_800206EC(void) {
    s32 i;
    for (i = 0; i < 16; i++) {
        Particle* p = D_800B4F08[i].first;
        while (p != NULL) {
            Particle* next = p->next;
            func_80011DC4(p);
            p = next;
        }
    }
    D_800B4EF8 = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80020768);
#else
void func_80020768(void) {
    s32 i;
    D_800B4EF8 = 0;
    for (i = 0; i < 16; i++) {
        D_800B4F08[i].first = NULL;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80020798);
#else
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
        depth = func_800848A4(&src->start) - 6;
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
                s32 x = src->last.x << 8;
                s32 y = src->last.y << 8;
                s32 z = src->last.z << 8;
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
                    p->vx = src->v.x;
                    p->vy = src->v.y;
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
            src->last.x = src->source->x;
            src->last.y = src->source->y;
            src->last.z = src->source->z;
        }
        if (src->last.flags & 4) {
            src->on = 0;
        }
    }
    func_80020798();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80021188);
#else
#define SOURCE_GOES_WITH 0 /* what is at `at` (with flags of its own) */
#define SOURCE_ONCE 1
#define SOURCE_STAYS 2     /* until func_8002135C */
/* a place where particles come from; 0: there are too many. v: their speed */
Place* func_80021188(Place* at, SVec* v, ParticleKind* kind, s32 how) {
    s32 i;
    for (i = 0; i < 16; i++) {
        ParticleSource* src = &D_800B4F08[i];
        if (src->on) {
            continue;
        }
        if (how == SOURCE_GOES_WITH) {
            src->source = at;
        } else if (how == SOURCE_ONCE || how == SOURCE_STAYS) {
            src->source = &src->own;
            src->own = *at;
        }
        src->start = *src->source;
        src->last = *src->source;
        src->source->flags = 0;
        if (v != NULL) {
            src->v = *v;
        } else {
            src->v.x = src->v.y = src->v.z = 0;
        }
        src->last.flags = 1;
        if (how == SOURCE_ONCE) {
            src->last.flags = 5;
        }
        src->kind = kind;
        src->timer = 0;
        src->on = 1;
        return src->source;
    }
    return NULL;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002135C);
#else
/* a source of the kind SOURCE_STAYS (its own place is its start) ends; was it on? */
s32 func_8002135C(ParticleSource* src) {
    s32 on = src->on;
    if (on) {
        src->on = 0;
    }
    return on;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80021378);
#else
/* Two that lightning goes between, from one's place to the other's bone of the kind 1. */
typedef struct {
    /* 0x00 */ Body* from;
    /* 0x04 */ Body* to;
    /* 0x08 */ s32 time, life;
    /* 0x10 */ u32 color, colorEnd;   /* of one line, at the start and at the end */
    /* 0x18 */ u32 color2, colorEnd2; /* and the other */
} Bolt; /* size = 0x20 */
/* Somebody who has lightning all over. */
typedef struct {
    /* 0x00 */ Body* body;
    /* 0x04 */ s32 bones[4];     /* it goes from one to the next */
    /* 0x14 */ u32 color;
    /* 0x18 */ s32 life, left;
    /* 0x20 */ s32 timer, every; /* he is told again and again */
    /* 0x28 */ u16 last;         /* the bone that is changed next */
    /* 0x2C */ s32 value;        /* (what he is told) */
    /* 0x30 */ s32 unk30;
} Shock; /* size = 0x34 */
SIZE(Shock, 0x34);
extern Bolt D_800B535C[8];
extern u32 D_800B545C; /* a bit for each that is used */
extern Shock D_800B546C[16];
extern u32 D_800B57AC; /* a bit for each that is used */
void func_80021378(void) {
    D_800B545C = 0;
    D_800B57AC = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002138C);
#else
/* has he? */
s32 func_8002138C(Body* b) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if ((D_800B57AC & (1 << i)) && D_800B546C[i].body == b) {
            return 1;
        }
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800213E8);
#else
s32 func_8002ABD8(Body* b, s32 kind);          /* the bone of a kind */
s32 func_8002AC38(Body* b);                    /* any bone that is drawn */
s32 func_8002B5F0(Body* b, s32 bone, SVec* at); /* where it is */
void func_800213E8(Body* b, u32 color, s32 life, s32 every, s32 value) {
    s32 i, k;
    for (i = 0; i < 16; i++) {
        if (!(D_800B57AC & (1 << i))) {
            Shock* s = &D_800B546C[i];
            D_800B57AC |= 1 << i;
            s->body = b;
            for (k = 0; k < 4; k++) {
                s->bones[k] = func_8002ABD8(s->body, rand() & 3);
            }
            s->color = color;
            s->left = life;
            s->life = life;
            s->timer = 0;
            s->every = every;
            s->value = value;
            s->last = rand() & 3;
            break;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800214FC);
#else
void func_800214FC(Body* b) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if ((D_800B57AC & (1 << i)) && D_800B546C[i].body == b) {
            D_800B57AC &= ~(1 << i);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002155C);
#else
void func_8002C464(Body* to, s32 from, s32 what, s32 a, s32 b, s32 c); /* a message */
void* func_8005DEE4(void* packets, PacketList* list, SVec* from, SVec* to, u32 color); /* a thin lightning */
void func_8004E968(PacketList* list);
void func_8002155C(s32 time) {
    s32 i, k;
    for (i = 0; i < 16; i++) {
        Shock* s = &D_800B546C[i];
        SVec* const at = SCRATCH(0);
        Vec3* const unused1 = SCRATCH(0x20);
        Vec3* const unused2 = SCRATCH(0x30);
        PacketList list;
        u32 color;
        if (!(D_800B57AC & (1 << i))) {
            continue;
        }
        s->left -= time;
        s->timer -= time;
        if (s->timer <= 0) {
            func_8002C464(s->body, 0, 36, 0, 0, s->value);
            if (!(D_800B57AC & (1 << i))) {
                continue; /* (that was the end of him) */
            }
            s->timer = s->every;
        }
        s->bones[s->last] = func_8002AC38(s->body);
        s->last = (s->last + 1) & 3;
        unused1->x = unused1->y = unused1->z = 0;
        unused2->x = unused2->y = unused2->z = 0;
        func_8005D970(s->color, 0, (s->left << 8) / s->life);
        for (k = 0; k < 4; k++) {
            func_8002B5F0(s->body, s->bones[k], &at[k]);
        }
        color = func_8005DA3C();
        func_80084368();
        for (k = 0; k < 3; k++) {
            D_80088A08 = func_8005DEE4(D_80088A08, &list, &at[k], &at[k + 1], color);
            func_8004E968(&list);
        }
        if (s->left <= 0) {
            D_800B57AC &= ~(1 << i);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800217C4);
#else
/* lightning begins; its bit, 0: there is too much of it */
s32 func_800217C4(Body* from, Body* to, u32 color, u32 colorEnd, u32 color2, u32 colorEnd2, s32 life) {
    s32 i;
    for (i = 0; i < 8; i++) {
        s32 bit = 1 << i;
        if (!(D_800B545C & bit)) {
            Bolt* bolt = &D_800B535C[i];
            D_800B545C |= bit;
            bolt->time = 0;
            bolt->life = life;
            bolt->from = from;
            bolt->to = to;
            from->boltsFrom |= bit;
            to->boltsTo |= bit | 0x8000;
            bolt->color = color;
            bolt->colorEnd = colorEnd;
            bolt->color2 = color2;
            bolt->colorEnd2 = colorEnd2;
            return bit;
        }
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800218DC);
#else
void func_80021938(s32 i);
/* these end */
void func_800218DC(s32 bolts) {
    s32 i;
    for (i = 0; i < 8; i++) {
        if (bolts & (1 << i)) {
            func_80021938(i);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80021938);
#else
/* one ends. (The original takes its bits from the wrong ones of the two.) */
void func_80021938(s32 i) {
    Bolt* bolt = &D_800B535C[i];
    bolt->to->boltsFrom &= ~(1 << i);
    if (bolt->to->boltsFrom == 0x8000) {
        bolt->to->boltsFrom = 0;
    }
    bolt->from->boltsTo &= ~(1 << i);
    D_800B545C &= ~(1 << i);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800219AC);
#else
void* func_8005DA94(void* packets, PacketList* list, SVec* from, SVec* to, u32 color, u32 color2); /* lightning */
void func_80022704(SVec* from, SVec* to, s32 size, u32 color);
void func_800219AC(void) {
    s32 i;
    for (i = 0; i < 8; i++) {
        Bolt* bolt = &D_800B535C[i];
        SVec from, to;
        PacketList list;
        s32 depth, d, fade;
        u32 color, color2;
        if (!(D_800B545C & (1 << i))) {
            continue;
        }
        bolt->time += D_800B7780;
        if (bolt->time >= bolt->life) {
            D_800B545C &= ~(1 << i);
            continue;
        }
        func_8002B5F0(bolt->to, func_8002ABD8(bolt->to, 1), &to);
        from.x = bolt->from->x;
        from.y = bolt->from->y;
        from.z = bolt->from->z;
        depth = func_800848A4(&from) - 32;
        d = func_800848A4(&to) - 32;
        if (d < depth) {
            depth = d;
        }
        if (depth < 5 || depth >= 1023 || (u32)(D_80088A2C - D_80088A08) < 0x609) {
            continue;
        }
        fade = (4095 - (bolt->time << 12) / (bolt->life != 0 ? bolt->life : 1)) >> 4;
        func_8005D970(bolt->color, bolt->colorEnd, fade);
        color = func_8005DA3C();
        func_8005D970(bolt->color2, bolt->colorEnd2, fade);
        color2 = func_8005DA3C();
        func_80084368();
        D_80088A08 = func_8005DA94(D_80088A08, &list, &from, &to, color, color2);
        if (list.first != NULL) {
            u32* last = ADDR24(list.last);
            *last |= D_80088A14[depth];
            D_80088A14[depth] = TAG(0, list.first);
        }
        func_8005D970(0x400040, 0, fade);
        func_80022704(&from, &to, 24, func_8005DA3C());
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80021C70);
#else
/* Halos around somebody, as bright as he is well. */
typedef struct {
    /* 0x00 */ s32 unk0[11];
    /* 0x2C */ s16 health;
} HaloOwner; /* (what has the body) */
AT(HaloOwner, health, 0x2C);
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Body* body;
    /* 0x08 */ u32 color;
    /* 0x0C */ s32 time;   /* it comes up in 1024 */
    /* 0x10 */ s32 size;
    /* 0x14 */ s32 health; /* his at the start */
    /* 0x18 */ HaloOwner* owner; /* 0: always bright */
} Halo; /* size = 0x1C */
SIZE(Halo, 0x1C);
extern Halo D_800B57C0[8];
extern u32 D_80078FE4; /* a bit for each that is used */
/* its number, -1: there are too many */
s32 func_80021C70(Body* b, HaloOwner* owner) {
    s32 i;
    if (b != NULL) {
        for (i = 0; i < 8; i++) {
            if (!(D_80078FE4 & (1 << i))) {
                Halo* h = &D_800B57C0[i];
                D_80078FE4 |= 1 << i;
                h->time = 0;
                h->body = b;
                h->unk0 = 1;
                h->size = 37;
                h->color = 0x30180C;
                h->owner = owner;
                if (owner != NULL) {
                    h->health = owner->health;
                }
                return i;
            }
        }
    }
    return -1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80021D10);
#else
typedef struct {
    u32 tag;
    u32 color0; /* and the code */
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u32 color1;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u32 color2;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad;
} PolyGT3; /* size = 0x28 */
SIZE(PolyGT3, 0x28);
extern u16 D_800B58A0; /* the halo's picture: tpage, */
extern u16 D_800B58A2; /* clut */
#define HALO_PICTURE 6
/* a wheel of sixteen triangles, black in the middle (at: a matrix, not used) */
void func_80021D10(s32 i, s32 at0, s32 at1, s32 at2, s32 at3, s32 at4, s32 at5, s32 at6, s32 at7) {
    s16* const center = SCRATCH(0);
    Halo* h = &D_800B57C0[i];
    Body* b = h->body;
    SVec unused, at;
    s32 p, flag;
    s32 z, depth, size, fade, k;
    s32 x, y;
    s32 u, v;
    u32 color;
    u32* mode;
    func_8008470C(&unused, 0, sizeof(unused));
    h->time += 256;
    depth = func_800848A4(&b->x);
    at.x = b->x;
    at.y = b->y;
    at.z = b->z + (b->height >> 1);
    func_80084368();
    z = RotTransPers(&at, (s32*)center, &p, &flag);
    if (z <= 0 || depth < 16 || depth >= 1024) {
        return;
    }
    fade = h->time * 4;
    if (fade > 4096) {
        fade = 4096;
    }
    depth -= 24;
    size = (h->size << 8) / z;
    if (depth < 0) {
        depth = 0;
    }
    if (h->owner != NULL) {
        fade = fade - 4096 + (h->owner->health << 12) / h->health;
        if (fade > 4096) {
            fade = 4096;
        }
    }
    func_8005D970(h->color, 0, fade >> 4);
    u = D_80078FEC[HALO_PICTURE].u;
    v = D_80078FEC[HALO_PICTURE].v;
    x = (func_80084ADC(-256) * size >> 12) + center[0];
    y = (func_80084AD8(-256) * size >> 12) + center[1];
    color = func_8005DA3C();
    for (k = 0; k < 16; k++) {
        s32 x0 = (func_80084ADC(k * 256) * size >> 12) + center[0];
        s32 y0 = (func_80084AD8(k * 256) * size >> 12) + center[1];
        PolyGT3* poly = (PolyGT3*)D_80088A08;
        D_80088A08 += sizeof(PolyGT3);
        poly->tag = 9 << 24;
        poly->color0 = color | 0x36000000;
        poly->color1 = color;
        poly->color2 = 0;
        poly->x0 = x0;
        poly->y0 = y0;
        poly->x1 = x;
        poly->y1 = y;
        poly->x2 = center[0];
        poly->y2 = center[1];
        poly->u0 = u;
        poly->v0 = v;
        poly->u1 = u + 15;
        poly->v1 = v;
        poly->u2 = u + 15;
        poly->v2 = v + 15;
        poly->clut = D_800B58A2;
        poly->tpage = D_800B58A0;
        x = x0;
        y = y0;
        AddPrim(&D_80088A14[depth], poly);
    }
    mode = (u32*)D_80088A08;
    D_80088A08 += 8;
    mode[0] = 1 << 24;
    mode[1] = 0xE1000220;
    AddPrim(&D_80088A14[depth], mode);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800220AC);
#else
void func_800220AC(s32 i, s32 r, s32 g, s32 b, s32 unused) {
    D_800B57C0[i].color = (r & 0xFF) | (g & 0xFF) << 8 | (b & 0xFF) << 16;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800220E8);
#else
void func_800220E8(s32 i, u32 color) {
    D_800B57C0[i].color = color;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022108);
#else
void func_80022108(s32 i, s32 size) {
    D_800B57C0[i].size = size >> 3;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002212C);
#else
u32 func_8002212C(s32 i) {
    return D_800B57C0[i].color;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022150);
#else
s32 func_80022150(s32 i) {
    return D_800B57C0[i].size << 3;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022174);
#else
void func_80022174(s32 i, s32 a) {
    D_800B57C0[i].unk0 = a;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022194);
#else
void func_80022194(s32 i) {
    D_80078FE4 &= ~(1 << i);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800221B4);
#else
/* a frame of a picture, as polygons want it */
typedef struct {
    u8 u0, v0;
    u16 clut;
    u8 u1, v1;
    u16 tpage;
    u8 u2, v2;
    u16 pad2;
    u8 u3, v3;
    u16 pad3;
} PictureFrame; /* size = 0x10 */
extern PictureFrame D_800B62C0[];
void func_800221B4(void) {
    PictureFrame* f = &D_800B62C0[D_80078FEC[HALO_PICTURE].first];
    D_80078FE4 = 0;
    D_800B58A0 = f->tpage;
    D_800B58A2 = f->clut;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800221F4);
#else
/* Rings that grow, like a wave in water. */
typedef struct {
    /* 0x00 */ s16 x, y, z, pad;
    /* 0x08 */ s32 time, life;
    /* 0x10 */ u32 color;
} Ring; /* size = 0x14 */
extern Ring D_800B58B0[32];
extern u32 D_80078FE8; /* a bit for each that is used */
void func_800221F4(SVec* at, s32 life, u32 color) {
    s32 i;
    for (i = 0; i < 32; i++) {
        if (!(D_80078FE8 & (1 << i))) {
            Ring* r = &D_800B58B0[i];
            D_80078FE8 |= 1 << i;
            r->time = 0;
            r->color = color;
            r->life = life;
            r->x = at->x;
            r->y = at->y;
            r->z = at->z;
            return;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022280);
#else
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

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800225D4);
#else
/* What shines around a line (a shot, a lightning): two half circles and what is between them. The twelve points, made in
 * the scratchpad, by their numbers:
 *      8  9         10  11
 *    4    5 (from)   6 (to)  7
 *      0  1          2  3
 */
typedef struct {
    s16 x, y;
} Point;
typedef struct {
    /* 0x00 */ Point at[12];
    /* 0x30 */ Point from, to;         /* along the line, so long as the shine is wide there; */
    /* 0x38 */ Point fromHalf, toHalf; /* this turned by 45 degrees */
} Shine;
#define SHINE_FROM 5
#define SHINE_TO 6
/* Four of them make a piece: a number in each four bits, and a 1 for those that have the color (the others are black). */
void func_800225D4(s32 points, s32 lit, u32 color, s32 depth) {
    u32* const at = SCRATCH(0);
    u32 p0 = at[points & 15];
    u32 p1 = at[points >> 4 & 15];
    u32 p2 = at[points >> 8 & 15];
    u32 p3 = at[points >> 12 & 15];
    u32* mode = (u32*)D_80088A08;
    u32* p;
    D_80088A08 += 8;
    mode[0] = TAG(1, D_80088A08);
    mode[1] = 0xE1000220;
    p = (u32*)D_80088A08;
    D_80088A08 += 36;
    p[0] = D_80088A14[depth] | 8 << 24;
    p[1] = (lit & 0xF ? color : 0) | 0x3A000000;
    p[2] = p0;
    p[3] = lit & 0xF0 ? color : 0;
    p[4] = p1;
    p[5] = lit & 0xF00 ? color : 0;
    p[6] = p2;
    p[7] = lit & 0xF000 ? color : 0;
    p[8] = p3;
    D_80088A14[depth] = TAG(0, mode);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022704);
#else
s32 func_8006031C(s32 x, s32 y, s32 z, void* to); /* the same direction, 4096 long; how long it was */
void func_80022704(SVec* from, SVec* to, s32 size, u32 color) {
    Shine* const s = SCRATCH(0);
    s32 zFrom, zTo, sizeFrom, sizeTo, x, y, depthFrom, depthTo;
    if ((u32)(D_80088A2C - D_80088A08) < 264) {
        return;
    }
    zFrom = RotTransPers(from, (s32*)&s->at[SHINE_FROM], (s32*)&s->to, (s32*)&s->to);
    zTo = RotTransPers(to, (s32*)&s->at[SHINE_TO], (s32*)&s->to, (s32*)&s->to);
    if (zFrom == 0 || zTo == 0) {
        return;
    }
    sizeFrom = 0x10000 / zFrom;
    sizeTo = 0x10000 / zTo;
    func_8006031C(s->at[SHINE_TO].x - s->at[SHINE_FROM].x, s->at[SHINE_TO].y - s->at[SHINE_FROM].y, 0, &s->from);
    x = (s16)(s->from.x * size >> 12);
    y = (s16)(s->from.y * size >> 12);
    s->to.x = x * sizeTo >> 8;
    s->to.y = y * sizeTo >> 8;
    s->from.x = x * sizeFrom >> 8;
    s->from.y = y * sizeFrom >> 8;
    s->fromHalf.x = (s->from.x - s->from.y) * 181 >> 8;
    s->fromHalf.y = (s->from.x + s->from.y) * 181 >> 8;
    s->toHalf.x = (s->to.x - s->to.y) * 181 >> 8;
    s->toHalf.y = (s->to.x + s->to.y) * 181 >> 8;
#define POINT(N, OF, X, Y) (s->at[N].x = s->at[OF].x + (X), s->at[N].y = s->at[OF].y + (Y))
    POINT(0, SHINE_FROM, -s->fromHalf.y, s->fromHalf.x);
    POINT(1, SHINE_FROM, -s->from.y, s->from.x);
    POINT(2, SHINE_TO, -s->to.y, s->to.x);
    POINT(3, SHINE_TO, s->toHalf.x, s->toHalf.y);
    POINT(4, SHINE_FROM, -s->from.x, -s->from.y);
    POINT(7, SHINE_TO, s->to.x, s->to.y);
    POINT(8, SHINE_FROM, -s->fromHalf.x, -s->fromHalf.y);
    POINT(9, SHINE_FROM, s->from.y, -s->from.x);
    POINT(10, SHINE_TO, s->to.y, -s->to.x);
    POINT(11, SHINE_TO, s->toHalf.y, -s->toHalf.x);
#undef POINT
    depthTo = func_800848A4(to) - 24;
    depthFrom = func_800848A4(from) - 24;
    if ((u32)depthFrom < 0x40F) {
        func_800225D4(0x1054, 0x0010, color, depthFrom);
        func_800225D4(0x1256, 0x0011, color, depthFrom);
        func_800225D4(0x4589, 0x0100, color, depthFrom);
        func_800225D4(0x569A, 0x1100, color, depthFrom);
    }
    if ((u32)depthTo < 0x40F) {
        func_800225D4(0x2367, 0x0010, color, depthTo);
        func_800225D4(0x76BA, 0x0100, color, depthTo);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80022BA0);
#else
typedef struct {
    /* 0x00 */ s32 picture;
    /* 0x04 */ s32 life;  /* (as D_800B7780) */
    /* 0x08 */ u16 scale; /* of its sizes, 16: as they are */
    /* 0x0A */ s16 unkA[3];
    /* 0x10 */ s32 speed; /* 0xFFFF / life */
    /* 0x14 */ u16 frames, unk16;
} FlyerKind; /* size = 0x18 */
extern FlyerKind D_80079170[11];
s32 func_80061934(s32 mode);            /* (DrawSync) */
s32 func_80061B48(Rect* rect, void* p); /* (LoadImage) */
/* the pictures go to x, y of the VRAM; where each frame of each is, for polygons */
void func_80022BA0(void* pictures, s32 x, s32 y) {
    PictureFrame* f = D_800B62C0;
    Rect rect;
    s32 n = 0;
    s32 i, row, column;
    rect.x = x;
    rect.y = y;
    rect.w = 64;
    rect.h = 256;
    func_80061934(0);
    func_80061B48(&rect, pictures);
    for (i = 0; i < 11; i++) {
        FlyerKind* kind = &D_80079170[i];
        Picture* p = &D_80078FEC[kind->picture];
        s32 frames = p->columns != 0 ? p->columns : 1;
        kind->speed = 0xFFFF / kind->life;
        if (p->rows != 0) {
            frames *= p->rows;
        }
        kind->frames = frames;
    }
    for (i = 0; i < 16; i++) {
        Picture* p = &D_80078FEC[i];
        s32 columns = p->columns > 1 ? p->columns : 1;
        s32 rows = p->rows > 1 ? p->rows : 1;
        s32 width = p->width / columns;
        s32 height = p->height / rows;
        s32 v = p->v;
        u32 tpage = (p->colors & 3) << 7 | (rect.y & 0x100) >> 4 | (rect.x & 0x3FF) >> 6 | (rect.y & 0x200) << 2;
        u32 clut = (p->clutY + rect.y) << 6 | (((p->clutX >> 2) + rect.x) >> 4 & 0x3F);
        if (p->blend != 0) {
            tpage |= ((p->blend - 1) & 3) << 5;
        }
        p->first = n;
        for (row = 0; row < rows; row++) {
            s32 u = p->u;
            s32 top = v < 256 ? v : 255;
            u32 bottom = top + height - 1;
            for (column = 0; column < columns; column++) {
                s32 left = u < 256 ? u : 255;
                u32 right = left + width - 1;
                f->u0 = left;
                f->v0 = top;
                f->clut = clut;
                f->u1 = right < 256 ? right : 255;
                f->v1 = top;
                f->tpage = tpage;
                f->u2 = left;
                f->v2 = bottom < 256 ? bottom : 255;
                f->pad2 = 0;
                f->u3 = right < 256 ? right : 255;
                f->v3 = bottom < 256 ? bottom : 255;
                f->pad3 = 0;
                f++;
                n++;
                u += width;
            }
            v += height;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_80023070);
#else
/* Pictures that fly: 32, each with a speed of its own and somebody to ask whether it goes on. */
typedef struct Flyer {
    /* 0x00 */ s16 x, y, z;
    /* 0x06 */ u16 flags; /* 1: it is over (Place) */
    /* 0x08 */ u32 to, from;
    /* 0x10 */ s32 time;
    /* 0x14 */ s32 size, sizeSpeed; /* << 16 */
    /* 0x1C */ s16 kind, unk1E;
    /* 0x20 */ s32 angle, angleSpeed; /* << 16 */
    /* 0x28 */ SVec v, a; /* speed, and what is added to it */
    /* 0x38 */ s32 (*step)(struct Flyer* f); /* 0: enough */
} Flyer; /* size = 0x3C */
SIZE(Flyer, 0x3C);
extern Flyer D_800B5B40[32];
extern u32 D_8007916C; /* a bit for each that is used */
/* one of them by its number; 0: it is over */
Flyer* func_80023070(s32 i) {
    if (D_8007916C & (1 << i)) {
        return &D_800B5B40[i];
    }
    return NULL;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_800230B0);
#else
/* a new one: its number, -1: there are too many. Its color goes from `from` to `to` in its life, its size and angle to
 * their ends (kind 0: 0 or 1); v: the speed, a: what is added to it, both may be 0 */
s32 func_800230B0(s32 kind, SVec* at, u32 to, u32 from, s32 size, s32 sizeEnd, s32 angle, s32 angleEnd, SVec* v, SVec* a,
                  s32 (*step)(Flyer* f)) {
    FlyerKind* k;
    s32 i;
    if (kind == 0 && (rand() & 1)) {
        kind = 1;
    }
    k = &D_80079170[kind];
    for (i = 0; i < 32; i++) {
        if (!(D_8007916C & (1 << i))) {
            Flyer* f = &D_800B5B40[i];
            D_8007916C |= 1 << i;
            f->kind = kind;
            f->x = at->x;
            f->y = at->y;
            f->z = at->z;
            f->to = to;
            f->from = from;
            f->time = 0;
            f->angle = angle << 16;
            f->angleSpeed = ((angleEnd << 16) - (angle << 16)) / k->life;
            f->size = k->scale * size << 12;
            f->sizeSpeed = ((k->scale * sizeEnd << 12) - (k->scale * size << 12)) / k->life;
            if (v != NULL) {
                f->v = *v;
            } else {
                f->v.x = f->v.y = f->v.z = 0;
            }
            if (a != NULL) {
                f->a = *a;
            } else {
                f->a.x = f->a.y = f->a.z = 0;
            }
            f->step = step;
            return i;
        }
    }
    return -1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/effects", func_8002331C);
#else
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
            f->x += f->v.x * time >> 12;
            f->y += f->v.y * time >> 12;
            f->z += f->v.z * time >> 12;
            f->v.x += f->a.x * time >> 12;
            f->v.y += f->a.y * time >> 12;
            f->v.z += f->a.z * time >> 12;
            b->x = f->x;
            b->y = f->y;
            b->z = f->z;
            b->size = f->size >> 16 > 0 ? f->size >> 16 : 1;
            b->color = func_8005DA3C();
            b->picture = (picture->blend == 0) << 31 | (frame + picture->first) << 12 | ((f->angle >> 16) & 0xFFF);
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
