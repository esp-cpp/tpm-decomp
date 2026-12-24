#include "common.h"
#include "game.h"
#include "draw.h"
#include "gte.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5B67C", func_8005B67C);
#else
/* (effects.c has these types, too) */
typedef struct {
    /* 0x0 */ s16 x, y;   /* on the screen, from the burst's place (<< 7) */
    /* 0x4 */ s16 vx, vy;
    /* 0x8 */ s16 aging;
    /* 0xA */ s16 life;   /* 0: it is gone */
} Spark; /* size = 0xC */
#define SPARKS 16
typedef struct {
    /* 0x00 */ s16 x, y; /* on the screen */
    /* 0x04 */ s32 gravity;
    /* 0x08 */ s32 lists; /* how many it still has; 0: it is over */
    /* 0x0C */ s32 narrow;
    /* 0x10 */ s32 aging;
    /* 0x14 */ s32 cue;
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
/* The sparks fly on, and are drawn: the lists in `used` (a bit for each), with packets from `packets` on, linked to one
 * list for each burst. A list whose sparks are all gone is taken out of `used`. Where the packets end. */
void* func_8005B67C(u32* used, SparkList* lists, u32* packets) {
    u32 left = *used;
    u32 bit;
    GTE_CSET(GTE_RFC, 0);
    GTE_CSET(GTE_GFC, 0);
    GTE_CSET(GTE_BFC, 0);
    for (bit = 1; bit != 0; bit <<= 1, lists++) {
        SparkBurst* b;
        Spark* s;
        Spark* end;
        u32 *first, *last;
        u32 color, streakColor, code;
        s32 x0, y0, gravity, streak, drag, alive;
        if (!(left & bit)) {
            continue;
        }
        if (D_80088A2C - (u8*)packets < 592) {
            break;
        }
        b = lists->burst;
        s = lists->sparks;
        x0 = b->x;
        y0 = b->y;
        first = b->packets;
        last = b->last != NULL ? b->last : packets;
        gravity = b->gravity;
        streak = b->streak;
        drag = b->drag;
        color = b->color;
        streakColor = b->streakColor;
        code = b->code;
        alive = 0;
        for (end = s + SPARKS; s != end; s++) {
            s32 life = s->life;
            s32 x, y, vx, vy, oldX, oldY, size;
            u32 xy;
            if (life < 0) {
                continue;
            }
            life -= s->aging;
            s->life = life;
            if (life <= 0) {
                continue;
            }
            oldX = s->x;
            oldY = s->y;
            vx = s->vx;
            vy = s->vy;
            x = oldX + vx;
            y = oldY + vy;
            if ((s16)(oldX ^ x) < 0 || y >= 0x7FFF) { /* it is out of the picture */
                s->life = 0;
                continue;
            }
            vy += gravity;
            s->x = x;
            s->y = y;
            vx <<= streak;
            vy <<= streak;
            xy = XY((x >> 7) + x0, (y >> 7) + y0);
            if (streak != 0) {
                packets[0] = TAG(4, first);
                packets[1] = dimmed(streakColor, life) | 0x52000000;
                packets[2] = xy;
                packets[3] = 0;
                packets[4] = XY(((oldX - vx) >> 7) + x0, ((oldY - vy) >> 7) + y0);
                first = packets;
                packets += 5;
            }
            size = (life >> 11) + 1;
            packets[0] = TAG(3, first);
            packets[1] = dimmed(color, life) | code;
            packets[2] = xy;
            packets[3] = XY(size, size);
            first = packets;
            packets += 4;
            s->vx = part_of(vx, drag);
            s->vy = part_of(vy, drag);
            alive = 1;
        }
        if (alive) {
            GTE_SET(GTE_RGBC, streak != 0 ? streakColor : color); /* (as the original leaves it) */
            b->packets = first;
            b->last = last;
        } else {
            left &= ~bit;
            b->lists--;
        }
    }
    *used = left;
    return packets;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5B67C", func_8005B958);
#else
extern s16 D_8007B03C[]; /* sines, 512 to the turn */
/* sixteen sparks, that fly away in random directions; `narrow`: slowly */
void func_8005B958(SparkList* list, s32 narrow, s32 aging, s32 less) {
    Spark* s = list->sparks;
    Spark* end = s + SPARKS;
    u32 r;
    RND_START(r);
    for (; s != end; s++) {
        s32 angle = (r & 0x3FE) >> 1;
        s32 speed, life, age;
        RND_NEXT(r);
        speed = ((s32)(r & 0x7FFF) >> narrow) - less;
        s->x = s->vx = part_of(D_8007B03C[angle], speed);
        s->y = s->vy = part_of(D_8007B03C[(angle + 128) & 0x1FF], speed);
        RND_NEXT(r);
        life = r & 0xFFF;
        RND_NEXT(r);
        age = (r & 0xFF) + aging;
        s->aging = age;
        s->life = life | age >> 16; /* (0, if `aging` is what it should be) */
        RND_NEXT(r);
    }
    RND_END(r + 0x6437);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5B67C", func_8005BA50);
#else
/* (nobody calls it) the product of two directions, 4096: 1 */
s32 func_8005BA50(SVec* a, SVec* b) {
    GTE_SET(GTE_VXY0, *(u32*)&b->x);
    GTE_SET(GTE_VZ0, b->z);
    GTE_CSET(GTE_R13R21, 0);
    GTE_CSET(GTE_R31R32, 0);
    GTE_CSET(GTE_R11R12, (u16)a->x);
    GTE_CSET(GTE_R22R23, (u16)a->y);
    GTE_CSET(GTE_R33, (u16)a->z);
    GTE_MVMVA(0486012);
    return GTE_GET(GTE_MAC1) + GTE_GET(GTE_MAC2) + GTE_GET(GTE_MAC3);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5B67C", func_8005BAAC);
#else
extern u32 D_8005C168[256]; /* the colors of the explosions' cells */
/* The colors of an explosion's cells, to the scratchpad: between those of two of its pictures (0: the first, 4096: the
 * next); next NULL: it gets dark. */
void func_8005BAAC(u8* cells, u8* next, s32 size, s32 part) {
    u32* to = SCRATCH(0);
    u32* end = to + (size & ~3);
    u32 a;
    part = (s16)part;
    if (next == NULL) {
        GTE_CSET(GTE_RFC, 0);
        GTE_CSET(GTE_GFC, 0);
        GTE_CSET(GTE_BFC, 0);
        part = part < 4096 ? 4096 - part : 0;
        do {
            a = D_8005C168[*cells++];
            *to++ = dimmed(a, part);
        } while (to != end);
    } else {
        u32 b;
        do {
            a = D_8005C168[*cells++];
            b = D_8005C168[*next++];
            /* (what is under each part of the second color is the one before it) */
            *to++ = (a & 0xFF000000) | between((a >> 16) & 0xFF, (b >> 12) & 0xFFF, part) << 16 |
                    between((a >> 8) & 0xFF, (b >> 4) & 0xFFF, part) << 8 | between(a & 0xFF, (b << 4) & 0xFFF, part);
        } while (to != end);
        GTE_CSET(GTE_RFC, (b << 4) & 0xFFF);
        GTE_CSET(GTE_GFC, (b >> 4) & 0xFFF);
        GTE_CSET(GTE_BFC, (b >> 12) & 0xFFF);
    }
    GTE_SET(GTE_RGBC, a); /* (as the original leaves it) */
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5B67C", func_8005BCE0);
#else
#define CELLS 16 /* in a row of the explosion's picture */
#define THREE 0x32000000 /* packets with a color for each corner, blended: three corners (6 words), */
#define FOUR 0x3A000000  /* and four (8) */
/* one cell between four corners (their colors and places: above, left and right, and below), cut in two from 1 to 2:
 * where that is black only one half is drawn, or nothing */
static inline u32* cell(u32* p, u32 c0, u32 c1, u32 c2, u32 c3, u32 at0, u32 at1, u32 at2, u32 at3) {
    if (c1 != 0 || c2 != 0) {
        p[0] = TAG(8, p + 9);
        p[1] = c0 | FOUR;
        p[2] = at0;
        p[3] = c1;
        p[4] = at1;
        p[5] = c2;
        p[6] = at2;
        p[7] = c3;
        p[8] = at3;
        return p + 9;
    }
    if (c0 != 0) {
        p[0] = TAG(6, p + 7);
        p[1] = c0 | THREE;
        p[2] = at0;
        p[3] = 0;
        p[4] = at1;
        p[5] = 0;
        p[6] = at2;
        return p + 7;
    }
    if (c3 != 0) {
        p[0] = TAG(6, p + 7);
        p[1] = THREE;
        p[2] = at1;
        p[3] = 0;
        p[4] = at2;
        p[5] = c3;
        p[6] = at3;
        return p + 7;
    }
    return p;
}
/* An explosion: the colors that func_8005BAAC has left in the scratchpad (half: every second one) are the corners of
 * colored cells; around them it is black. x, y, width and height (a cell's) are << 16. Where the packets end. */
void* func_8005BCE0(s32 x, s32 y, s32 width, s32 height, u32* packets, s32 unused, s32 half, PacketList* list) {
    static const u32 black[CELLS + 1];
    u32* colors = SCRATCH(0);
    const u32* above = black;
    const u32* below;
    u32* last = packets;
    s32 count = CELLS + 1; /* (the last one is the next row's first) */
    s32 rows = CELLS - 1;
    s32 step = 1;
    s32 other = 0; /* they are cut from 1 to 2, the next one from 0 to 3, and so on */
    s32 row, k;
    width <<= half;
    height <<= half;
    if (half & 1) {
        count = CELLS / 2;
        rows = CELLS / 2;
        step = 2;
        colors += CELLS + 1;
    }
    below = colors;
    list->first = packets;
    packets[0] = TAG(1, packets + 2);
    packets[1] = 0xE1000220;
    packets += 2;
    for (row = 0; row <= rows; row++) {
        u32 top = y & 0xFFFF0000;
        u32 bottom = (y + height) & 0xFFFF0000;
        u32 left = (u32)x >> 16;
        s32 right = x;
        u32 c0 = 0;
        u32 c2 = 0;
        if (row == rows) {
            below = black;
        }
        for (k = 0; k <= count; k++) {
            u32 c1 = 0;
            u32 c3 = 0;
            u32 to;
            u32* next;
            if (k != count) {
                c1 = above[k * step];
                c3 = below[k * step];
            }
            right += width;
            to = (u32)right >> 16;
            if (other) {
                next = cell(packets, c1, c0, c3, c2, to | top, left | top, to | bottom, left | bottom);
            } else {
                next = cell(packets, c0, c1, c2, c3, left | top, to | top, left | bottom, to | bottom);
            }
            if (next != packets) {
                last = packets;
                packets = next;
            }
            other ^= 1;
            left = to;
            c0 = c1;
            c2 = c3;
        }
        y += height;
        above = below;
        below += CELLS * step;
    }
    *last &= 0xFF000000;
    list->last = last;
    return packets;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5B67C", func_8005BFFC);
#else
/* (a cell of an explosion: `cell` over func_8005BCE0) */
#endif
