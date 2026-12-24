#include "common.h"
#include "game.h"
#include "draw.h"
#include "gte.h"
#include "faces.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005D970);
#else
/* a color between two, 256: `to`. func_8005DA3C gets it: the GTE keeps it */
void func_8005D970(u32 to, u32 from, s32 at) {
    s32 r = (to & 0xFF) << 4;
    s32 g = (to >> 4) & 0xFF0;
    s32 b = (to >> 12) & 0xFF0;
    s32 part = (s16)(at << 4);
    GTE_CSET(GTE_RFC, r);
    GTE_CSET(GTE_GFC, g);
    GTE_CSET(GTE_BFC, b);
    GTE_SET(GTE_RGBC, from);
    GTE_SET(GTE_RGB2, (from & 0xFF000000) | between((from >> 16) & 0xFF, b, part) << 16 |
                          between((from >> 8) & 0xFF, g, part) << 8 | between(from & 0xFF, r, part));
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005D9AC);
#else
/* what is left of a color that has gone `fade` of 4096 of the way to black */
#define LEFT_OF(FADE) ((s16)(FADE) < 4096 ? 4096 - (s16)(FADE) : 0)
/* the GTE's registers as the original leaves them */
static inline void black_is_far(u32 color) {
    GTE_CSET(GTE_RFC, 0);
    GTE_CSET(GTE_GFC, 0);
    GTE_CSET(GTE_BFC, 0);
    GTE_SET(GTE_RGBC, color);
}
/* colors on their way to black (fade 4096); three at a time */
void func_8005D9AC(u32* colors, u32* to, s32 fade, s32 n) {
    u32 part = LEFT_OF(fade);
    black_is_far(0);
    do {
        u32 a = colors[0] & 0xFFFFFF;
        u32 b = colors[1] & 0xFFFFFF;
        u32 c = colors[2] & 0xFFFFFF;
        colors += 3;
        to[0] = dimmed(a, part);
        to[1] = dimmed(b, part);
        to[2] = dimmed(c, part);
        to += 3;
        n -= 3;
    } while (n > 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005DA0C);
#else
/* and one */
u32 func_8005DA0C(u32 color, s32 fade) {
    black_is_far(color);
    return dimmed(color, LEFT_OF(fade));
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005DA3C);
#else
u32 func_8005DA3C(void) {
    return GTE_GET(GTE_RGB2);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005DA48);
#else
/* (the second random generator, with its state in LO, for func_80020B40, which has it in C: RND_START in game.h) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005DA64);
#else
/* (RND_NEXT) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005DA7C);
#else
/* (RND_END) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005DA94);
#else
s32 func_800848BC(s32 x, s32 y, s32 z); /* how far a point is, in the list's depths */
#define SCREEN_X 160 /* from the middle to the sides, */
#define SCREEN_Y 120 /* up and down */
/* are both ends of a line on the same side out of the picture? */
static inline s32 is_outside(u32 a, u32 b) {
    s32 ax = (s16)a, ay = (s32)a >> 16;
    s32 bx = (s16)b, by = (s32)b >> 16;
    return (ax < -SCREEN_X && bx < -SCREEN_X) || (ax > SCREEN_X && bx > SCREEN_X) ||
           (ay < -SCREEN_Y && by < -SCREEN_Y) || (ay > SCREEN_Y && by > SCREEN_Y);
}
/* the depth for what is between two points */
static s32 depth_between(SVec* a, SVec* b) {
    s32 depth = func_800848BC((a->x + b->x) >> 1, (a->y + b->y) >> 1, (a->z + b->z) >> 1) - 32;
    return depth < 0 ? 0 : depth > 1023 ? 1023 : depth;
}
/* one of the triangle's three points (V: its registers) at x, y, z (<< 16) */
#define POINT(V, X, Y, Z)                                            \
    GTE_SET(GTE_VXY0 + 2 * (V), ((u32)(X) >> 16) | ((Y) & 0xFFFF0000)); \
    GTE_SET(GTE_VZ0 + 2 * (V), (Z) >> 16)
/* the same, somewhere around it: 15 random bits, the last 5, 10 and all of them, so far as SHIFT says */
#define POINT_NEAR(V, X, Y, Z, SHIFT)                                                              \
    n = r + 0x6437;                                                                                \
    r = n * 0x731;                                                                                 \
    POINT(V, (X) + ((s32)(n << 27) >> (SHIFT)), (Y) + ((s32)(n << 22) >> (SHIFT)),                 \
          (Z) + ((s32)(n << 17) >> (SHIFT)))
/* a line of one color */
static inline u32* line(u32* p, u32* next, u32 color, u32 from, u32 to) {
    p[0] = TAG(3, next);
    p[1] = color;
    p[2] = from;
    p[3] = to;
    return p + 4;
}
#define LINE 0x42000000 /* (blended) */
#define LIGHTNING_PARTS 32
/* Lightning between two points: three lines that jump about, the first (color) the least, the other two (color2) more.
 * list->first is NULL if nothing is seen of it, or the packets' buffer is full. Where the packets end. */
void* func_8005DA94(u32* packets, PacketList* list, SVec* from, SVec* to, u32 color, u32 color2) {
    s32 x, y, z, dx, dy, dz;
    s32 left;
    u32 last0, last1, last2;
    u32 r, n;
    if (D_80088A2C - (u8*)packets < 1544) {
        list->first = NULL;
        return packets;
    }
    GTE_SET(GTE_VXY0, *(u32*)&from->x);
    GTE_SET(GTE_VZ0, from->z);
    GTE_SET(GTE_VXY1, *(u32*)&to->x);
    GTE_SET(GTE_VZ1, to->z);
    GTE_RTPT();
    if (is_outside(GTE_GET(GTE_SXY0), GTE_GET(GTE_SXY1))) {
        list->first = NULL;
        return packets;
    }
    dx = (to->x - from->x) << 11; /* << 16, and in 32 parts */
    dy = (to->y - from->y) << 11;
    dz = (to->z - from->z) << 11;
    x = from->x << 16;
    y = from->y << 16;
    z = from->z << 16;
    list->first = packets;
    packets[0] = TAG(1, packets + 2);
    packets[1] = 0xE1000220;
    packets += 2;
    color = (color & 0xFFFFFF) | LINE;
    color2 = (color2 & 0xFFFFFF) | LINE;
    RND_START(r);
    last0 = last1 = last2 = 0;
    for (left = LIGHTNING_PARTS - 1; left >= 0; left--) {
        u32 at0, at1, at2;
        if (left == LIGHTNING_PARTS - 1 || left == 0) { /* its ends */
            POINT(0, x, y, z);
            POINT(1, x, y, z);
            POINT(2, x, y, z);
        } else {
            POINT_NEAR(0, x, y, z, 12);
            POINT_NEAR(1, x, y, z, 11);
            POINT_NEAR(2, x, y, z, 10);
        }
        GTE_RTPT();
        x += dx;
        y += dy;
        z += dz;
        at0 = GTE_GET(GTE_SXY0);
        at1 = GTE_GET(GTE_SXY1);
        at2 = GTE_GET(GTE_SXY2);
        if (left != LIGHTNING_PARTS - 1) {
            packets = line(packets, packets + 4, color, last0, at0);
            packets = line(packets, packets + 4, color2, last1, at1);
            if (left == 0) {
                list->last = packets;
                packets = line(packets, NULL, color2, last2, at2);
            } else {
                packets = line(packets, packets + 4, color2, last2, at2);
            }
        }
        last0 = at0;
        last1 = at1;
        last2 = at2;
    }
    RND_END(r);
    list->depth = depth_between(from, to);
    return packets;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005DEE4);
#else
#define THIN_PARTS 16
/* and a thin one: one line */
void* func_8005DEE4(u32* packets, PacketList* list, SVec* from, SVec* to, u32 color) {
    s32 x, y, z, dx, dy, dz;
    s32 left;
    u32 last, r;
    if (D_80088A2C - (u8*)packets < 560) {
        list->first = NULL;
        return packets;
    }
    GTE_SET(GTE_VXY0, *(u32*)&from->x);
    GTE_SET(GTE_VZ0, from->z);
    GTE_SET(GTE_VXY1, *(u32*)&to->x);
    GTE_SET(GTE_VZ1, to->z);
    GTE_RTPT();
    if (is_outside(GTE_GET(GTE_SXY0), GTE_GET(GTE_SXY1))) {
        list->first = NULL;
        return packets;
    }
    dx = (to->x - from->x) << 12;
    dy = (to->y - from->y) << 12;
    dz = (to->z - from->z) << 12;
    x = from->x << 16;
    y = from->y << 16;
    z = from->z << 16;
    list->first = packets;
    packets[0] = TAG(1, packets + 2);
    packets[1] = 0xE1000220;
    packets += 2;
    color = (color & 0xFFFFFF) | LINE;
    RND_START(r);
    last = 0;
    for (left = THIN_PARTS - 1; left >= 0; left--) {
        u32 at;
        if (left == THIN_PARTS - 1 || left == 0) {
            POINT(0, x, y, z);
        } else { /* (up to 8 aside) */
            u32 n = r + 0x6437;
            r = n * 0x731;
            GTE_SET(GTE_VXY0, XY((x >> 16) + ((s32)(n << 27) >> 28), (y >> 16) + ((s32)(n << 22) >> 28)));
            GTE_SET(GTE_VZ0, (z >> 16) + ((s32)(n << 17) >> 28));
        }
        GTE_RTPS();
        x += dx;
        y += dy;
        z += dz;
        at = GTE_GET(GTE_SXY2);
        if (left != THIN_PARTS - 1) {
            if (left == 0) {
                list->last = packets;
                packets = line(packets, NULL, color, last, at);
            } else {
                packets = line(packets, packets + 4, color, last, at);
            }
        }
        last = at;
    }
    RND_END(r);
    list->depth = depth_between(from, to);
    return packets;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game_5D970", __start);

INCLUDE_ASM("asm/us/nonmatchings/game_5D970", __main);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005F3C4);
#else
/* (which routine is for which FACES_: the switch in func_8005FE28) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005F3D8);
#else
/* Which cell comes next: what the original has here are addresses of its own code (the parts of func_8005FBC0), which
 * Search.step keeps. So a search can go on in the one what has begun in the other. */
#define STEP_DOWN FN(8005FBC0)
#define STEP_UP FN(8005FBE8)
#define STEP_BOX FN(8005FC10)
#define STEP_WAY FN(8005FC8C)
extern s32 D_80057C94;     /* the floor mirrors (level 8): it has a second picture of the level under it, 70 rows on */
extern FoundFace D_8005E288[]; /* the crates' faces near the search's point, */
extern FoundFace D_8005E294[]; /* or a cell's (there is room for 99) */
/* a cell's faces, their corners as places in the level; NULL: it has none */
static FoundFace* cell_faces(u32 cell) {
    SearchCells* s = SEARCH_CELLS;
    u32 x = (cell & 0xFF) ^ 0x80; /* (in the tables they count from -128 on) */
    u32 y = ((cell >> 8) & 0xFF) ^ 0x80;
    s32 z = ((cell >> 16) & 0xFF) ^ 0x80;
    s32 top = ((cell >> 8) & 0xFF00) + 256;
    s32 xy = (x << 8) | (cell & 0xFF00) << 16; /* its first corner; x + 0x8000, so that nothing is carried over to y */
    s32 flip = 0, add = 0, shift = 2;
    s32 mirrored = 0;
    s32 k, kind, low;
    u32 head;
    u8* columns;
    u8* entry;
    u32* p;
    FoundFace* to;
    if (D_80057C94 != 0) {
        if (z >= 64) {
            y += 70;
            if (y & 0xFF00) {
                return NULL;
            }
            z -= 10;
        } else {
            z += 10;
        }
    }
    /* the row has cells from here to there, and so on */
    columns = s->rows + y * 2;
    k = *(u16*)columns;
    if (k == 0) {
        return NULL;
    }
    for (columns += 2 + k;; columns += 2) {
        if (columns[0] == 0 || columns[0] > x) {
            return NULL;
        }
        if (x < columns[1]) {
            break;
        }
    }
    /* what is in this one from the lowest level to the highest */
    entry = s->cells + (((y - s->firstRow) << 8) + x) * 8;
    low = (((u32*)entry)[0] >> 18) & 0x7F;
    if (z < low || z >= (s32)(((u32*)entry)[0] >> 25)) {
        return NULL;
    }
    kind = *(s32*)(s->cells + (((u32*)entry)[1] & 0x1FFFF) * 4 + (z - low) * 4);
    if (kind == 0) {
        return NULL;
    }
    /* many cells are the same but for how they are turned: the top three bits */
    p = (u32*)(s->cells + (((u32)kind >> 9) & 0xFFFFC));
    k = 0;
    if (kind < 0) { /* y the other way */
        flip = 0xFF << 11;
        add = 0x7F << 11;
        mirrored = 1;
        k = 2;
    }
    if (kind & 0x40000000) { /* x the other way */
        flip |= 0xFF << 3;
        add |= 0x7F << 3;
        mirrored ^= 1;
        k += 1;
    }
    {
        s32 right = k ^ 1; /* the corners' numbers: next to the first one in x, */
        s32 up = k ^ 2;    /* and in y */
        s32 far = k ^ 3;
        s32 v;
        if (kind & 0x20000000) { /* x is y */
            right = k ^ 2;
            up = k ^ 1;
            shift = 10;
            mirrored ^= 1;
        }
        s->points[1 + k].z = s->points[1 + right].z = s->points[1 + up].z = s->points[1 + far].z = top - 256;
        s->points[5 + k].z = s->points[5 + right].z = s->points[5 + up].z = s->points[5 + far].z = top;
        v = xy ^ 0x8000;
        s->points[1 + k].xy = v;
        s->points[5 + k].xy = v;
        v = (xy + 256) ^ 0x8000;
        s->points[1 + right].xy = v;
        s->points[5 + right].xy = v;
        v = (xy ^ 0x8000) + (256 << 16);
        s->points[1 + up].xy = v;
        s->points[5 + up].xy = v;
        v = ((xy + 256) ^ 0x8000) + (256 << 16);
        s->points[1 + far].xy = v;
        s->points[5 + far].xy = v;
    }
    to = D_8005E294;
    head = *p++;
    for (;;) {
        s32 count = ((head >> 6) & 63) + 1;
        /* more points: x and y are half as large there, z a quarter and down from the top */
        for (k = head & 31; k > 0; k--) {
            u32 w = (*p++ + add) ^ flip;
            u32 v = ((w >> shift) & 0x1FE) | ((w << (shift + 4)) & 0x1FE0000);
            s->points[w >> 27].xy = (v + xy) ^ 0x8000;
            s->points[w >> 27].z = top - ((w >> 18) & 0x1FC);
        }
        do { /* faces: four points' numbers, and its own (0: that is too large, and in the next word) */
            u32 w = *p;
            s32 number = w & 0xFFF;
            s32* face;
            if (w >> 27 == 0) { /* (none) */
                p += number == 0 ? 3 : 2;
                continue;
            }
            p++;
            if (number == 0) {
                number = *p++;
            }
            face = (s32*)(s->faces + number * 8);
            if (*face >= 0) {
                s32* a = &s->points[w >> 27].xy;
                s32* b = &s->points[(w >> 22) & 31].xy;
                s32* c = &s->points[(w >> 17) & 31].xy;
                s32* d = &s->points[(w >> 12) & 31].xy;
                s32* out = (s32*)to->corners;
                if (mirrored) { /* around the other way: a, b, d, c */
                    s32* t = c;
                    c = d;
                    d = t;
                } else { /* a, c, d, b */
                    s32* t = b;
                    b = c;
                    c = c == d ? t : d; /* (a triangle) */
                    d = t;
                }
                to->face = TAG(kind, face);
                to->thing = 0;
                out[0] = a[0];
                out[1] = a[1];
                out[2] = b[0];
                out[3] = b[1];
                out[4] = c[0];
                out[5] = c[1];
                out[6] = d[0];
                out[7] = d[1];
                to++;
            }
        } while (--count > 0);
        if (!(head & 0x20)) {
            break;
        }
        head = *p++;
    }
    to->face = 0;
    return to != D_8005E294 ? D_8005E294 : NULL;
}
/* the next cell the way goes through (as x | y << 8 | z << 16); negative: there is none */
static s32 next_on_way(void) {
    SearchList* s = SEARCH_LIST;
    s32 cell = *(s32*)s->cell.line.at;
    s32 over = cell >> 24;
    s32 k, edge, a, b, c;
    if (cell < 0 || over == 7) {
        s->cell.line.over = -1;
        return cell;
    }
    /* which side of the cell is the first that it comes to? */
    a = s->cell.line.edge[0];
    b = s->cell.line.edge[1];
    c = s->cell.line.edge[2];
    GTE_CSET(GTE_R11R12, a);
    GTE_CSET(GTE_R22R23, b);
    GTE_CSET(GTE_R33, c);
    GTE_SET(GTE_IR1, s->cell.line.way[0]);
    GTE_SET(GTE_IR2, s->cell.line.way[1]);
    GTE_SET(GTE_IR3, s->cell.line.way[2]);
    GTE_OP0();
    if ((GTE_GET(GTE_MAC1) ^ b ^ c) < 0) {
        k = (GTE_GET(GTE_MAC3) ^ a ^ b) < 0 ? 0 : 1;
    } else {
        k = (GTE_GET(GTE_MAC2) ^ c ^ a) < 0 ? 2 : 0;
    }
    edge = s->cell.line.edge[k];
    if (s->cell.line.way[k] < 0) {
        edge -= 256;
        s->cell.line.at[k]--;
        if (edge < s->cell.line.way[k]) {
            s->cell.line.over = over | 1 << k;
        }
    } else {
        edge += 256;
        s->cell.line.at[k]++;
        if (edge > s->cell.line.way[k]) {
            s->cell.line.over = over | 1 << k;
        }
    }
    s->cell.line.edge[k] = edge;
    return cell;
}
/* the next cell; negative: there is none */
static s32 next_cell(void) {
    Search* s = SEARCH;
    SearchList* list = SEARCH_LIST;
    void* step = s->step;
    if (step == STEP_DOWN || step == STEP_UP) {
        s32 cell = list->cell.column.cell;
        if (list->cell.column.done == list->cell.column.most) {
            return -1;
        }
        list->cell.column.done++;
        list->cell.column.cell = step == STEP_DOWN ? cell - 0x10000 : cell + 0x10000;
        return cell;
    }
    if (step == STEP_BOX) {
        s32 x = list->cell.box.x;
        s32 y = list->cell.box.y;
        s32 z = list->cell.box.z;
        s32 cell = -1;
        if (z <= s->high[2] >> 8) {
            cell = (x & 0xFF) | (y & 0xFF) << 8 | (z & 0xFF) << 16;
            if (++x > s->high[0] >> 8) {
                x = s->low[0] >> 8;
                if (++y > s->high[1] >> 8) {
                    y = s->low[1] >> 8;
                    z++;
                }
            }
        }
        list->cell.box.x = x;
        list->cell.box.y = y;
        list->cell.box.z = z;
        return cell;
    }
    return next_on_way();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005F838);
#else
/* (`at` is somewhat higher as long as it is looked for: the water may be above it) */
s32 func_8005F838(SVec* at) {
    Search* s = SEARCH;
    at->z += 512;
    func_8005FE28(at, 0, FACES_BELOW, at, 0);
    at->z -= 512;
    s->from.x = at->x;
    s->from.y = at->y;
    s->from.z = at->z;
    return (s32)func_8005F880(-1, 0, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005F880);
#else
#define GROUND_WATER 14
extern u8* D_800B6F88;
extern s32 D_800B6AD0; /* the height of the water that func_8005F838 has found */
void func_8005099C(FoundFace* to, SVec* at); /* the crates' faces near a place */
/* what moves in the level and has faces, and all that is in the box around them (a link takes 0x2C bytes only, without
 * the face's `crate`: func_80055148 makes them) */
typedef struct FaceLink {
    struct FaceLink* next;
    FoundFace at;
} FaceLink;
typedef struct FaceThing {
    /* 0x00 */ struct FaceThing* next;
    /* 0x04 */ s16 lowX, highX, lowY, highY, lowZ, highZ;
    /* 0x10 */ FaceLink first;
} FaceThing;
s32 func_8006031C(s32 x, s32 y, s32 z, SVec* to);
/* is it one of those that are looked for? (kinds -1: water) */
static inline s32 is_wanted(u32 flags, s32 kinds, s32 with) {
    if (kinds == 0) {
        return 1;
    }
    if (kinds < 0) {
        return FACE_GROUND(flags) == GROUND_WATER;
    }
    return ((flags & kinds) == 0) != with;
}
/* is the search's point over the face, or nearly? */
#define ALL(A, B, C, D, IS) ((A) IS && (B) IS && (C) IS && (D) IS)
static s32 is_over(FoundFace* f) {
    Search* s = SEARCH;
    s32 x = s->low[0];
    s32 y = s->low[1];
    SVec* p = f->corners;
    if (ABS(x - p[0].x) > 272 || ABS(y - p[0].y) > 272) {
        return 0;
    }
    return !(ALL(p[0].x, p[1].x, p[2].x, p[3].x, < x) || ALL(p[0].x, p[1].x, p[2].x, p[3].x, > x) ||
             ALL(p[0].y, p[1].y, p[2].y, p[3].y, < y) || ALL(p[0].y, p[1].y, p[2].y, p[3].y, > y));
}
/* how far this water's surface is above the point */
static s32 water_above(FoundFace* f) {
    Search* s = SEARCH;
    s32 d;
    s->corners[0] = f->corners[0];
    func_8005A510(f->corners);
    d = func_8005A1B0();
    D_800B6AD0 = s->from.z + d;
    return d;
}
/* The next one of the faces near where func_8005FE28 was told to look: the level's, cell after cell, the crates', then
 * those of what else moves. with 1: it has one of the FACE_ flags of `kinds`, 0: it has none of them; kinds 0: any.
 * near 2: only if the point is over it (of those that move). The original forgets that, and changes `with`, after the
 * first face that is not; nobody passes anything but 0. NULL: there are no more.
 * kinds -1: water. The result is how far it is above the point; FAR_AWAY: there is none. */
FoundFace* func_8005F880(s32 kinds, s32 with, s32 near) {
    Search* s = SEARCH;
    SearchList* list = SEARCH_LIST;
    FaceThing* thing;
    FaceLink* link = NULL;
    if (!list->things) {
        FoundFace* f = list->next;
        for (;;) {
            s32 cell;
            while ((f->face & 0xFFFFFF) != 0) {
                FoundFace* it = f++;
                if (is_wanted(FACE_FLAGS(it->face), kinds, with)) {
                    if (kinds < 0) {
                        return (FoundFace*)water_above(it);
                    }
                    list->next = f;
                    return it;
                }
            }
            if (list->cellsOver) {
                break;
            }
            do {
                cell = next_cell();
                f = cell >= 0 ? cell_faces(cell) : D_8005E288;
            } while (f == NULL);
            if (cell < 0) {
                list->cellsOver = 1;
                if (kinds < 0) {
                    break; /* (crates are no water) */
                }
                func_8005099C(D_8005E288, &s->from);
            }
        }
        list->things = 1;
        thing = *(FaceThing**)(D_800B6F88 - 4);
    } else {
        link = list->next;
        thing = s->thing;
        if (link == NULL) {
            thing = thing->next;
        }
    }
    for (; thing != NULL; thing = thing->next, link = NULL) {
        if (link == NULL) {
            if (s->high[0] < thing->lowX || thing->highX < s->low[0] || s->high[1] < thing->lowY ||
                thing->highY < s->low[1] || s->high[2] < thing->lowZ || thing->highZ < s->low[2]) {
                continue;
            }
            s->thing = thing;
            link = &thing->first;
        }
        do {
            FoundFace* it = &link->at;
            link = link->next;
            if (is_wanted(*(u32*)it->face, kinds, with)) {
                if ((near || kinds < 0) && !is_over(it)) {
                    continue;
                }
                if (kinds < 0) {
                    return (FoundFace*)water_above(it);
                }
                list->next = link;
                return it;
            }
        } while (link != NULL);
    }
    if (kinds < 0) {
        D_800B6AD0 = -0x10000;
        return (FoundFace*)FAR_AWAY;
    }
    return NULL;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005FBC0);
#else
/* (the next cell: `next_cell` over func_8005F838) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005FE28);
#else
extern u8 *D_8009A998, *D_8009A994, *D_80099128; /* the level's cells, faces, and rows of cells (load.c) */
extern s32 D_8009A9AC;                           /* the first row's number */
/* the box around two points, `margin` larger to each side */
static inline void box_around(Search* s, SVec* a, SVec* b, s32 margin) {
    s->low[0] = (a->x < b->x ? a->x : b->x) - margin;
    s->high[0] = (a->x < b->x ? b->x : a->x) + margin;
    s->low[1] = (a->y < b->y ? a->y : b->y) - margin;
    s->high[1] = (a->y < b->y ? b->y : a->y) + margin;
    s->low[2] = (a->z < b->z ? a->z : b->z) - margin;
    s->high[2] = (a->z < b->z ? b->z : a->z) + margin;
}
/* the cells of one column, from the height z on */
static inline void look_in_column(SVec* at, s32 z, s32 height, s32 cells, void* step) {
    Search* s = SEARCH;
    SearchList* list = SEARCH_LIST;
    s->step = step;
    s->from.x = s->to.x = at->x;
    s->from.y = s->to.y = at->y;
    s->from.z = z;
    s->to.z = z + height;
    list->cell.column.cell = (u16)at->x >> 8 | (u16)at->y >> 8 << 8 | z >> 8 << 16;
    list->cell.column.most = cells;
    list->cell.column.done = 0;
    box_around(s, &s->from, &s->to, 0);
}
/* those on the way from one point to another. More than 0x7FFF is too far: there are none. */
static inline void look_on_way(SVec* from, SVec* to, s32 margin) {
    Search* s = SEARCH;
    SearchList* list = SEARCH_LIST;
    s16* a = &from->x;
    s16* b = &to->x;
    s32 far = 0;
    s32 over = 0;
    s32 k;
    s->step = STEP_WAY;
    box_around(s, from, to, margin);
    for (k = 0; k < 3; k++) {
        s32 way = b[k] - a[k];
        s32 edge;
        list->cell.line.at[k] = a[k] >> 8;
        list->cell.line.way[k] = way;
        if (way < 0) {
            edge = -1 - (a[k] & 0xFF);
            if (edge < way) {
                over |= 1 << k;
            }
            far |= -way;
        } else {
            edge = 256 - (a[k] & 0xFF);
            if (way < edge) {
                over |= 1 << k;
            }
            far |= way;
        }
        list->cell.line.edge[k] = edge;
    }
    list->cell.line.over = far >= 0x8000 ? -1 : over;
}
void func_8005FE28(SVec* at, s32 radius, s32 how, SVec* to, s32 margin) {
    Search* s = SEARCH;
    SearchCells* cells = SEARCH_CELLS;
    SearchList* list = SEARCH_LIST;
    cells->rows = D_80099128;
    cells->faces = D_8009A994;
    cells->cells = D_8009A998;
    cells->firstRow = D_8009A9AC;
    list->next = cells->points; /* nothing yet: the word there is 0 */
    cells->points[0].xy = 0;
    list->things = 0;
    list->cellsOver = 0;
    switch (how) {
    case FACES_BELOW:
        look_in_column(at, (u16)at->z + 256, -1536, 6, STEP_DOWN);
        break;
    case FACES_ABOVE:
        look_in_column(at, (u16)at->z, 768, 3, STEP_UP);
        break;
    case FACES_NEAR:
        s->step = STEP_BOX;
        box_around(s, at, to, margin);
        s->radius2 = radius * radius;
        list->cell.line.way[0] = s->low[0] >> 8; /* (box.x, y and z) */
        list->cell.line.way[1] = s->low[1] >> 8;
        list->cell.line.way[2] = s->low[2] >> 8;
        list->cell.line.edge[0] = radius; /* (nobody reads that) */
        break;
    case FACES_WAY:
        look_on_way(at, to, margin);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005FF20);
#else
/* (FACES_BELOW: `look_in_column` over func_8005FE28) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8005FFB8);
#else
/* (FACES_NEAR, in func_8005FE28) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_80060004);
#else
/* (FACES_WAY: `look_on_way` over func_8005FE28) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_80060168);
#else
/* (`box_around` over func_8005FE28) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_80060204);
#else
/* (`is_over` over func_8005F880) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_5D970", func_8006031C);
#else
extern s16 D_80080424[]; /* what makes numbers of a square's size (its top 10 to 12 bits) 4096 long */
/* The same direction, 4096 long (0, 0, 0: up); how long it was. to NULL: the GTE has it then, in IR1 to IR3, and the
 * result is 0. (It is not in recomp/native.us.txt: hand-written code that is translated keeps the original, which
 * leaves some registers alone that this does not: func_8005A7E4 has something in $v1, func_80084A74 in $t3 and $t4.) */
s32 func_8006031C(s32 x, s32 y, s32 z, SVec* to) {
    s16 x0 = x, y0 = y, z0 = z;
    s32 square = x0 * x0 + y0 * y0 + z0 * z0;
    s32 half, scale;
    s32 length = 0;
    GTE_CSET(GTE_R11R12, XY(x, y));
    GTE_CSET(GTE_R13R21, z);
    if (square == 0) {
        x = 0;
        y = 0;
        z = 4096;
    } else {
        if (square < 0) { /* (it is too large) */
            square = (u32)square >> 2;
            x >>= 1;
            y >>= 1;
            z >>= 1;
            half = 1;
        } else {
            GTE_SET(GTE_LZCS, square);
            half = GTE_GET(GTE_LZCR) >> 1;
        }
        scale = D_80080424[half <= 10 ? (u32)square >> (10 - half) * 2 : square << (half - 10) * 2];
        x = part_of(x << half >> 4, scale);
        y = part_of(y << half >> 4, scale);
        z = part_of(z << half >> 4, scale);
        length = ((long long)(x0 * x) + y0 * y + z0 * z) >> 12;
    }
    if (to == NULL) {
        GTE_SET(GTE_IR1, x);
        GTE_SET(GTE_IR2, y);
        GTE_SET(GTE_IR3, z);
        return 0;
    }
    to->x = x;
    to->y = y;
    to->z = z;
    return length;
}
#endif
