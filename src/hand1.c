#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "faces.h"
#include "gte.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_800520D0);
#else
/* What is left of the game's own assembly begins here: how a level's world is drawn (func_80052618), its lights, what
 * of it is in sight. */
#define PAIR(LOW, HIGH) ((u32)(u16)(LOW) | (u32)(HIGH) << 16)
extern u32* D_8009A99C; /* the world's 128 colors, a number of bytes, and Glows */
extern u32* D_8009A9A4; /* what has become of its things (0: the end); 0x4000: seen */
/* a cell's colors changed by a light: what the word was */
typedef struct {
    u32* at;
    u32 was;
} Lit;
/* From the camera's matrix (its axes are the rows) to the GTE's: the world turned the other way, with the camera at
 * 0; `scale` (0x1000: 1) stretches what is on the screen's height. */
static inline void set_camera(Matrix* m, s32 scale, s32 x, s32 y, s32 z) {
    GTE_SET(GTE_IR1, m->m[0][1]);
    GTE_SET(GTE_IR2, m->m[1][1]);
    GTE_SET(GTE_IR3, m->m[2][1]);
    GTE_SET(GTE_IR0, -scale);
    GTE_GPF();
    GTE_CSET(GTE_R11R12, PAIR(m->m[0][0], m->m[1][0]));
    GTE_CSET(GTE_R31R32, PAIR(-m->m[0][2], -m->m[1][2]));
    GTE_CSET(GTE_R33, -m->m[2][2]);
    GTE_CSET(GTE_R13R21, PAIR(m->m[2][0], GTE_GET(GTE_IR1)));
    GTE_CSET(GTE_R22R23, PAIR(GTE_GET(GTE_IR2), GTE_GET(GTE_IR3)));
    GTE_SET(GTE_IR1, x);
    GTE_SET(GTE_IR2, y);
    GTE_SET(GTE_IR3, z);
    GTE_MVMVA(049E012);
    GTE_CSET(GTE_TRX, -GTE_GET(GTE_MAC1));
    GTE_CSET(GTE_TRY, -GTE_GET(GTE_MAC2));
    GTE_CSET(GTE_TRZ, -GTE_GET(GTE_MAC3));
}
void func_800520D0(Matrix* m, s32 scale) {
    set_camera(m, scale, m->t[0] - 0x8000, m->t[1] - 0x8000, m->t[2]);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_800521C0);
#else
u32 func_80052070(u32 n);
/* The same for func_80052618, where the camera's cell is the one at 0x40, 0x40 (its places have to be positive
 * numbers); and what it asks whether a block is in sight: the planes through the camera and the sides of the screen,
 * which is 2 * right and 2 * down large. In the light matrix: the lower side, left, right; in the colors': the upper
 * side, and before it, for a whole stack of blocks, that one again or (if the camera looks up) one that stands upright.
 * What is not farther out than CELL_RADIUS is in sight. */
#define CELL_RADIUS 222 /* from a block's middle to its corners */
void func_800521C0(Matrix* m, s32 right, s32 down, s32 scale) {
    s16* const eye = SCRATCH(0x3E4);
    s32 ahead = GTE_CGET(GTE_H);
    s32 n, cosine, sine, x, y, z;
    u32 ax, ayz, bz;
    GTE_SET(GTE_IR1, right);
    GTE_SET(GTE_IR2, down);
    GTE_SET(GTE_IR3, ahead);
    GTE_SQR0();
    x = GTE_GET(GTE_MAC1);
    y = GTE_GET(GTE_MAC2);
    z = GTE_GET(GTE_MAC3);
    GTE_CSET(GTE_R11R12, ((s32*)m)[0]);
    GTE_CSET(GTE_R13R21, ((s32*)m)[1]);
    GTE_CSET(GTE_R22R23, ((s32*)m)[2]);
    GTE_CSET(GTE_R31R32, ((s32*)m)[3]);
    GTE_CSET(GTE_R33, m->m[2][2]);
    /* left and right */
    n = func_80052070((x + z) << 12);
    cosine = (ahead << 18) / n;
    sine = (right << 18) / n;
    GTE_SET(GTE_VXY0, cosine);
    GTE_SET(GTE_VZ0, -sine);
    GTE_MVMVA(0486012);
    ax = GTE_GET(GTE_IR1);
    ayz = PAIR(GTE_GET(GTE_IR2), GTE_GET(GTE_IR3));
    GTE_SET(GTE_VXY0, -cosine); /* (and y is -1) */
    GTE_MVMVA(0486012);
    GTE_CSET(GTE_L22L23, ayz);
    GTE_CSET(GTE_L31L32, PAIR(GTE_GET(GTE_IR1), GTE_GET(GTE_IR2)));
    GTE_CSET(GTE_L33, GTE_GET(GTE_IR3));
    /* down and up */
    n = func_80052070((y + z) << 12);
    cosine = (ahead << 18) / n;
    sine = (down << 18) / n;
    GTE_SET(GTE_VXY0, -cosine << 16);
    GTE_SET(GTE_VZ0, -sine);
    GTE_MVMVA(0486012);
    ayz = PAIR(GTE_GET(GTE_IR1), GTE_GET(GTE_IR2));
    bz = GTE_GET(GTE_IR3);
    GTE_SET(GTE_VXY0, cosine << 16);
    GTE_MVMVA(0486012);
    GTE_CSET(GTE_L11L12, ayz);
    GTE_CSET(GTE_L13L21, PAIR(bz, ax));
    x = GTE_GET(GTE_IR1);
    y = GTE_GET(GTE_IR2);
    z = GTE_GET(GTE_IR3);
    GTE_CSET(GTE_LG2LG3, PAIR(y, z));
    if (z <= 0) {
        GTE_CSET(GTE_LR3LG1, PAIR(z, x));
        GTE_CSET(GTE_LR1LR2, PAIR(x, y));
    } else {
        GTE_SET(GTE_IR1, x);
        GTE_SET(GTE_IR2, y);
        GTE_SQR0();
        GTE_CSET(GTE_LR3LG1, PAIR(0, x));
        n = func_80052070(GTE_GET(GTE_MAC1) + GTE_GET(GTE_MAC2));
        GTE_CSET(GTE_LR1LR2, PAIR((x << 12) / n, (y << 12) / n));
    }
    eye[0] = x = (m->t[0] & 0xFF) | 0x4000;
    eye[1] = y = (m->t[1] & 0xFF) | 0x4000;
    z = m->t[2];
    GTE_SET(GTE_VXY0, y << 16 | x);
    GTE_SET(GTE_VZ0, z);
    GTE_MVMVA(04A6012);
    GTE_CSET(GTE_RBK, CELL_RADIUS - GTE_GET(GTE_MAC1));
    GTE_CSET(GTE_GBK, CELL_RADIUS - GTE_GET(GTE_MAC2));
    GTE_CSET(GTE_BBK, CELL_RADIUS - GTE_GET(GTE_MAC3));
    GTE_MVMVA(04C6012);
    GTE_CSET(GTE_RFC, CELL_RADIUS - GTE_GET(GTE_MAC1));
    GTE_CSET(GTE_GFC, CELL_RADIUS - GTE_GET(GTE_MAC2));
    set_camera(m, scale, x, y, z);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80052538);
#else
/* (numbers: how the eight strips of func_80052668 go around the camera) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80052618);
#else
/* The world: cells of 256 * 256, 256 to a row from its first row on; D_80099128 has which of them there are. Over a
 * cell is a stack of blocks, each 256 high: a word for each (0: nothing is there). Where something is in the world is
 * told in words from its begin (WORDS). */
typedef struct {
    u32 colors; /* 0..17: a color's number (< ONE_COLOR), or ONE_COLOR + where its blocks' colors are: for each level of
                 * their corners a word, the numbers of four colors or LIT(four colors); 18..: its levels */
    u32 blocks; /* 0..16: where they are; 17..23: its mark in D_8009A9A4, set when it is seen (0: none); 24..: the
                 * groups of its faces (FACE_CELLS_GROUPS) */
} Cell;
#define CELLS 256
#define CELL_COLORS 0x3FFFF
#define CELL_BOTTOM(COLORS) ((COLORS) >> 18 & 0x7F)
#define CELL_TOP(COLORS) ((COLORS) >> 25)
#define ONE_COLOR 0x80
#define LIT(COLORS) ((u32)(COLORS) | 0x80000000)
#define WORLD_ROW(WORLD) (((u8*)(WORLD))[-0x18])   /* the first one's number, */
#define WORLD_LEVEL(WORLD) (((s8*)(WORLD))[-0x17]) /* and the level's */
#define WORDS(WORLD, AT) ((u32*)(WORLD) + (AT))
extern Cell* D_8009A998;
extern u16* D_80099128;
static void find_blocks(u32* runs, Cell* cell, s32 x, s32 y, s32 floor);
static u32* draw_blocks(u32* packet, u32* ot, s32 x, s32 y, s32 z, s32 page, const u32* runs, u32 waves, s32 time);
/* the four corners' colors, from a level's word */
static inline void corner_colors(u32* corners, u32 word, const u32* colors) {
    if ((s32)word < 0) {
        const u32* lit = (u32*)(word & 0x7FFFFFFF);
        corners[0] = lit[0];
        corners[1] = lit[1];
        corners[2] = lit[2];
        corners[3] = lit[3];
    } else {
        corners[0] = colors[word & 0xFF];
        corners[1] = colors[word >> 8 & 0xFF];
        corners[2] = colors[word >> 16 & 0xFF];
        corners[3] = colors[word >> 24];
    }
}
/* The world as it is seen from a place in it (the GTE has the rest: func_800521C0): packets from `packet` on, in the
 * drawing order `ot`. Nothing below `floor` is drawn. `cell` is the one the camera is in, `page` the picture of the
 * frame before, for what is half there. `seen`: where the packets have to end; behind it is room for the blocks in
 * sight. `waves`: the way they go (x, y). Returns the packets' end. */
void* func_80052618(void* packet, u32* ot, s32 x, s32 y, s32 z, s32 floor, Cell* cell, s32 page, u32* seen, u32 waves,
                    s32 time) {
    find_blocks(seen, cell, x, y, floor);
    return draw_blocks(packet, ot, x, y, z, page, seen, waves, time);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80052668);
#else
/* (its first part, up to 0x80052D10; the rest is draw_blocks) */
/* The blocks in sight: runs of one over the other, a word each; 0 is the end. */
#define RUN_CELL(RUN) ((RUN) & 0xFFFF)             /* row * 256 + column */
#define RUN_BLOCKS(RUN) (((RUN) >> 16 & 0x7F) + 1) /* so many, */
#define RUN_LEVEL(RUN) ((RUN) >> 24 & 0x7F)        /* from this level on */
#define RUN_ON 0x80000000 /* over those of the run before, after RUN_LEVEL empty places (it has no RUN_CELL) */
#define RINGS 31          /* so many cells around the camera's are looked at */
#define MAP (2 * RINGS + 1)
enum { CELL_OUT = -1, CELL_NONE = 0, CELL_NEAR = 5, CELL_THERE = 12 };
/* A strip of cells from the camera's outwards: what is in sight of it in the ring that was done last. (The steps are
 * for one ring and for one cell along it; in the map and among the cells in bytes.) */
typedef struct {
    s8 from, to; /* cells of it (from < 0: none; `map`, `cell` and `at` are those of `from`, in the ring done last) */
    s16 mapOut, mapAlong, cellOut, cellAlong;
    u8 *map, *cell;
    u32 at, atOut, atAlong; /* x, y */
} Strip;
typedef struct {
    /* 0x00 */ s8 from, to;
    /* 0x02 */ s16 mapOut;
    /* 0x04 */ u32 atOut, atAlong;
    /* 0x0C */ s16 cellOut, cellAlong;
    /* 0x10 */ s8 mapAlong, unk11;
    /* 0x12 */ s16 map;
    /* 0x14 */ u32 at;
    /* 0x18 */ s16 cell, unk1A;
} StripStart;
SIZE(StripStart, 0x1C);
#define STRIPS 9
extern StripStart D_8005251C[STRIPS]; /* the camera's cell, four from beside it on, four from its corners on */
/* the planes around what is in sight (func_800521C0): how far in a place is, times 4096 (less than 0: out) */
enum { UNDER, LEFT, RIGHT, AHEAD, UPPER, SIDES };
typedef struct {
    s32 x, y, z, more;
} Side;
#define LOW(WORD) ((s16)(WORD))
#define HIGH(WORD) ((s32)(WORD) >> 16)
static inline void set_side(Side* side, s32 x, s32 y, s32 z, s32 more) {
    side->x = x;
    side->y = y;
    side->z = z;
    side->more = more << 12;
}
/* The planes in the colors' matrix are asked with a number of 16 bits, that stops at its ends: if it takes a larger
 * one, a place is always in, or always out. */
static inline void set_side_16(Side* side, s32 x, s32 y, s32 z, s32 more) {
    if (more > 0x7FFF || more < -0x7FFF) {
        x = y = z = 0;
    }
    set_side(side, x, y, z, more);
}
/* which of the nearest cells there are: a row of the map after the other */
static inline void map_cells(s16* map, s32 column, s32 row) {
    const s32 end = column + MAP, lastRow = row + MAP;
    for (; row != lastRow; row++) {
        const u16* offset = D_80099128 + row;
        s32 at = column;
        if (row >= 0 && *offset != 0) {
            const u8* cells = (const u8*)(offset + 1) + *offset; /* from, to, from, to, ..., 0 */
            for (; cells[0] != 0 && at != end; cells += 2) {
                const s32 from = cells[0] < end ? cells[0] : end;
                const s32 to = cells[1] < end ? cells[1] : end;
                for (; at < from; at++) {
                    *map++ = CELL_NONE;
                }
                for (; at < to; at++) {
                    *map++ = CELL_THERE;
                }
            }
        }
        for (; at != end; at++) {
            *map++ = CELL_NONE;
        }
    }
}
/* The runs of a cell in sight: from the lowest block that is below the screen's upper side, up to the first that is not
 * in sight. `in`: the sides at the cell's place, without its height. */
static inline u16* add_runs(u16* run, const Cell* cell, u32 number, s32 floor, const Side* sides, const s32* in) {
#define IN(SIDE, Z) (in[SIDE] + sides[SIDE].z * (Z))
#define PAST(Z) (IN(UNDER, Z) < 0 || IN(LEFT, Z) < 0 || IN(RIGHT, Z) < 0)
    const u32 colors = cell->colors, blocks = cell->blocks;
    const s32 top = CELL_TOP(colors) * 256 + 0x80;
    s32 z = CELL_BOTTOM(colors) * 256 + 0x80;
    const u32* block = WORDS(D_8009A998, blocks & 0x1FFFF);
    s32 aheadZ, level;
    if (z < floor) {
        if (floor >= top) {
            return run;
        }
        block += (u32)(floor - z) >> 8;
        z = floor;
    }
    for (;;) {
        if (PAST(z) || IN(AHEAD, z) < 0) {
            return run;
        }
        if (IN(UPPER, z) >= 0) {
            break;
        }
        z += 256;
        block++;
        if (z == top) {
            return run;
        }
    }
    if (blocks >> 17 & 0x7F) {
        D_8009A9A4[(blocks >> 17 & 0x7F) - 1] |= 0x4000;
    }
    run[0] = number;
    level = z - 0x80;
    z += 256;
    aheadZ = z;
    while (*block == 0) { /* (it goes on with the same place for AHEAD) */
        if (z == top || PAST(z)) {
            return run;
        }
        z += 256;
        block++;
        if (IN(AHEAD, aheadZ) < 0) {
            return run;
        }
        level += 0x100;
    }
    for (;;) {
        s32 there = 1;
        run += 2;
        while (z != top && !PAST(z)) {
            z += 256;
            block++;
            if (IN(AHEAD, aheadZ) < 0) {
                break;
            }
            aheadZ = z;
            there = *block;
            if (there == 0) {
                break;
            }
            level++;
        }
        run[-1] = level;
        if (there != 0 || z == top) {
            return run;
        }
        level = (RUN_ON >> 16) + 0x100;
        for (;;) {
            if (PAST(z)) {
                return run;
            }
            z += 256;
            block++;
            if (IN(AHEAD, aheadZ) < 0) {
                return run;
            }
            aheadZ = z;
            if (*block != 0) {
                break;
            }
            if (z == top) {
                return run;
            }
            level += 0x100;
        }
    }
}
/* Which blocks are in sight, the nearest cells first: from the camera's cell outwards, ring by ring. A cell is out of
 * sight if it is past one of the sides, or if those between it and the camera are: the one next to it in the ring
 * before, and one of that one's neighbors (the one before it there, or in this ring). */
static void find_blocks(u32* runs, Cell* cell, s32 x, s32 y, s32 floor) {
    u8* const map = (u8*)runs - 0x1F08;
    u32* const last = runs + 0x7FF;
    Strip* const strips = SCRATCH(0x1BC);
    const u32 origin = ((y & 0xFF00) << 16 | (x & 0xFF00)) - 0x40804080;
    u16* run = (u16*)runs;
    Side sides[SIDES];
    s32 in[SIDES];
    Strip* s;
    s32 i, ring;
    map_cells((s16*)map, (x >> 8 & 0xFF) - RINGS, (y >> 8 & 0xFF) - RINGS);
    set_side(&sides[UNDER], LOW(GTE_CGET(GTE_L11L12)), HIGH(GTE_CGET(GTE_L11L12)), LOW(GTE_CGET(GTE_L13L21)),
             GTE_CGET(GTE_RBK));
    set_side(&sides[LEFT], HIGH(GTE_CGET(GTE_L13L21)), LOW(GTE_CGET(GTE_L22L23)), HIGH(GTE_CGET(GTE_L22L23)),
             GTE_CGET(GTE_GBK));
    set_side(&sides[RIGHT], LOW(GTE_CGET(GTE_L31L32)), HIGH(GTE_CGET(GTE_L31L32)), LOW(GTE_CGET(GTE_L33)),
             GTE_CGET(GTE_BBK));
    set_side_16(&sides[AHEAD], LOW(GTE_CGET(GTE_LR1LR2)), HIGH(GTE_CGET(GTE_LR1LR2)), LOW(GTE_CGET(GTE_LR3LG1)),
                GTE_CGET(GTE_RFC));
    set_side_16(&sides[UPPER], HIGH(GTE_CGET(GTE_LR3LG1)), LOW(GTE_CGET(GTE_LG2LG3)), HIGH(GTE_CGET(GTE_LG2LG3)),
                GTE_CGET(GTE_GFC));
    floor = (s16)(floor | 0x80); /* (a block's middle is asked for) */
    for (i = 0; i < STRIPS; i++) {
        const StripStart* start = &D_8005251C[i];
        s = &strips[i];
        s->from = start->from;
        s->to = start->to;
        s->mapOut = start->mapOut;
        s->mapAlong = start->mapAlong;
        s->cellOut = start->cellOut;
        s->cellAlong = start->cellAlong;
        s->map = map + (RINGS * MAP + RINGS) * 2 + start->map;
        s->cell = (u8*)cell + start->cell;
        s->at = 0x40804080 + start->at;
        s->atOut = start->atOut;
        s->atAlong = start->atAlong;
    }
    for (ring = 1, s = strips;; ring++, s = strips + 1) {
        s32 left = 0; /* something is in sight in this ring */
        for (; s != strips + STRIPS; s++) {
            const s32 end = s->to, along = s->mapAlong;
            const u8* inner = s->map; /* in the ring before */
            u8* here = s->map + s->mapOut;
            u32 at = s->at + s->atOut;
            u8* c = s->cell + s->cellOut;
            s32 before = 0, innerBefore = 0; /* the cells before this one, in both */
            i = s->from;
            if (i < 0) {
                continue;
            }
            s->from = -1;
            if (i > 0) {
                before = *(s16*)here;
                innerBefore = *(s16*)(inner - along);
            }
            for (;; i++) {
                s32 nearer = innerBefore, px, py, seen; /* (< 0: those between it and the camera are out) */
                here += along;
                at += s->atAlong;
                c += s->cellAlong;
                if (i != ring) {
                    innerBefore = *(s16*)inner;
                    nearer = i == 0 ? innerBefore : (nearer | before) & innerBefore;
                }
                inner += along;
                px = LOW(at);
                py = HIGH(at);
#define SIDE_AT(SIDE) (in[SIDE] = sides[SIDE].x * px + sides[SIDE].y * py + sides[SIDE].more)
#define SIDE_IN(SIDE) (SIDE_AT(SIDE) + sides[SIDE].z * floor >= 0)
                seen = nearer >= 0 && SIDE_IN(UNDER) && SIDE_IN(LEFT) && SIDE_IN(RIGHT) && SIDE_IN(AHEAD);
                if (!seen) {
                    before = ring <= 2 ? CELL_NEAR : CELL_OUT; /* (next to the camera it hides nothing) */
                    *(s16*)here = before;
                }
                if (seen || ring <= 2) {
                    if (s->from < 0) {
                        s->from = i;
                        s->map = here;
                        s->at = at;
                        s->cell = c;
                        left = 1;
                    }
                    s->to = i + 1;
                }
                if (seen) {
                    before = 0;
                    if (*(s16*)here != CELL_NONE) {
                        const u32 number = origin + at;
                        SIDE_AT(UPPER);
                        run = add_runs(run, (Cell*)c, (number >> 8 | number >> 16) & 0xFFFF, floor, sides, in);
                    }
                }
                if (i == end) {
                    break;
                }
            }
        }
        if (ring == RINGS || !left) {
            break;
        }
    }
    *last = 0;
    *(u32*)run = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80052EB4);
#else
/* A block's word: where its faces are, and how they are turned. There, a word each: how many points and faces follow,
 * the points, the faces; and that again, if a block has more than 31 points. */
#define BLOCK_FACES(BLOCK) ((BLOCK) >> 11 & 0x3FFFF)
#define BLOCK_FLIP_Y 0x80000000
#define BLOCK_FLIP_X 0x40000000
#define BLOCK_TURN 0x20000000 /* x is y, and y x */
#define PART_THINGS(HEAD) ((s32)(HEAD) >= 0) /* or: this is a Thing's word, and the next one the address of the faces */
#define PART_POINTS(HEAD) ((HEAD) & 0x1F)
#define PART_MORE 0x20
#define PART_FACES(HEAD) (((HEAD) >> 6 & 0x3F) + 1)
/* a point: 3..10 and 11..18: x and y, 20..26: down from the top (/ 4) */
#define POINT_NUMBER(WORD) ((WORD) >> 27) /* (from 1 on; the corners have 1 to 8) */
#define POINT_COLOR(WORD) ((WORD) & 7)    /* the corner's */
#define POINT_WAVES 0x80000
/* A face: four points' numbers (the last one twice: three), and its FaceKind's (0: that is the next word). Without a
 * first point it is a picture that turns to the camera; the word after it is the point where that stands. */
#define FACE_POINT(FACE, SHIFT) ((FACE) >> (SHIFT) & 0x1F)
#define FACE_KIND(FACE) ((FACE) & 0xFFF)
#define FACE_PICTURE 0x4000000 /* (it always has this: the original stops with an address error if not) */
#define PICTURE_WIDTH(FACE) (((FACE) >> 20 & 0x1F) * 4 + 4) /* (half of it) */
#define PICTURE_HEIGHT(FACE) (((FACE) >> 12 & 0xFF) + 1)
typedef struct {
    u32 unk0;
    u32 what; /* 0..11: its texture (0: it is not drawn); 23: FACE_CUTS; 24..: the groups that light it (body.c) */
} FaceKind;
#define FACE_CUTS 0x800000     /* it is there, half there, or not; else it fades */
#define FACE_CELLS_GROUPS 0xFF /* the cell's */
extern FaceKind* D_8009A994;
/* a texture, for near ones and for far ones */
typedef struct {
    u32 page;     /* 0..3: the page; 4..5, 14: how it is mixed; 6..13: the palettes' row; 15..: what is added to uv */
    u32 uv01, uv23;
} Texture;
#define TEXTURE_BEFORE 0x80000000 /* (for pictures) the one before it instead: no texture has it */
extern Texture (*D_8009A990)[2];
extern u8 D_80080A9C[8];  /* the groups' brightness (body.c) */
extern u16 D_800824A4[];  /* a root's parts, by the square / 0x40000 */
extern s8 D_800826E4[];   /* waves: a sine, up to 16 */
extern s16 D_80080A24[];  /* 16384 / the square root, for 64 to 255 (what is before is something else's) */
#define NEAR_DEPTH 0x151C /* (the depths of two corners together) nearer: faces are divided until they are small, */
#define FAR_DEPTH 0x1000  /* farther: the smaller textures */
#define DEPTHS 1024

/* a point, in the scratchpad: the block's 31, and those between them */
typedef struct {
    /* 0x0 */ u32 screen; /* x, y */
    /* 0x4 */ u32 color;
    /* 0x8 */ u32 at;     /* x, y */
    /* 0xC */ s16 z;
    /* 0xE */ u16 uv;
} Point;
#define POINTS ((Point*)SCRATCH(0))
#define POINTS_BETWEEN (POINTS + 31)
#define POINTS_END (POINTS + 41)
/* seen from the camera, times 4096 */
typedef struct {
    s32 x, y, z;
} Turned;
typedef struct {
    u32 tag, color;
    u32 xy0;
    u16 uv0, clut;
    u32 xy1;
    u16 uv1, page;
    u32 xy2;
    u16 uv2, pad2;
    u32 xy3;
    u16 uv3, pad3;
} Flat4; /* (for three: without the last two) */
typedef struct {
    u32 tag, color0;
    u32 xy0;
    u16 uv0, clut;
    u32 color1, xy1;
    u16 uv1, page;
    u32 color2, xy2;
    u16 uv2, pad2;
    u32 color3, xy3;
    u16 uv3, pad3;
} Shaded4;
/* what a color's top byte makes of it (the colors have 0x2C: four points, one color) */
#define CODE_THREE 0xF8000000
#define CODE_SHADED 0x10000000
#define CODE_SHADED_THREE 0x08000000
#define CODE_MIXED 0x02000000
/* what drawing needs to know, and where it is */
typedef struct {
    u32* packet; /* where the next one goes, */
    u32* limit;  /* and none after it */
    u32 list;    /* the block's packets so far: the last one goes first */
    Turned zero, x, y, z; /* the place 0, 0, 0 and its axes */
    s32 eyeX, eyeY;
    s32 page;    /* the picture of the frame before */
    /* a block's: */
    u32 at;      /* its corner */
    s32 top;     /* its height */
    u32 color;   /* it has one, */
    s32 shaded;  /* or its corners have */
    s32 near;
    u32 palette;
    s32 mirrored; /* < 0: its faces are seen from the other side */
} Drawing;
/* where a place is */
static inline void turn(const Drawing* d, Turned* to, s32 x, s32 y, s32 z) {
    to->x = d->zero.x + d->x.x * x + d->y.x * y + d->z.x * z;
    to->y = d->zero.y + d->x.y * x + d->y.y * y + d->z.y * z;
    to->z = d->zero.z + d->x.z * x + d->y.z * y + d->z.z * z;
}
static inline u32 on_screen(s32 x, s32 y, s32 z) {
    return GTE_SCREEN(x >> 12, y >> 12, z >> 12);
}
/* a depth as the GTE has it */
static inline s32 depth_of(s32 z) {
    z >>= 12;
    return z < 0 ? 0 : z;
}
static inline void corners_on_screen(u32* screen, const Drawing* d, s32 x, s32 y, s32 z) {
    const s32 xx = d->x.x * 256, xy = d->x.y * 256, xz = d->x.z * 256;
    screen[0] = on_screen(x, y, z);
    screen[1] = on_screen(x + xx, y + xy, z + xz);
    x += d->y.x * 256;
    y += d->y.y * 256;
    z += d->y.z * 256;
    screen[2] = on_screen(x, y, z);
    screen[3] = on_screen(x + xx, y + xy, z + xz);
}
/* Things that stand in a block (doors, crates: func_80055148 puts them there) are drawn among its faces: their packets
 * are there already and are linked in. How many faces (* FACE) it is until the next one's turn. */
#define THING_AFTER(THING) ((THING) & 0x780) /* so many faces come before it (* FACE) */
#define FACE 0x80
#define NO_THING 0x20000000
typedef struct {
    u32 next;    /* 0..: THING_AFTER, 11..: where it is, / 4 */
    u32 packets; /* 0..11: the last one's distance from the first, 12..: where that is (both / 4) */
} Thing;
static inline s32 insert_things(u32* list, u32* things) {
    s32 faces;
    do {
        const Thing* thing = ADDR24((*things >> 11) * 4);
        const u32 first = (thing->packets >> 12) * 4;
        const u32 next = thing->next;
        u32* last = ADDR24(first + (thing->packets & 0xFFF) * 4);
        *last = (*last & 0xFF000000) | (*list & 0xFFFFFF);
        *list = first;
        faces = next != 0 ? (s32)(THING_AFTER(next) - THING_AFTER(*things) & 0x780) : NO_THING;
        *things = next;
    } while (faces == 0);
    return faces;
}
/* how a texture is mixed with what is behind it, for a packet's color and its page */
static inline u32 mixing(u32 texture, u32* page) {
    u32 code = texture & 0x4030;
    *page = texture & 0xF;
    if (code != 0) {
        const u32 mode = code & 0x30;
        code &= 0x4000;
        if (mode != 0) {
            *page |= (mode - 0x10) << 1;
            code |= 0x8000;
        }
        code <<= 10;
    }
    return code;
}
/* what the groups' brightness leaves of a face that is in them (from the top bit on): 0 (nothing) to 0x100 */
static inline s32 brightness(u32 groups) {
    s32 left = 0xFF, i;
    for (i = 7; i >= 0; i--, groups <<= 1) {
        if ((s32)groups < 0) {
            const s32 group = D_80080A9C[i];
            if (left == 0) {
                return 0;
            }
            left = group < left ? group : left;
        }
    }
    return (left + 1) & 0x1F0;
}
static void draw_divided(Drawing* d, Point* a, Point* b, Point* c, Point* e, const Texture* t, u32 color, u32 page,
                         s32 left);
static void draw_picture(Drawing* d, u32 face, u32 x, u32 y, s32 z, u32 color, const Texture* t);
/* 32 or more between them, in x or in y */
#define APART(A, B) (((A) - (B) + 0x00200020) & 0xFFC0FFC0)
static inline void draw_face(Drawing* d, u32 face, u32 what, u32 groups, const Texture* t) {
    Point* const a = POINTS - 1 + FACE_POINT(face, 27);
    Point* const b = POINTS - 1 + FACE_POINT(face, 22);
    Point* const c = POINTS - 1 + FACE_POINT(face, 17);
    Point* const e = POINTS - 1 + FACE_POINT(face, 12);
    const u32 xy0 = a->screen, xy1 = b->screen, xy2 = c->screen, xy3 = e->screen;
    const s32 area = (LOW(xy1) - LOW(xy0)) * (HIGH(xy2) - HIGH(xy0)) - (LOW(xy2) - LOW(xy0)) * (HIGH(xy1) - HIGH(xy0));
    u32 page, color, uv, uv01, uv23, clut;
    if ((area ^ d->mirrored) >= 0) {
        return;
    }
    color = mixing(t->page, &page) ^ d->color;
    if (what >> 24 != 0) {
        s32 left;
        if (what >> 24 != FACE_CELLS_GROUPS) {
            groups = what;
        }
        left = brightness(groups);
        if (left == 0) {
            return;
        }
        if (left < 0xFF) {
            if (!(what & FACE_CUTS)) {
                draw_divided(d, a, b, c, e, t, color, page, left);
                return;
            }
            if (left < 0x7F) {
                return;
            }
            if (left < 0xBF) {
                color |= CODE_MIXED;
            }
        }
    }
    ((Flat4*)d->packet)->xy0 = xy0; /* (all three ways) */
    if (d->near && (APART(xy0, xy1) || APART(xy1, xy3) || APART(xy1, xy2) || APART(xy2, xy3) || APART(xy2, xy0))) {
        draw_divided(d, a, b, c, e, t, color, page, 0);
        return;
    }
    uv = t->page >> 15;
    uv |= uv << 16;
    uv01 = t->uv01 + uv;
    uv23 = t->uv23 + uv;
    clut = (t->page & 0x3FC0) + d->palette;
    if (d->shaded && (a->color != b->color || a->color != c->color || a->color != e->color)) {
        Shaded4* q = (Shaded4*)d->packet;
        q->uv0 = uv01;
        q->clut = clut;
        q->color1 = b->color;
        q->xy1 = xy1;
        q->uv1 = uv01 >> 16;
        q->page = page;
        q->color2 = c->color;
        q->uv2 = uv23;
        q->xy2 = xy2;
        color ^= a->color;
        if (xy2 != xy3) {
            q->xy3 = xy3;
            q->uv3 = uv23 >> 16;
            q->color3 = e->color;
            q->color0 = color + CODE_SHADED;
            q->tag = TAG(12, d->list);
            d->packet = (u32*)(q + 1);
        } else {
            q->color0 = color + CODE_SHADED_THREE;
            q->tag = TAG(9, d->list);
            d->packet = &q->color3;
        }
        d->list = (u32)q;
    } else {
        Flat4* q = (Flat4*)d->packet;
        if (d->shaded) {
            color ^= a->color;
        }
        q->uv0 = uv01;
        q->clut = clut;
        q->xy1 = xy1;
        q->uv1 = uv01 >> 16;
        q->page = page;
        q->xy2 = xy2;
        q->uv2 = uv23;
        if (xy2 != xy3) {
            q->xy3 = xy3;
            q->uv3 = uv23 >> 16;
            q->color = color;
            q->tag = TAG(9, d->list);
            d->packet = (u32*)(q + 1);
        } else {
            q->color = color + CODE_THREE;
            q->tag = TAG(7, d->list);
            d->packet = &q->xy3;
        }
        d->list = (u32)q;
    }
}
/* a corner of the block, at its bottom and at its top */
static inline void set_corner(const Drawing* d, Point* p, u32 low, u32 high, u32 at) {
    p[0].screen = low;
    p[4].screen = high;
    if (d->near) {
        p[0].at = at;
        p[0].z = d->top - 256;
        p[4].at = at;
        p[4].z = d->top;
    }
}
/* The blocks of these runs, their packets from `packet` on: which is where they end. */
static u32* draw_blocks(u32* packet, u32* ot, s32 x, s32 y, s32 z, s32 page, const u32* runs, u32 waves, s32 time) {
    const u32* const world = (u32*)D_8009A998;
    const u32* const colors = D_8009A99C;
    const FaceKind* const kinds = D_8009A994;
    const Cell* const cells = D_8009A998 - WORLD_ROW(D_8009A998) * CELLS;
    const u32 origin = 0x40004000 - ((y & 0xFF00) << 16 | (x & 0xFF00));
    /* (the waves go over the ground, that way and that fast) */
    const s32 begin = (LOW(waves) * LOW(x & 0xFF00) + HIGH(waves) * LOW(y & 0xFF00)) >> 12;
    const s8* const wave = D_800826E4 + (begin + ((u32)time >> 12) & 0xFF);
    const s32 smallWaves = WORLD_LEVEL(D_8009A998) == 6;
    const u32 *block = NULL, *shades = NULL;
    u32 groups = 0, run;
    Drawing d;
    d.packet = packet;
    d.limit = (u32*)runs - 25;
    d.eyeX = ((s16*)SCRATCH(0x3E4))[0];
    d.eyeY = ((s16*)SCRATCH(0x3E4))[1];
    d.page = page;
    d.top = 0;
    d.x.x = LOW(GTE_CGET(GTE_R11R12));
    d.y.x = HIGH(GTE_CGET(GTE_R11R12));
    d.z.x = LOW(GTE_CGET(GTE_R13R21));
    d.x.y = HIGH(GTE_CGET(GTE_R13R21));
    d.y.y = LOW(GTE_CGET(GTE_R22R23));
    d.z.y = HIGH(GTE_CGET(GTE_R22R23));
    d.x.z = LOW(GTE_CGET(GTE_R31R32));
    d.y.z = HIGH(GTE_CGET(GTE_R31R32));
    d.z.z = GTE_CGET(GTE_R33);
    d.zero.x = GTE_CGET(GTE_TRX) << 12;
    d.zero.y = GTE_CGET(GTE_TRY) << 12;
    d.zero.z = GTE_CGET(GTE_TRZ) << 12;
    GTE_CSET(GTE_LB1LB2, waves);
    GTE_CSET(GTE_LB3, 0);
    while ((run = *runs++) != 0) {
        s32 count = RUN_BLOCKS(run);
        u32 low[4], high[4]; /* the corners on the screen: a block's lower ones, and the ones over them */
        u32 lowColors[4], highColors[4];
        Turned corner;
        if (!(run & RUN_ON)) {
            const u32 number = RUN_CELL(run);
            const Cell* cell = cells + number;
            const s32 level = RUN_LEVEL(run) - CELL_BOTTOM(cell->colors);
            d.at = ((number & 0xFF00) << 16 | (number & 0xFF) << 8) + origin;
            d.top = RUN_LEVEL(run) * 256;
            block = world + (cell->blocks & 0x1FFFF) + level;
            groups = cell->blocks;
            d.shaded = (cell->colors & CELL_COLORS) >= ONE_COLOR;
            if (d.shaded) {
                shades = world + (cell->colors & CELL_COLORS) - ONE_COLOR + level;
                d.color = 0;
            } else {
                d.color = colors[cell->colors & CELL_COLORS];
            }
        } else {
            d.top += RUN_LEVEL(run) * 256;
            block += RUN_LEVEL(run);
            shades += RUN_LEVEL(run);
        }
        if (d.shaded) {
            corner_colors(lowColors, *shades, colors);
        }
        turn(&d, &corner, LOW(d.at), HIGH(d.at), d.top);
        corners_on_screen(low, &d, corner.x, corner.y, corner.z);
        for (; count != 0; count--) {
            const u32 here = *block++;
            const s32 dx = LOW(d.at) - d.eyeX + 0x80;
            const s32 dy = HIGH(d.at) - d.eyeY + 0x80;
            const s32 dz = (s16)(d.top - z + 0x80);
            const u32 square = dx * dx + dy * dy + dz * dz;
            u32* entry = ot + DEPTHS - 1; /* its place in the drawing order */
            const Texture* textures = D_8009A990[0];
            const u32* next;
            u32 head, things = 0, flip = 0, add = 0;
            s32 shift = 2, untilThing = FACE << 23;
            s32 depth, i;
            Point* p;
            d.top += 256;
            corner.x += d.z.x * 256;
            corner.y += d.z.y * 256;
            corner.z += d.z.z * 256;
            corners_on_screen(high, &d, corner.x, corner.y, corner.z);
            if (d.shaded) {
                shades++;
                corner_colors(highColors, *shades, colors);
            }
            if (square >> 26 == 0) {
                const u32 root = D_800824A4[square >> 18];
                entry = ot + ((root & 0x3F) * square >> 18) + (root >> 6);
            }
            d.list = *entry;
            depth = depth_of(corner.z + d.x.z * 256) + depth_of(corner.z + d.y.z * 256);
            d.near = depth < NEAR_DEPTH;
            d.palette = 0x14;
            if (depth >= FAR_DEPTH) {
                textures++;
                d.palette = 0x15;
            }
            /* its corners, where its faces have them */
            d.mirrored = here ^ here << 1 ^ here << 2;
            i = 0;
            if (here & BLOCK_FLIP_X) {
                flip = 0x7F8;
                add = 0x3F8;
                i = 1;
            }
            if (here & BLOCK_FLIP_Y) {
                flip |= 0x7F800;
                add |= 0x3F800;
                i |= 2;
            }
            p = POINTS;
            if (here & BLOCK_TURN) {
                shift = 10;
            }
            {
                const s32 i1 = i ^ (here & BLOCK_TURN ? 2 : 1);
                set_corner(&d, p + i, low[0], high[0], d.at);
                set_corner(&d, p + i1, low[1], high[1], d.at + 0x100);
                set_corner(&d, p + (i1 ^ 3), low[2], high[2], d.at + 0x1000000);
                set_corner(&d, p + (i ^ 3), low[3], high[3], d.at + 0x1000100);
                if (d.shaded) {
                    p[i].color = lowColors[0];
                    p[i1].color = lowColors[1];
                    p[i1 ^ 3].color = lowColors[2];
                    p[i ^ 3].color = lowColors[3];
                    p[i + 4].color = lowColors[0] = highColors[0];
                    p[i1 + 4].color = lowColors[1] = highColors[1];
                    p[(i1 ^ 3) + 4].color = lowColors[2] = highColors[2];
                    p[(i ^ 3) + 4].color = lowColors[3] = highColors[3];
                }
            }
            for (i = 0; i < 4; i++) {
                low[i] = high[i];
            }
            if (here == 0) {
                continue;
            }
            next = world + BLOCK_FACES(here);
            head = *next++;
            if (PART_THINGS(head)) {
                things = head;
                untilThing = THING_AFTER(head);
                next = (u32*)*next;
                if (next == NULL || untilThing == 0) {
                    untilThing = insert_things(&d.list, &things);
                    if (next == NULL) {
                        *entry = d.list & 0xFFFFFF;
                        continue;
                    }
                    if (d.packet >= d.limit) { /* (only here: a face is not too much for what is left) */
                        return d.packet;
                    }
                }
                next = (u32*)((u32)next & 0x7FFFFFFF);
                head = *next++;
            }
            for (;;) {
                s32 n;
                for (n = PART_POINTS(head); n != 0; n--) {
                    const u32 word = (*next++ + add) ^ flip;
                    const u32 px = word >> shift & 0x1FE, py = word >> (12 - shift) & 0x1FE;
                    s32 dz = -(word >> 18 & 0x1FC);
                    p = POINTS - 1 + POINT_NUMBER(word);
                    p->at = d.at + (px | py << 16);
                    if (word & POINT_WAVES) {
                        s32 up = wave[(LOW(waves) * LOW(p->at) + HIGH(waves) * HIGH(p->at)) >> 12 & 0xFF];
                        dz += smallWaves ? up >> 2 : up;
                    }
                    p->z = d.top + dz;
                    p->screen = on_screen(corner.x + d.x.x * px + d.y.x * py + d.z.x * dz,
                                          corner.y + d.x.y * px + d.y.y * py + d.z.y * dz,
                                          corner.z + d.x.z * px + d.y.z * py + d.z.z * dz);
                    if (d.shaded) {
                        p->color = POINTS[POINT_COLOR(word)].color;
                    }
                }
                for (n = PART_FACES(head); n != 0; n--) {
                    const u32 face = *next++;
                    u32 what = FACE_KIND(face);
                    if (what == 0) {
                        what = *next++;
                    }
                    what = kinds[what].what;
                    if ((what & 0xFFF) != 0) {
                        const Texture* t = textures + (what & 0xFFF) * 2;
                        if (FACE_POINT(face, 27) != 0) {
                            draw_face(&d, face, what, groups, t);
                        } else {
                            const u32 word = (*next++ + add) ^ flip;
                            draw_picture(&d, face, LOW(d.at) + (word >> shift & 0x1FE),
                                         HIGH(d.at) + (word >> (12 - shift) & 0x1FE), d.top - (word >> 18),
                                         d.shaded ? POINTS[word & 3].color : d.color, t);
                        }
                    }
                    untilThing -= FACE;
                    if (untilThing <= 0) {
                        untilThing = insert_things(&d.list, &things);
                    }
                    if (d.packet >= d.limit) {
                        return d.packet; /* (no more room: this block is not drawn, nor what is behind it) */
                    }
                }
                if (!(head & PART_MORE)) {
                    break;
                }
                head = *next++;
            }
            *entry = d.list & 0xFFFFFF;
        }
    }
    return d.packet;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80053BD4);
#else
/* so far apart are two points on the screen, in x or in y (/ 4) */
static inline s32 distance_of(u32 a, u32 b) {
    s32 x = (s16)(a - b), y = HIGH(a) - HIGH(b);
    x = x < 0 ? -x : x;
    y = y < 0 ? -y : y;
    return (x > y ? x : y) >> 2;
}
/* which sides of the screen it is past */
static inline u32 past_sides(u32 xy) {
    const s32 x = LOW(xy), y = HIGH(xy);
    return (x < -160) | (x >= 160) << 1 | (y < -120) << 2 | (y >= 120) << 3;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80053D2C);
#else
/* The point in the middle of two, into `p`; 0: it is behind the camera. (`uvs`: a mask for its texture's place) */
static inline s32 between(const Drawing* d, Point* p, const Point* a, const Point* b, u32 uvs) {
    const u32 at = (a->at + b->at) >> 1 & ~0x8000;
    const u32 more = (*(u32*)&a->z + *(u32*)&b->z) >> 1 & (uvs << 16 | 0x7FFF);
    Turned to;
    if (d->shaded) {
        p->color = ((a->color + b->color) & 0x1FDFDFC) >> 1 | (b->color & 0xFF000000);
    }
    p->at = at;
    *(u32*)&p->z = more;
    turn(d, &to, LOW(at), HIGH(at), LOW(more));
    p->screen = on_screen(to.x, to.y, to.z);
    return depth_of(to.z);
}
/* polygons that fade: each comes with a piece of the last frame's picture, all of them after the block's other ones */
typedef struct {
    u32* last; /* the packet that was the first one */
    u32 list;
} Fading;
#define WINDOW 0xE2000000 /* (a command: the part of a texture that is repeated) */
/* So much of a polygon that is a packet already is `left` (/ 256): it gets darker and is added to a piece of the last
 * frame's picture, that gets darker the other way. */
static void fade_polygon(Drawing* d, Fading* f, u32* polygon, s32 left, u32 page, u32 color1, u32 color2, u32 color3) {
    Flat4* q;
    const u32 code = polygon[1] | CODE_MIXED;
    u32 color = code, xy0, xy1, xy2, xy3, window = 0x10, u = 0x120, v = 0x7800, behind = d->page, gray, *end;
    s32 i, x, y, four, count;
    if (polygon[1] & CODE_MIXED) {
        left >>= 1;
    }
    xy0 = polygon[2];
    if (code & CODE_SHADED) {
        count = polygon[0] >> 24 == 12 ? 6 : 3; /* (6: two colors too many, in what will be the next packet) */
        xy1 = polygon[5];
        xy2 = polygon[8];
        xy3 = count == 6 ? polygon[11] : xy2;
        ((u16*)polygon)[13] = page | 0x20;
    } else {
        count = 1;
        xy1 = polygon[4];
        xy2 = polygon[6];
        xy3 = polygon[0] >> 24 == 9 ? polygon[8] : xy2;
        ((u16*)polygon)[11] = page | 0x20;
    }
    four = xy2 != xy3;
    for (i = 0; i < count; i++) {
        polygon[1 + 3 * i] = (code & 0xFF000000) | ((color & 0xFF00FF) * left >> 8 & 0xFF00FF) |
                             ((color & 0xFF00) * left >> 8 & 0xFF00);
        color = color1;
        color1 = color2;
        color2 = color3;
    }
    /* the page that has its left side */
    x = LOW(xy0) < LOW(xy1) ? LOW(xy0) : LOW(xy1);
    x = LOW(xy2) < x ? LOW(xy2) : x;
    x = LOW(xy3) < x ? LOW(xy3) : x;
    x += 160;
    if (x >= 0) {
        window = 0;
        x &= 0x3C0;
        u = 160 - x;
        behind += x >> 6;
    }
    /* past the picture's upper or lower end */
    y = (xy0 + (120 << 16)) & 0xFF000000;
    if (y == 0) {
        y = (xy1 + (120 << 16)) & 0xFF000000;
    }
    if (y == 0) {
        y = (xy2 + (120 << 16)) & 0xFF000000;
    }
    if (y == 0) {
        y = (xy3 + (120 << 16)) & 0xFF000000;
    }
    if (y != 0) {
        window |= 0x200;
        v = 0xF800;
        if (y > 0) {
            window |= 0x80000;
        }
    }
    count = four ? 9 : 7;
    end = d->packet + count + 1;
    if (window != 0) {
        count += 2;
        end += 2;
        end[-1] = WINDOW;
        d->packet[1] = WINDOW | window;
    }
    d->packet[0] = TAG(count, f->list);
    if (f->list == 0) {
        f->last = d->packet;
    }
    f->list = (u32)d->packet;
    q = (Flat4*)(window != 0 ? d->packet + 1 : d->packet);
    d->packet = end;
    gray = ((left ^ 0xFF) + 0x1C) >> 1;
    gray |= gray << 8 | gray << 16;
#define UV_BEHIND(XY) ((((XY) + u) & 0xFF) | (((XY) >> 8) + v & 0xFF00))
    if (four) {
        q->xy3 = xy3;
        *(u32*)&q->uv3 = UV_BEHIND(xy3);
    }
    q->color = gray + (four ? 0x2C000000 : 0x24000000);
    q->xy0 = xy0;
    q->uv0 = UV_BEHIND(xy0);
    q->xy1 = xy1;
    q->uv1 = UV_BEHIND(xy1);
    q->page = behind;
    q->xy2 = xy2;
    q->uv2 = UV_BEHIND(xy2);
}
/* a polygon that is not done yet: its corners (a b, c e, as in a face; no e: three), how long its edges are */
typedef struct {
    Point *a, *b, *c, *e;
    s32 ab, be, ec, ca;
    s32 inside;  /* it is not past any side of the screen */
    Point* last; /* the points between that are in use */
} Piece;
#define PIECES 10
#define SWAP(TYPE, X, Y) \
    {                    \
        TYPE was = X;    \
        X = Y;           \
        Y = was;         \
    }
#define SMALL 8 /* (* 4) so long edges can be */
/* A large face near the camera is divided until its pieces are small (the GPU's textures are not in perspective); those
 * off the screen are left out. `left`: not 0 for one that fades (which can be small, or far: that is not divided). */
static void draw_divided(Drawing* d, Point* a, Point* b, Point* c, Point* e, const Texture* t, u32 color, u32 page,
                         s32 left) {
    const u32 clut = (t->page & 0x3FC0) + d->palette, uv = t->page >> 15 & 0xFFFF;
    Piece pieces[PIECES], *waiting = pieces, p;
    Fading fading;
    fading.list = 0;
    p.ab = distance_of(a->screen, b->screen);
    p.be = distance_of(b->screen, e->screen);
    p.ec = distance_of(e->screen, c->screen);
    p.ca = distance_of(c->screen, a->screen);
    a->uv = t->uv01;
    b->uv = t->uv01 >> 16;
    c->uv = t->uv23;
    if (c != e) {
        e->uv = t->uv23 >> 16;
    } else {
        e = NULL;
    }
    p.a = a;
    p.b = b;
    p.c = c;
    p.e = e;
    p.inside = 0;
    p.last = POINTS_BETWEEN - 1;
    for (;;) {
        s32 longest = p.ab > p.be ? p.ab : p.be;
        if (p.e == NULL) {
            longest = p.ca > longest ? p.ca : longest;
            if (d->near && longest > SMALL) {
                /* its longest edge gets a point in the middle: that makes four */
                Point* middle = p.last + 1;
                if (longest != p.ab) {
                    if (longest == p.be) {
                        SWAP(Point*, p.a, p.c);
                        SWAP(s32, p.ab, p.be);
                    } else {
                        SWAP(Point*, p.b, p.c);
                        SWAP(s32, p.ab, p.ca);
                    }
                }
                if (middle != POINTS_END && between(d, middle, p.a, p.b, 0x3F3F) != 0) {
                    p.last = middle;
                    p.e = p.b;
                    p.b = middle;
                    p.ec = p.be;
                    p.ab = distance_of(p.a->screen, middle->screen);
                    p.be = distance_of(p.e->screen, middle->screen);
                    continue;
                }
                goto next;
            }
        } else if (d->near) {
            s32 across;
            if (!p.inside) {
                const u32 pa = past_sides(p.a->screen), pb = past_sides(p.b->screen);
                const u32 pc = past_sides(p.c->screen), pe = past_sides(p.e->screen);
                if (pa & pb & pc & pe) {
                    goto next;
                }
                p.inside = (pa | pb | pc | pe) == 0;
            }
            longest = p.ec > longest ? p.ec : longest;
            longest = p.ca > longest ? p.ca : longest;
            across = distance_of(p.b->screen, p.c->screen);
            if (across > longest) {
                if (across > SMALL) {
                    /* the edge between its two halves: b e, middle c and b middle, a c */
                    Point* middle = p.last + 1;
                    if (middle == POINTS_END || between(d, middle, p.b, p.c, 0x7F7F) == 0) {
                        goto next;
                    }
                    p.last = middle;
                    waiting->a = p.b;
                    waiting->b = p.e;
                    waiting->c = middle;
                    waiting->e = p.c;
                    waiting->ab = p.be & 0xFF;
                    waiting->be = p.ec & 0xFF;
                    waiting->inside = p.inside;
                    waiting->last = middle;
                    p.e = p.c;
                    p.c = p.a;
                    p.a = p.b;
                    p.b = middle;
                    p.ec = p.ca;
                    p.ca = p.ab;
                    p.ab = distance_of(p.a->screen, middle->screen);
                    p.be = distance_of(p.e->screen, middle->screen);
                    waiting->ca = p.ab & 0xFF;
                    waiting->ec = p.be & 0xFF;
                    waiting++;
                    continue;
                }
            } else if (longest > SMALL) {
                /* its longest edge becomes a b, and gets a point in the middle: b e c and a middle, c b */
                Point* middle = p.last + 1;
                if (longest != p.ab) {
                    if (longest == p.be) {
                        SWAP(Point*, p.a, p.e);
                        SWAP(s32, p.ab, p.be);
                        SWAP(s32, p.ec, p.ca);
                    } else if (longest == p.ec) {
                        SWAP(Point*, p.a, p.e);
                        SWAP(Point*, p.b, p.c);
                        SWAP(s32, p.ab, p.ec);
                        SWAP(s32, p.be, p.ca);
                    } else {
                        SWAP(Point*, p.b, p.c);
                        SWAP(s32, p.ab, p.ca);
                        SWAP(s32, p.be, p.ec);
                    }
                }
                if (middle == POINTS_END || between(d, middle, p.a, p.b, 0x3F3F) == 0) {
                    goto next;
                }
                waiting->a = p.b;
                waiting->b = p.e;
                waiting->c = p.c;
                waiting->e = NULL;
                waiting->ab = p.be & 0xFF;
                waiting->be = p.ec & 0xFF;
                waiting->ca = across & 0xFF;
                waiting->inside = p.inside;
                waiting->last = p.last;
                waiting++;
                p.last = middle;
                p.e = p.b;
                p.b = middle;
                p.ec = across;
                p.ab = distance_of(p.a->screen, middle->screen);
                p.be = distance_of(p.e->screen, middle->screen);
                continue;
            }
        }
        /* it is small enough */
        if (d->packet < d->limit) {
            u32* polygon = d->packet;
            u32 color0 = color;
            s32 shaded = 0;
            e = p.e;
            if (d->shaded) {
                shaded = p.a->color != p.b->color || p.a->color != p.c->color || (e != NULL && p.a->color != e->color);
                color0 |= p.a->color;
            }
            if (shaded) {
                Shaded4* q = (Shaded4*)polygon;
                q->xy0 = p.a->screen;
                q->uv0 = p.a->uv + uv;
                q->clut = clut;
                q->color1 = p.b->color;
                q->xy1 = p.b->screen;
                q->uv1 = p.b->uv + uv;
                q->page = page;
                q->color2 = p.c->color;
                q->xy2 = p.c->screen;
                q->uv2 = p.c->uv + uv;
                if (e != NULL) {
                    q->color3 = e->color;
                    q->xy3 = e->screen;
                    q->uv3 = e->uv + uv;
                    q->color0 = color0 + CODE_SHADED;
                    q->tag = TAG(12, d->list);
                    d->packet = (u32*)(q + 1);
                } else {
                    q->color0 = color0 + CODE_SHADED_THREE;
                    q->tag = TAG(9, d->list);
                    d->packet = &q->color3;
                }
            } else {
                Flat4* q = (Flat4*)polygon;
                q->xy0 = p.a->screen;
                q->uv0 = p.a->uv + uv;
                q->clut = clut;
                q->xy1 = p.b->screen;
                q->uv1 = p.b->uv + uv;
                q->page = page;
                q->xy2 = p.c->screen;
                q->uv2 = p.c->uv + uv;
                if (e != NULL) {
                    q->xy3 = e->screen;
                    q->uv3 = e->uv + uv;
                    q->color = color0;
                    q->tag = TAG(9, d->list);
                    d->packet = (u32*)(q + 1);
                } else {
                    q->color = color0 + CODE_THREE;
                    q->tag = TAG(7, d->list);
                    d->packet = &q->xy3;
                }
            }
            d->list = (u32)polygon;
            if (left != 0) {
                fade_polygon(d, &fading, polygon, left, page, p.b->color, p.c->color, e != NULL ? e->color : 0);
            }
        }
    next:
        if (waiting == pieces) {
            break;
        }
        p = *--waiting;
    }
    if (fading.list != 0) {
        *fading.last = (*fading.last & 0xFF000000) | (d->list & 0xFFFFFF);
        d->list = fading.list;
    }
}
/* A picture that stands at x, y, z and turns to the camera (up and down it does not); below, it is a bit nearer. */
static void draw_picture(Drawing* d, u32 face, u32 x, u32 y, s32 z, u32 color, const Texture* t) {
    const u32 width = PICTURE_WIDTH(face), height = PICTURE_HEIGHT(face);
    s32 toX = (s16)(x - d->eyeX), toY = (s16)(y - d->eyeY); /* from the camera */
    const u32 square = toX * toX + toY * toY;
    const s32 zeros = GTE_ZEROS(square) >> 1;
    const s32 one = D_80080A24[square >> (12 - zeros & 31) >> (12 - zeros & 31)];
    u32 across, nearer, place, code, page, uv, uv01, uv23;
    u32 right, leftTop, rightTop, bottom;
    Flat4* q = (Flat4*)d->packet;
    Turned to;
    toX = one * (s16)(toX << (zeros - 2 & 31)) >> 12;
    toY = one * (s16)(toY << (zeros - 2 & 31)) >> 12;
    toX = (s32)width * toX >> 12;
    toY = (s32)width * toY >> 12;
    nearer = ((toX >> 2) - toX & 0x7FFF) | (toY >> 2) - toY << 16;
    across = (toY & 0x7FFF) | -toX << 16;
#define PLACE(XY) ((XY) & ~0x8000)
    place = x | y << 16;
    rightTop = PLACE(place + across);
    right = PLACE(rightTop + nearer);
    leftTop = PLACE((place | 0x8000) - across);
    bottom = PLACE(leftTop + nearer);
    if (t->page & TEXTURE_BEFORE) {
        t--;
    }
    uv = t->page >> 15;
    uv |= uv << 16;
    uv01 = t->uv01 + uv;
    uv23 = t->uv23 + uv;
    code = mixing(t->page, &page);
    turn(d, &to, LOW(right), HIGH(right), z);
    q->xy3 = on_screen(to.x, to.y, to.z);
    turn(d, &to, LOW(rightTop), HIGH(rightTop), z + height);
    q->xy1 = on_screen(to.x, to.y, to.z);
    turn(d, &to, LOW(leftTop), HIGH(leftTop), z + height);
    q->xy0 = on_screen(to.x, to.y, to.z);
    turn(d, &to, LOW(bottom), HIGH(bottom), z);
    q->xy2 = on_screen(to.x, to.y, to.z);
    q->uv0 = uv01;
    q->clut = (t->page & 0x3FC0) + d->palette;
    q->uv1 = uv01 >> 16;
    q->page = page;
    q->uv2 = uv23;
    q->uv3 = uv23 >> 16;
    q->color = code | color;
    q->tag = TAG(9, d->list);
    if ((s16)z != 0) {
        d->list = (u32)q;
        d->packet = (u32*)(q + 1);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_800545B4);
#else
/* a light (body.c) */
typedef struct {
    /* 0x0 */ u16 x, y;
    /* 0x4 */ s16 z, fades;
    /* 0x8 */ u16 color; /* 5 bits each */
    /* 0xA */ s16 bright;
} Light;
extern u8 D_800826A4[]; /* how much of a light is left, by the distance's square / 4096 (64: nothing) */
#define LITS 250
#define AROUND 5 /* so many cells each way get its light, */
#define LEVELS 4 /* and so many levels of their corners */
typedef struct {
    u32* levels; /* its new colors, from the first level on that the light reaches; NULL: there is none */
    s8 from, to;
} LitCell;
/* a corner's color with some of the light's */
static inline u32 lit_color(u32 color, s32 r, s32 g, s32 b, s32 left) {
    r = ((color << 4 & 0xFF0) + (r * left >> 12)) >> 4;
    g = ((color >> 4 & 0xFF0) + (g * left >> 12)) >> 4;
    b = ((color >> 12 & 0xFF0) + (b * left >> 12)) >> 4;
    r = r > 0xFF ? 0xFF : r;
    g = g > 0xFF ? 0xFF : g;
    b = b > 0xFF ? 0xFF : b;
    return (color & 0xFF000000) | (b & 0xFE) << 16 | (g & 0xFE) << 8 | (r & 0xFE);
}
void func_80054B78(Lit* from, Lit* end);
/* The lights shine on the cells around them. Such a cell gets colors of its own for its corners. `lit` has `bytes` of
 * room: first for what the cells' words were (func_80054B78 puts them back; it returns their end), then for the
 * colors. A light for which there is no room is left out, and those after it. */
Lit* func_800545B4(Light* light, Light* end, Lit* lit, s32 bytes) {
    u32(*const corners)[AROUND + 1][AROUND + 1] = SCRATCH(0);
    LitCell* const around = SCRATCH(0x240);
    Lit* const litEnd = lit + LITS;
    u32* next = (u32*)litEnd; /* where colors go */
    u32* const colors = D_8009A99C;
    Lit* first;
    bytes -= LITS * sizeof(Lit);
    for (; light != end; light++) {
        const s32 level = (u32)light->z >> 8; /* (below 0 it is far above all of them) */
        const s32 low = level - 1, high = level + 2;
        s32 firstRow = (light->y >> 8) - 2, firstColumn = (light->x >> 8) - 2;
        u16* row = D_80099128 + firstRow;
        Cell* cell = D_8009A998 + (firstRow - WORLD_ROW(D_8009A998)) * CELLS + firstColumn;
        LitCell* c = around;
        s32 r, g, b, x, y, z, i;
        first = lit;
        for (i = 0; i < LEVELS * (AROUND + 1) * (AROUND + 1); i++) {
            ((u32*)corners)[i] = 0;
        }
        for (y = 0; y < AROUND; y++, row++, cell += CELLS - AROUND) {
            static const u8 none = 0;
            const u8* run = *row != 0 ? (u8*)(row + 1) + *row : &none; /* the cells there are: from, to */
            for (x = 0; x < AROUND; x++, cell++, c++) {
                u32 was, new;
                s32 bottom, top;
                c->levels = NULL;
                while (run[0] != 0 && firstColumn + x >= run[1]) {
                    run += 2;
                }
                if (run[0] == 0 || firstColumn + x < run[0]) {
                    continue;
                }
                if (lit == litEnd) {
                    goto full;
                }
                lit->at = &cell->colors;
                was = cell->colors;
                bottom = CELL_BOTTOM(was);
                top = CELL_TOP(was);
                if (bottom > high || top < low) {
                    continue;
                }
                lit->was = was;
                lit++;
                new = (was & ~CELL_COLORS) + ONE_COLOR + (u32)(next - (u32*)D_8009A998);
                c->to = top >= high ? LEVELS - 1 : top - low;
                if ((was & CELL_COLORS) < ONE_COLOR) {
                    u32 color = colors[was & CELL_COLORS];
                    s32 levels = top - bottom;
                    bytes -= 24;
                    if (bytes < 0) {
                        goto full;
                    }
                    cell->colors = new + 4;
                    next[0] = next[1] = next[2] = next[3] = color;
                    bytes -= levels * 4;
                    if (bytes < 0) {
                        goto full;
                    }
                    for (i = 0; i <= levels / 2; i++) {
                        next[4 + 2 * i] = next[5 + 2 * i] = LIT(next);
                    }
                    next += 4;
                    c->from = bottom > low ? bottom - low : 0;
                    c->levels = next + (bottom > low ? 0 : low - bottom);
                    for (z = c->from; z <= c->to; z++) {
                        corners[z][y][x] = corners[z][y][x + 1] = color;
                        corners[z][y + 1][x] = corners[z][y + 1][x + 1] = color;
                    }
                    next += levels + 1;
                    bytes += 4;
                } else {
                    u32* old = (u32*)D_8009A998 + (was & CELL_COLORS) - ONE_COLOR;
                    cell->colors = new;
                    bytes -= (top - bottom + 1) * 4;
                    if (bytes < 0) {
                        goto full;
                    }
                    for (z = bottom - low; z < 0; z++) {
                        *next++ = *old++;
                    }
                    c->from = z;
                    c->levels = next;
                    for (; z <= c->to; z++, next++) { /* (below: these come after the light is on them) */
                        u32 four[4];
                        corner_colors(four, *old++, colors);
                        if (corners[z][y][x] == 0) {
                            corners[z][y][x] = four[0];
                        }
                        if (corners[z][y][x + 1] == 0) {
                            corners[z][y][x + 1] = four[1];
                        }
                        if (corners[z][y + 1][x] == 0) {
                            corners[z][y + 1][x] = four[2];
                        }
                        corners[z][y + 1][x + 1] = four[3];
                    }
                    for (z = top - high; z > 0; z--) {
                        *next++ = *old++;
                    }
                }
            }
        }
        /* the corners it reaches */
        r = (light->color & 0x1F) * 128 * light->bright >> 12;
        g = (light->color >> 5 & 0x1F) * 128 * light->bright >> 12;
        b = (light->color >> 10 & 0x1F) * 128 * light->bright >> 12;
        for (y = 1; y < AROUND; y++) {
            for (x = 1; x < AROUND; x++) {
                for (z = 0; z < LEVELS; z++) {
                    u32* corner = &corners[z][y][x];
                    if (*corner != 0) {
                        s32 dx = (x - 1) * 256 - 0x101 - (light->x & 0xFF);
                        s32 dy = (y - 1) * 256 - 0x101 - (light->y & 0xFF);
                        s32 dz = z * 256 - 0x101 - (light->z & 0xFF);
                        s32 distance = (dx * dx >> 12) + (dy * dy >> 12) + (dz * dz >> 12);
                        if (distance < 64) {
                            *corner = lit_color(*corner, r, g, b, D_800826A4[distance] << 5);
                        }
                    }
                }
            }
        }
        for (c = around, y = 0; y < AROUND; y++) {
            for (x = 0; x < AROUND; x++, c++) {
                u32* level = c->levels;
                if (level == NULL) {
                    continue;
                }
                for (z = c->from; z <= c->to; z++) {
                    *level++ = LIT(next);
                    bytes -= 16;
                    if (bytes < 0) {
                        goto full;
                    }
                    next[0] = corners[z][y][x];
                    next[1] = corners[z][y][x + 1];
                    next[2] = corners[z][y + 1][x];
                    next[3] = corners[z][y + 1][x + 1];
                    next += 4;
                }
            }
        }
    }
    return lit;
full:
    func_80054B78(first, lit);
    return first;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80054B78);
#else
/* the cells' colors as they were before the lights (func_800545B4 has noted them there) */
void func_80054B78(Lit* from, Lit* end) {
    while (end != from) {
        end--;
        *end->at = end->was;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80054C04);
#else
/* The world's colors that change with time (they glow, blink..): `time` goes on by so much. */
typedef struct {
    u32 what;  /* 0..14: the light's color; 15..22: its number (func_80054CF4); 23..30: how fast; top bit: it is on */
    u32 light; /* 0..10: how far it is (from 0x400 on it gets darker); 11..: the color without it; the top bit: up to
                * 0x400 it is off (30, 31: so much faster) */
} Glow;
#define GLOWS(COLORS) ((Glow*)((COLORS) + 0x81))
extern u8 D_80082424[]; /* a quarter of a sine's wave, up to 128 */
void func_80054C04(s32 time) {
    u32* color = D_8009A99C;
    s32 bytes = color[0x80];
    Glow* g = GLOWS(color);
    Glow* end = (Glow*)((u8*)g + bytes);
    GTE_SET(GTE_RGBC, color[0]);
    for (; bytes != 0 && g != end; g++) {
        s32 speed = (g->what >> 23) & 0xFF;
        u32 c;
        color++;
        GTE_SET(GTE_IR0, 0x1000);
        GTE_SET(GTE_IRGB, g->light >> 11);
        GTE_GPF();
        if ((s32)g->what < 0) {
            u32 at = (((u32)(speed * time) >> 12) + (g->light & 0x7FF)) & 0x7FF;
            s32 bright;
            if (at & 0x400) {
                bright = (at >> 3) ^ 0xFF;
            } else if ((s32)g->light < 0) {
                at = (at + ((g->light >> 26) & 0x30)) & 0x7FF;
                bright = 0;
            } else {
                bright = at >> 3;
            }
            g->light = (g->light & ~0x7FF) | at;
            GTE_SET(GTE_IRGB, g->what);
            GTE_SET(GTE_IR0, D_80082424[bright] << 5);
            GTE_GPL();
            c = GTE_GET(GTE_RGB2) & 0xFFFEFEFE;
        } else {
            c = speed != 0 ? GTE_GET(GTE_RGB2) : GTE_GET(GTE_RGBC);
        }
        *color = c;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80054CF4);
#else
/* the colors with that number glow, or do not */
void func_80054CF4(s32 number, s32 on) {
    s32 bytes = D_8009A99C[0x80];
    Glow* g = GLOWS(D_8009A99C);
    Glow* end = (Glow*)((u8*)g + bytes);
    for (; bytes != 0 && g != end; g++) {
        if (((g->what >> 15) & 0xFF) == number) {
            g->what = (g->what & 0x7FFFFFFF) | on << 31;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80054D44);
#else
/* What changes in a world, packed into bits for a saved game (func_80054E7C has them back). Of D_8009A9A4's words those
 * that are more than 15 bits: is one of these bits set? Then the upper 4 of them, and the other 11 or (if 0x3000 is
 * not set) only whether they are 0. Of the glowing colors: whether they are on, and how far. */
typedef struct {
    u32* to;
    u32 word;
    s32 room; /* so many bits of it are free */
} Packer;
static void pack(Packer* p, u32 value, s32 bits);
u32* func_80054D44(void* to) {
    u32* mark = D_8009A9A4;
    s32 bytes = D_8009A99C[0x80];
    Glow* g = GLOWS(D_8009A99C);
    Glow* end = (Glow*)((u8*)g + bytes);
    Packer p;
    p.to = (u32*)(((u32)to + 3) & ~3);
    p.word = 0;
    p.room = 32;
    for (; *mark != 0; mark++) {
        u32 state = *mark & 0x7FFF;
        if (*mark >> 15 == 0) {
            continue;
        }
        if (state == 0) {
            pack(&p, 0, 1);
            continue;
        }
        pack(&p, 1, 1);
        pack(&p, state >> 11, 4);
        if (state & 0x3000) {
            pack(&p, state & 0x7FF, 11);
        } else {
            pack(&p, (state & 0x7FF) == 0, 1);
        }
    }
    for (; bytes != 0 && g != end; g++) {
        pack(&p, (g->what >> 31) << 11 | (g->light & 0x7FF), 12);
    }
    if (p.room != 32) {
        *p.to++ = p.word << p.room;
    }
    return p.to;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80054E20);
#else
/* (one bit: in `pack`) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80054E40);
#else
static void pack(Packer* p, u32 value, s32 bits) {
    p->room -= bits;
    if (p->room >= 0) {
        p->word = p->word << bits | value;
    } else {
        *p->to++ = p->word << (p->room + bits) | value >> -p->room;
        p->word = value;
        p->room += 32;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80054E7C);
#else
#define WORLD_CELL(X, Y) (D_8009A998[((Y) - WORLD_ROW(D_8009A998)) * 256 + (X)])
extern s32 D_80057C94; /* the floor mirrors: what is over it is so far away */
#define MIRROR_FLOOR 0x4000
#define MIRROR_ROWS 0x46
#define MIRROR_UP 0xA00
/* a block's word: */
#define BLOCK_LINK 0x1FFFF800 /* where its faces are; or, */
#define BLOCK_MOVERS 0x100    /* if something that moves is in it now, a MoversIn */
typedef struct {
    /* 0x0 */ u32 first;  /* the first Thing, as Thing.next has it */
    /* 0x4 */ u32* faces; /* the block's own (NULL: it has none) */
    /* 0x8 */ u32 block;  /* 0..16: which word in the world it is; 17..: so many words before this is the next one */
} MoversIn;
/* What moves: a door, a lift, a wheel. D_8009A9A4 has a word for each, its number in the world's words over its state.
 * It has some words in front of its head. */
typedef struct {
    /* 0x00 */ u32 faces;  /* of the world, that are not there while it moves (func_800552E4 reads from here back) */
    /* 0x04 */ s16 box[6]; /* where it can be: x, x, y, y, z, z */
    /* 0x10 */ u16 pieces; /* how many bytes from the head they are */
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 spawn; /* the number of who is seen when it is (KEY_SHOWS) */
    /* 0x14 */ u32 head; /* 31..21: how many frames it moves; 20..11: so many words before the head are the faces that
                          * are not there when it has moved (0: none); 10..0: what is then (AT_END_) */
    /* 0x18 */ u32 colors[1];
} Mover;
AT(Mover, head, 0x14);
#define THE_MOVER(STATE) ((Mover*)WORDS(D_8009A998, ((STATE) >> 15) - 5))
#define MOVER_FRAMES(M) ((s32)((M)->head >> 21))
#define MOVER_END(M) ((M)->head >> 11 & 0x3FF)
#define MOVER_FRAME 0x7FF  /* where it is; MOVER_BACK and all of these: that is over, it is the world's again */
#define MOVER_BACK 0x800   /* it moves back; or it has moved, and stays */
#define MOVER_RUNS 0x1000
#define MOVER_WAITS 0x2000 /* it waits at the end: the frames go on from its length up to AT_END; with MOVER_RUNS: it
                            * has, and moves back */
#define MOVER_CALLED 0x4000 /* somebody has set it going; or it is in sight (what draws the world says so) */
/* A mover's piece: this word, its sound's place (12 bytes, PIECE_SOUNDS), its corners, a u16: how many bytes from there
 * to the next piece, its keys, its faces. Behind it are the pieces that hang on it. */
#define PIECE_MORE 1        /* there are more corners and faces */
#define PIECE_SOUNDS 2
#define PIECE_TURNS 4       /* smoothly from one key to the next */
#define PIECE_CORNERS 0x1F8 /* their bytes */
#define PIECE_HIDES 0x200   /* faces that are not to be seen now: some, */
#define PIECE_HIDES_2 0x400 /* the others */
#define PIECE_SHOWN 0x1000  /* (KEY_SHOWS has been) */
#define PIECE_SOUND 0x2000  /* its sound is to be heard */
#define PIECE_PLACE 0x40000 /* before the keys is a place (z, x, y) for those that have none */
#define PIECE_KEYS(PIECE) ((PIECE) >> 18 & 0x1FE) /* how many bytes are between its corners and its faces */
#define PIECE_CHILDREN(PIECE) ((PIECE) >> 27)
/* A key: a u16, then numbers (s16): */
#define KEY_FRAMES(KEY) ((s32)((KEY) >> 9)) /* how long it is */
#define KEY_X 0x100                         /* its place, and how it is turned; none: 0 (KEY_X to _Z: as PIECE_PLACE) */
#define KEY_Y 0x80
#define KEY_Z 0x40
#define KEY_A 0x20
#define KEY_B 0x10
#define KEY_C 1
#define KEY_BYTES 0xE /* so many are all of them; there can be one more: */
#define KEY_SOUND 1   /* what happens now */
#define KEY_SILENCE 2
#define KEY_FACES_2 4
#define KEY_HIDES_2 8
#define KEY_HIDES 0x10
#define KEY_FACES 0x20
#define KEY_SHOWS 0x40 /* somebody (Mover.spawn) is to be seen */
static inline u32 key_faces(u32 piece, s32 what) {
    if (what & (KEY_FACES_2 | KEY_HIDES_2)) {
        piece = what & KEY_FACES_2 ? piece & ~PIECE_HIDES_2 : piece | PIECE_HIDES_2;
    }
    if (what & (KEY_FACES | KEY_HIDES)) {
        piece = what & KEY_FACES ? piece & ~PIECE_HIDES : piece | PIECE_HIDES;
    }
    return piece;
}
/* a piece, and those that hang on it, after so many frames: what their keys have done; the one behind them */
static u32* piece_later(u32* piece, s32 frame) {
    u32 flags = *piece;
    u8* keys = (u8*)(piece + 1) + (flags & PIECE_SOUNDS ? 12 : 0) + (flags & PIECE_CORNERS);
    u16* next = (u16*)(keys + 2) + (flags & PIECE_PLACE ? 3 : 0);
    s32 left = frame, i;
    do {
        u32 key = *next++;
        u16* what = next;
        u32 bits = key & (KEY_X | KEY_Y | KEY_Z | KEY_A | KEY_B | KEY_C);
        next = (u16*)((u8*)next + (key & KEY_BYTES));
        for (; bits != 0; bits &= bits - 1) {
            what++;
        }
        if (what != next) {
            flags = key_faces(flags, *what);
            if (*what & KEY_SHOWS) {
                flags |= PIECE_SHOWN;
            }
            flags = *what & KEY_SOUND ? flags | PIECE_SOUND : flags & ~PIECE_SOUND;
        }
        left -= KEY_FRAMES(key);
    } while (left >= 0);
    *piece = flags;
    piece = (u32*)(keys + *(u16*)keys);
    for (i = PIECE_CHILDREN(flags); i > 0; i--) {
        piece = piece_later(piece, frame);
    }
    return piece;
}
/* what is packed in words, the top bits first */
typedef struct {
    u32* at;
    u32 word, next;
    s32 left; /* bits of `word` */
} Packed;
static u32 func_800550EC(Packed* from, s32 bits);
static u32 func_80055124(Packed* from);
static void func_800552E4(u32* list);
/* What has become of the level's movers and colors, from a saved game (func_80054D44 has packed it). */
void func_80054E7C(void* data) {
    Packed from;
    u32* movers = D_8009A9A4;
    u32 state;
    from.at = (u32*)(((u32)data + 3) & ~3);
    from.next = *from.at;
    from.word = 0;
    from.left = 0;
    while ((state = *movers++) != 0) {
        Mover* m = THE_MOVER(state);
        u32 how;
        s32 frame;
        if (state >> 15 == 0 || !func_80055124(&from)) {
            continue;
        }
        how = func_800550EC(&from, 4) << 11;
        if (how & (MOVER_RUNS | MOVER_WAITS)) {
            frame = func_800550EC(&from, 11);
        } else {
            frame = func_80055124(&from) ? 0 : MOVER_FRAMES(m);
        }
        state |= how | frame;
        movers[-1] = state;
        if (frame == 0) {
            continue;
        }
        func_800552E4(&m->faces);
        if (!(how & (MOVER_RUNS | MOVER_WAITS)) && !(state & MOVER_BACK) && MOVER_END(m) != 0) {
            func_800552E4(&m->head - MOVER_END(m));
        }
        frame = state & MOVER_FRAME;
        if (frame > MOVER_FRAMES(m)) {
            frame = MOVER_FRAMES(m);
        }
        piece_later((u32*)((u8*)&m->head + m->pieces), frame);
    }
    {
        Glow* g = GLOWS(D_8009A99C);
        Glow* end = (Glow*)((u8*)g + D_8009A99C[0x80]);
        for (; g != end; g++) {
            u32 how = func_800550EC(&from, 12);
            g->what = (g->what & 0x7FFFFFFF) | how >> 11 << 31;
            g->light = (g->light & ~0x7FF) | (how & 0x7FF);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_800550EC);
#else
static u32 func_800550EC(Packed* from, s32 bits) {
    u32 got = from->word >> (32 - bits);
    from->left -= bits;
    if (from->left >= 0) {
        from->word <<= bits;
    } else { /* (some of the next word) */
        got |= from->next >> (32 + from->left);
        from->word = from->next << -from->left;
        from->next = *++from->at;
        from->left += 32;
    }
    return got;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80055124);
#else
static u32 func_80055124(Packed* from) {
    u32 got;
    if (from->left == 0) {
        from->word = from->next;
        from->next = *++from->at;
        from->left = 32;
    }
    from->left--;
    got = from->word >> 31;
    from->word <<= 1;
    return got;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80055148);
#else
/* ---- The movers ---- */
/* What the drawing of the movers has in the scratchpad: corners, how its pieces are placed, and this: */
typedef struct {
    /* 0x0 */ s16 x, y, z;
    /* 0x6 */ u8 u, v;
    /* 0x8 */ u32 color; /* 31..24: where it is on the screen (OUTSIDE_) */
    /* 0xC */ u32 xy;    /* on the screen */
} Corner; /* size = 0x10 */
SIZE(Corner, 0x10);
#define CORNERS ((Corner*)SCRATCH(0))
#define MOST_CORNERS 32 /* of a piece at a time (it could have 63; those in the game have not more: the rest is left
                         * out) */
/* where a face is cut come new ones, two for each cut */
#define NEW_CORNER 0x25
#define NEW_CORNERS 12
/* ON PURPOSE NOT AS THE ORIGINAL: there is room for twelve of them, but if each of the seven cuts is of a part that the
 * one before has made, the last two are over ORDER and PARTS there. The face's first part is drawn with a color's bytes
 * as its corners' numbers then: a wrong face, in a wrong block, or in what is no block. (None of the levels' movers
 * does that, not even when they are put anywhere.) Here the last two are where nobody has anything. */
#define LAST_CORNERS MOST_CORNERS
#define OUTSIDE_RIGHT 1
#define OUTSIDE_LEFT 2
#define OUTSIDE_DOWN 4
#define OUTSIDE_UP 8
#define OUTSIDE_BEHIND 0x10
#define OUTSIDE_DEEP 0x20 /* lower than one sees here */
/* where a piece is. What it hangs on is behind it; the first ones hang on one that stands in the world's middle */
typedef struct {
    /* 0x00 */ s16 x, y, z;
    /* 0x06 */ s8 children; /* so many are still to come */
    /* 0x07 */ s8 unk7;
    /* 0x08 */ s16 m[3][3]; /* as it is turned; the first four 0: it is not */
    /* 0x1A */ s16 pad;
} Pose; /* size = 0x1C */
SIZE(Pose, 0x1C);
#define NO_POSE ((Pose*)SCRATCH(0x3D0))
#define IS_TURNED(POSE) ((((u32*)(POSE)->m)[0] | ((u32*)(POSE)->m)[1]) != 0)
/* a face, or a part of it: it is cut where a cell ends */
typedef struct {
    /* 0x0 */ s8 corners[10]; /* their numbers; -1: the end */
    /* 0xA */ u8 made;        /* and when the part that was cut off is done: the next new corner's number, */
    /* 0xB */ u8 axis;        /* and what it has been cut along: 4: z, 2: y, 0: x (all before that is done) */
} Part; /* size = 0xC */
SIZE(Part, 0xC);
#define PARTS ((Part*)SCRATCH(0x318))
#define CUTS 7
#define MOST_IN_PART 9 /* (corners: with one more, and one cut more, the original forgets where the list ends. It is not cut
                        * at all here then, though most cuts would do no harm; no part in the levels gets there) */
#define ORDER ((u8*)SCRATCH(0x310)) /* for each part: after how many of its block's faces it is drawn (face_order) */
/* The movers' faces, for who looks for what is near (func_8005F880): a list of the movers that are drawn, with their
 * faces */
typedef struct FaceOfMover {
    /* 0x00 */ struct FaceOfMover* next;
    /* 0x04 */ FaceKind* kind;
    /* 0x08 */ u8* more; /* what comes after it in the piece */
    /* 0x0C */ struct {
        u32 xy, z;
    } corners[4]; /* (SVec) */
} FaceOfMover; /* size = 0x2C */
typedef struct FacesOfMover {
    /* 0x0 */ struct FacesOfMover* next;
    /* 0x4 */ s32 box[3]; /* (Mover.box) */
} FacesOfMover; /* size = 0x10; its first FaceOfMover comes after it */
/* The packets of a face's part are a Thing in its block. It, too, is put in front of `top`. */
#define THING_AT(WORD) ((Thing*)ADDR24((WORD) >> 11 << 2))
typedef struct {
    /* 0x3E0 */ MoversIn* in;      /* the last one */
    /* 0x3E4 */ FaceOfMover* face; /* the mover's last one */
    /* 0x3E8 */ u32 page;          /* the face's Texture.page */
    /* 0x3EC */ u32* mover;        /* its head */
    /* 0x3F0 */ Texture (*textures)[2];
    /* 0x3F4 */ FaceKind* kinds;
    /* 0x3F8 */ s16 bottom, frame;
    /* 0x3FC */ u32* packets;
} MoverWork; /* size = 0x20 */
SIZE(MoverWork, 0x20);
#define WORK ((MoverWork*)SCRATCH(0x3E0))
#define PACKETS_BEFORE (*(u32**)SCRATCH(0x240)) /* a mover */
#define LAST_FACES (*(FacesOfMover***)SCRATCH(0x248))
extern s16 D_800828E4[1024][2]; /* sine and cosine, of 1024 angles */
void func_8002DF5C(s32 sound, s16* owner, s16* at);
void func_8002E3C8(s32 voice);
/* One of the movers after so many frames: is it to be drawn? `frame`: as it is then. */
enum { MOVER_STANDS, MOVER_SEEN, MOVER_HEARD /* it runs all the time, but nobody has seen it: its sounds only */ };
#define AT_END(HEAD) ((HEAD) & 0x7FF) /* what a mover does when it has moved: */
#define AT_END_AGAIN 0  /* it moves all the time; */
#define AT_END_STAYS 1  /* it is the world's as soon as nobody sees it (if the world has nothing for it, it is gone); */
#define AT_END_GONE 2   /* it is not drawn any more; */
#define AT_END_CALLED 3 /* as 1, and moves back when somebody calls it; */
/* more: it moves back so many frames after it began to move (or when it has, if that is later), and is where it was */
static inline s32 move_mover(u32* mover, Mover* m, s32 frames, s32* frame) {
    u32 state = *mover;
    u32 called = state & MOVER_CALLED;
    s32 length = MOVER_FRAMES(m);
    s32 end = AT_END(m->head);
    s32 now = state & MOVER_FRAME;
    switch (state & (MOVER_RUNS | MOVER_WAITS)) {
    case 0:
        if (!called) {
            if (now != MOVER_FRAME) {
                *frame = now;
                return MOVER_SEEN;
            }
            /* it has moved, and is out of sight: from now on it is the world's */
            func_800552E4(&m->head - MOVER_END(m));
            *mover = (state ^ (MOVER_FRAME | MOVER_BACK)) | length;
            return MOVER_STANDS;
        }
        if (now == 0) {
            func_800552E4(&m->faces);
        } else {
            state = (state ^ now) | length;
            if (end != AT_END_CALLED) {
                state ^= MOVER_CALLED;
                *mover = state;
                *frame = state & MOVER_FRAME;
                return state & MOVER_BACK ? MOVER_SEEN : MOVER_STANDS;
            }
            if (!(state & MOVER_BACK)) {
                state |= MOVER_BACK;
                if (MOVER_END(m) != 0) {
                    func_800552E4(&m->head - MOVER_END(m));
                }
            }
        }
        state ^= MOVER_CALLED | MOVER_RUNS;
        break;
    case MOVER_WAITS:
        state ^= called ^ now;
        if (called) {
            now = length;
        } else {
            now += frames;
            if (now >= end) {
                state ^= MOVER_RUNS | MOVER_BACK;
                now = length;
            }
        }
        *mover = state | now;
        *frame = length;
        return MOVER_SEEN;
    case MOVER_WAITS | MOVER_RUNS:
        state ^= called;
        if (called) { /* (while it moves back) */
            state ^= MOVER_WAITS | MOVER_BACK;
            *mover = state;
            *frame = now;
            return MOVER_SEEN;
        }
        break;
    default:
        state ^= called;
        break;
    }
    now = state & MOVER_FRAME;
    if (now == 0 && (state & MOVER_BACK)) { /* it is back */
        func_800552E4(&m->faces);
        *mover = state & ~(MOVER_RUNS | MOVER_WAITS | MOVER_BACK);
        return MOVER_STANDS;
    }
    state ^= now;
    now += state & MOVER_BACK ? -frames : frames;
    if (now < 0) {
        now = 0;
    }
    if (now < length || end == AT_END_AGAIN) {
        while (now >= length) {
            now -= length;
        }
        state |= now;
        *mover = state;
        *frame = now;
        return end == AT_END_AGAIN && !called ? MOVER_HEARD : MOVER_SEEN;
    }
    state |= length;
    *frame = length;
    if (end == AT_END_STAYS || end == AT_END_CALLED) {
        if (MOVER_END(m) == 0) {
            *mover = state ^ MOVER_RUNS;
            return MOVER_STANDS;
        }
        state ^= MOVER_RUNS | MOVER_BACK;
    } else if (end == AT_END_GONE) {
        state ^= MOVER_RUNS;
        *mover = state;
        return state & MOVER_BACK ? MOVER_SEEN : MOVER_STANDS;
    } else {
        state ^= MOVER_RUNS | MOVER_WAITS;
    }
    *mover = state;
    return MOVER_SEEN;
}
/* The colors a mover's corners can have: those of some of the world's cells, as they are lit now. The words after its
 * head: 16..: a cell, 8..13: how many of its levels (one less) from which on (2..7); 15: that is the last. What is
 * after them. */
static inline u32* mover_colors(u32* from, u32* to) {
    u32* const world = WORDS(D_8009A998, 0);
    const u32* const colors = D_8009A99C;
    u32 what;
    do {
        s32 levels;
        s32 of;
        what = *from++;
        levels = what >> 8 & 0x3F;
        of = ((Cell*)world)[what >> 16].colors & CELL_COLORS;
        if (of < ONE_COLOR) {
            u32 color = colors[of];
            do {
                to[0] = color;
                to[1] = color;
                to[2] = color;
                to[3] = color;
                to += 4;
            } while (--levels >= 0);
        } else {
            u32* level = world + of - ONE_COLOR + (what >> 2 & 0x3F);
            do {
                corner_colors(to, *level++, colors);
                to += 4;
            } while (--levels >= 0);
        }
    } while (!(what & 0x8000));
    return from;
}
/* How a piece is placed at a frame, from its keys: x, y, z, three angles. Between two keys it is where it is on the way
 * from one to the other (only with `smooth`). What happens in this key (KEY_SOUND and so on) is returned. */
typedef struct {
    s32 x, y, z, a, b, c;
} Place;
static inline s32 place_at(u16* key, u32 piece, s32 frame, s32 smooth, Place* p) {
    s32 x0 = 0, y0 = 0, z0 = 0;
    s16* k;
    s16* next;
    u32 what;
    s32 event = 0;
    if (piece & PIECE_PLACE) {
        z0 = (s16)key[0];
        x0 = (s16)key[1];
        y0 = (s16)key[2];
        key += 3;
    }
    for (;;) {
        what = *key++;
        next = (s16*)((u8*)key + (what & KEY_BYTES));
        frame -= KEY_FRAMES(what);
        if (frame < 0) {
            break;
        }
        key = (u16*)next;
    }
    frame += KEY_FRAMES(what);
    k = (s16*)key;
    p->x = what & KEY_X ? *k++ : x0;
    p->y = what & KEY_Y ? *k++ : y0;
    p->z = what & KEY_Z ? *k++ : z0;
    p->a = what & KEY_A ? *k++ : 0;
    p->b = what & KEY_B ? *k++ : 0;
    p->c = what & KEY_C ? *k++ : 0;
    if (k != next) {
        event = *k;
    }
    if (smooth && frame != 0) {
        s32 part = (frame << 12) / KEY_FRAMES(what);
        what = (u16)*next++;
        GTE_SET(GTE_IR1, p->x);
        GTE_SET(GTE_IR2, p->y);
        GTE_SET(GTE_IR3, p->z);
        GTE_CSET(GTE_RFC, what & KEY_X ? *next++ : x0);
        GTE_CSET(GTE_GFC, what & KEY_Y ? *next++ : y0);
        GTE_CSET(GTE_BFC, what & KEY_Z ? *next++ : z0);
        GTE_SET(GTE_IR0, part);
        GTE_INTPL();
        p->x = GTE_GET(GTE_MAC1);
        p->y = GTE_GET(GTE_MAC2);
        p->z = GTE_GET(GTE_MAC3);
        if (piece & PIECE_TURNS) {
            GTE_CSET(GTE_RFC, what & KEY_A ? *next++ : 0);
            GTE_CSET(GTE_GFC, what & KEY_B ? *next++ : 0);
            GTE_CSET(GTE_BFC, what & KEY_C ? *next++ : 0);
            GTE_SET(GTE_IR1, p->a);
            GTE_SET(GTE_IR2, p->b);
            GTE_SET(GTE_IR3, p->c);
            GTE_INTPL();
            p->a = GTE_GET(GTE_MAC1);
            p->b = GTE_GET(GTE_MAC2);
            p->c = GTE_GET(GTE_MAC3);
        }
    }
    return event;
}
/* what the key of this frame does to the piece: its sound, its faces, who is seen (his number goes into `seen`) */
typedef struct {
    /* 0x0 */ s16 at[3], pad;
    /* 0x8 */ u16 sound;
    /* 0xA */ s16 voice; /* less than 0: it is silent */
} PieceSound; /* size = 0xC */
static inline u32 key_happens(u32 piece, s32 event, PieceSound* sound, u8* seen) {
    piece = key_faces(piece, event);
    if ((event & KEY_SHOWS) && !(piece & PIECE_SHOWN)) {
        piece |= PIECE_SHOWN;
        *(u32*)seen = (*(u32*)seen & 0xFFFFFF00) | ((u8*)WORK->mover)[-1]; /* (Mover.spawn) */
        ((u32*)seen)[1] = 0;
    }
    if (event & KEY_SOUND) {
        if (!(piece & PIECE_SOUND)) {
            piece |= PIECE_SOUND;
            if (sound->voice < 0) {
                func_8002DF5C(sound->sound, &sound->voice, sound->at);
            }
        }
    } else {
        piece &= ~PIECE_SOUND;
        if ((event & KEY_SILENCE) && sound->voice >= 0) {
            func_8002E3C8(sound->voice);
        }
    }
    return piece;
}
#define GTE_LIGHT_MATRIX(M) \
    (GTE_CSET(GTE_L11L12, (M)[0]), GTE_CSET(GTE_L13L21, (M)[1]), GTE_CSET(GTE_L22L23, (M)[2]), \
     GTE_CSET(GTE_L31L32, (M)[3]), GTE_CSET(GTE_L33, (M)[4]))
#define ANGLE(A) ((A) >> 2 & 0x3FF)
/* a piece turned by three angles (c around z, then a around x, then b around y) */
static inline void turn_piece(Pose* pose, Place* p) {
    s16* a = D_800828E4[ANGLE(p->a)];
    s16* b = D_800828E4[ANGLE(p->b)];
    s16* c = D_800828E4[ANGLE(p->c)];
    s32 sa = a[0], ca = a[1], sb = b[0], cb = b[1], sc = c[0], cc = c[1];
    s32 x1, y1, x2, y2;
    GTE_SET(GTE_IR0, cb);
    GTE_SET(GTE_IR1, cc);
    GTE_SET(GTE_IR2, sc);
    GTE_SET(GTE_IR3, ca);
    GTE_GPF();
    x1 = GTE_GET(GTE_MAC1); /* cb * cc */
    y1 = GTE_GET(GTE_MAC2); /* cb * sc */
    pose->m[1][1] = GTE_GET(GTE_MAC3);
    GTE_SET(GTE_IR0, sa);
    GTE_GPF();
    x2 = GTE_GET(GTE_MAC1); /* and these by sa */
    y2 = GTE_GET(GTE_MAC2);
    pose->m[2][0] = -sc * ca >> 12;
    pose->m[2][1] = sa;
    pose->m[2][2] = cc * ca >> 12;
    GTE_SET(GTE_IR0, sb);
    GTE_SET(GTE_IR1, cc);
    GTE_SET(GTE_IR2, sc);
    GTE_SET(GTE_IR3, -ca);
    GTE_GPF();
    pose->m[0][1] = GTE_GET(GTE_MAC3);
    pose->m[1][0] = GTE_GET(GTE_MAC1) + y2;
    pose->m[1][2] = GTE_GET(GTE_MAC2) - x2;
    GTE_SET(GTE_IR0, sa);
    GTE_GPF();
    pose->m[0][2] = y1 + GTE_GET(GTE_MAC1);
    pose->m[0][0] = x1 - GTE_GET(GTE_MAC2);
}
/* The piece's pose, as it is on what it hangs on; its middle is left in the GTE (the background color), and how it is
 * turned (the lights' matrix), if it is. */
static inline s32 place_piece(Pose* pose, Place* p, s32 hasCorners) {
    const Pose* on = pose + 1;
    u32* m = (u32*)pose->m;
    const u32* onM = (const u32*)on->m;
    s32 x, y, z;
    if ((p->a | p->b | p->c) == 0) {
        m[0] = onM[0];
        m[1] = onM[1];
        if ((onM[0] | onM[1]) == 0) {
            pose->x = p->x + on->x;
            pose->y = p->y + on->y;
            pose->z = p->z + on->z;
            return 0;
        }
        m[2] = onM[2];
        m[3] = onM[3];
        m[4] = onM[4];
        GTE_LIGHT_MATRIX(m);
        GTE_SET(GTE_IR1, p->x);
        GTE_SET(GTE_IR2, p->y);
        GTE_SET(GTE_IR3, p->z);
        GTE_MVMVA(04BE012); /* that matrix times IR */
        x = GTE_GET(GTE_IR1);
        y = GTE_GET(GTE_IR2);
        z = GTE_GET(GTE_IR3);
    } else {
        turn_piece(pose, p);
        x = p->x;
        y = p->y;
        z = p->z;
        if (IS_TURNED(on)) {
            s16 (*t)[3] = pose->m;
            GTE_LIGHT_MATRIX(onM);
            GTE_SET(GTE_IR1, x);
            GTE_SET(GTE_IR2, y);
            GTE_SET(GTE_IR3, z);
            GTE_MVMVA(04BE012);
            x = GTE_GET(GTE_IR1);
            y = GTE_GET(GTE_IR2);
            z = GTE_GET(GTE_IR3);
            GTE_SET(GTE_VXY0, (u16)t[0][0] | t[1][0] << 16);
            GTE_SET(GTE_VZ0, t[2][0]);
            GTE_SET(GTE_VXY1, (u16)t[0][1] | t[1][1] << 16);
            GTE_SET(GTE_VZ1, t[2][1]);
            GTE_SET(GTE_VXY2, (u16)t[0][2] | t[1][2] << 16);
            GTE_SET(GTE_VZ2, t[2][2]);
            GTE_MVMVA(04A6012); /* and times V0, V1, V2: its columns */
            t[0][0] = GTE_GET(GTE_IR1);
            t[1][0] = GTE_GET(GTE_IR2);
            t[2][0] = GTE_GET(GTE_IR3);
            GTE_MVMVA(04AE012);
            t[0][1] = GTE_GET(GTE_IR1);
            t[1][1] = GTE_GET(GTE_IR2);
            t[2][1] = GTE_GET(GTE_IR3);
            GTE_MVMVA(04B6012);
            t[0][2] = GTE_GET(GTE_IR1);
            t[1][2] = GTE_GET(GTE_IR2);
            t[2][2] = GTE_GET(GTE_IR3);
        }
        GTE_LIGHT_MATRIX(m);
    }
    x += on->x;
    y += on->y;
    z += on->z;
    pose->x = x;
    pose->y = y;
    pose->z = z;
    if (hasCorners) {
        GTE_CSET(GTE_RBK, x);
        GTE_CSET(GTE_GBK, y);
        GTE_CSET(GTE_BBK, z);
    }
    return 1;
}
/* Corners of a piece, in the world and on the screen: x, y, z, and which color. */
static inline s32 outside(s32 z, s32 bottom) {
    u32 xy = GTE_GET(GTE_SXY2);
    s32 x = (s16)xy, y = (s32)xy >> 16;
    s32 out = ((z - bottom) & 0x8000) >> 10; /* OUTSIDE_DEEP */
    if (GTE_GET(GTE_SZ3) == 0) {
        out |= OUTSIDE_BEHIND;
    }
    if (y < -120) {
        out |= OUTSIDE_UP;
    }
    if (y >= 120) {
        out |= OUTSIDE_DOWN;
    }
    if (x < -160) {
        out |= OUTSIDE_LEFT;
    }
    if (x >= 160) {
        out |= OUTSIDE_RIGHT;
    }
    return out;
}
static inline void place_corners(u32* from, u32* end, u8* colors, Pose* pose) {
    Corner* c = CORNERS;
    const s32 x = pose->x, y = pose->y << 16, z = pose->z;
    const s32 bottom = WORK->bottom;
    do {
        u32 xy = from[0];
        u32 zc = from[1];
        u32 at = ((xy + y) & 0xFFFF0000) | ((xy + x) & 0xFFFF);
        s32 cz = zc + z;
        from += 2;
        *(u32*)&c->x = at;
        c->z = cz;
        GTE_SET(GTE_VXY0, at);
        GTE_SET(GTE_VZ0, cz);
        GTE_RTPS();
        c->color = *(u32*)(colors + (zc >> 16));
        c->xy = GTE_GET(GTE_SXY2);
        ((u8*)&c->color)[3] = outside(cz, bottom);
        c++;
    } while (from != end);
}
static inline void turn_corners(u32* from, u32* end, u8* colors) {
    Corner* c = CORNERS;
    const s32 bottom = WORK->bottom;
    GTE_SET(GTE_VXY0, from[0]);
    do {
        u32 zc = from[1];
        u32 at;
        s32 z;
        GTE_SET(GTE_VZ0, zc);
        GTE_MVMVA(04A2012); /* the lights' matrix times V0, and the background color */
        from += 2;
        at = (GTE_GET(GTE_IR1) & 0xFFFF) | GTE_GET(GTE_IR2) << 16;
        z = GTE_GET(GTE_IR3);
        *(u32*)&c->x = at;
        c->z = z;
        GTE_SET(GTE_VXY0, at);
        GTE_SET(GTE_VZ0, z);
        GTE_RTPS();
        c->color = *(u32*)(colors + (zc >> 16));
        c->xy = GTE_GET(GTE_SXY2);
        ((u8*)&c->color)[3] = outside(z, bottom);
        c++;
        GTE_SET(GTE_VXY0, from[0]);
    } while (from != end);
}
/* After how many of its block's faces each of a face's parts is drawn: eight numbers, and bytes that say how they
 * change while the mover moves. The first byte is the same for all parts: where it is among the other movers' that come
 * after as many. */
static inline u32 face_order(const u8* from, s32 bytes, s32 frame) {
    u8* order = ORDER;
    u32 all;
    ((u32*)order)[0] = 0;
    ((u32*)order)[1] = 0;
    if (bytes == 0) {
        return 0;
    }
    all = *from++;
    if (bytes != 2) {
        do {
            s32 what = (s8)*from++;
            if (what >= 0) { /* so many frames later (4..0) the first (or second: 6) is one more (5), or less */
                frame -= what & 0x1F;
                order[what >> 6] += what & 0x20 ? 1 : -1;
            } else { /* so many frames later some have other numbers */
                s32 later = what & 0x7F;
                if (later == 0) {
                    frame -= 127;
                    while ((later = *from++) == 0) {
                        frame -= 255;
                    }
                }
                frame -= later;
                do {
                    what = *from++;
                    order[what >> 5] = what & 0xF;
                } while (!(what & 0x10)); /* (the last) */
            }
        } while (frame >= 0);
    }
    return all;
}
/* Does a part of a face go from one cell into the next (z, y, x: `along` is the first corner's)? Then it is cut
 * there. */
typedef struct {
    s32 at;        /* where */
    s32 low, high; /* the two corners between which it goes there first, */
    s32 part;      /* and where between them (0 to 4096); */
    s32 side;      /* the second one's side of it (less than 0: the lower one), */
    s8* next;      /* what comes after that one in the part's list */
} Cut;
#define ALONG(N) (*(s16*)(along + (N) * 16))
#define CELL_OF(V) ((V) >> 8)
static inline s32 find_cut(s8* corners, const u8* along, Cut* cut) {
    s32 a = corners[0], b = corners[1];
    s8* next = corners + 2;
    s32 at = ALONG(a), to;
    if ((at & 0xFF) == 0) { /* it begins between two cells: the first corner that is not there tells which one it is */
        s32 d;
        while ((d = (to = ALONG(b)) - at) == 0) {
            a = b;
            b = *next++;
            if (b < 0) {
                return 0;
            }
        }
        if (d < -0x100 || d > 0x100) {
            cut->next = next;
            if (d < 0) {
                cut->at = at - 0x100;
                cut->low = b;
                cut->high = a;
                cut->part = (((-d - 0x100) << 12) + 0x800) / -d;
            } else {
                cut->at = at + 0x100;
                cut->low = a;
                cut->high = b;
                cut->part = ((0x100 << 12) + 0x800) / d;
            }
            cut->side = to - cut->at;
            return 1;
        }
        at = d == 0x100 ? to - 1 : to;
        a = b;
        b = *next++;
        if (b < 0) {
            return 0;
        }
    }
    for (;;) {
        to = ALONG(b);
        if (CELL_OF(to ^ at) != 0 && CELL_OF((to - 1) ^ at) != 0) {
            s32 from = ALONG(a);
            cut->next = next;
            if (to > at) {
                at = (at | 0xFF) + 1;
                cut->low = a;
                cut->high = b;
                cut->part = (((at - from) << 12) + 0x800) / (to - from);
            } else {
                at &= ~0xFF;
                cut->low = b;
                cut->high = a;
                cut->part = (((at - to) << 12) + 0x800) / (from - to);
            }
            cut->at = at;
            cut->side = to - at;
            return 1;
        }
        a = b;
        b = *next++;
        if (b < 0) {
            return 0;
        }
    }
}
/* a new corner, between two others */
static inline void corner_between(Corner* to, const Corner* low, const Corner* high, s32 part) {
    s32 u, v;
    u32 xy, z;
    GTE_SET(GTE_IR1, ((u8*)&low->color)[0] << 4);
    GTE_SET(GTE_IR2, ((u8*)&low->color)[1] << 4);
    GTE_SET(GTE_IR3, ((u8*)&low->color)[2] << 4);
    GTE_CSET(GTE_RFC, ((u8*)&high->color)[0] << 4);
    GTE_CSET(GTE_GFC, ((u8*)&high->color)[1] << 4);
    GTE_CSET(GTE_BFC, ((u8*)&high->color)[2] << 4);
    if (part > 0x1000) {
        part = 0x1000;
    }
    GTE_SET(GTE_IR0, part);
    GTE_INTPL();
    u = low->u + ((high->u - low->u) * part >> 12);
    v = low->v + (((s8)high->v - low->v) * part >> 12);
    GTE_SET(GTE_IR1, low->x);
    GTE_SET(GTE_IR2, low->y);
    GTE_SET(GTE_IR3, low->z);
    GTE_CSET(GTE_RFC, high->x);
    GTE_CSET(GTE_GFC, high->y);
    GTE_CSET(GTE_BFC, high->z);
    to->color = GTE_GET(GTE_RGB2);
    GTE_INTPL();
    xy = (GTE_GET(GTE_IR1) & 0xFFFF) | GTE_GET(GTE_IR2) << 16;
    z = GTE_GET(GTE_IR3);
    *(u32*)&to->x = xy;
    to->z = z;
    to->u = u;
    to->v = v;
    GTE_SET(GTE_VXY0, xy);
    GTE_SET(GTE_VZ0, z);
    GTE_RTPS();
    to->xy = GTE_GET(GTE_SXY2);
}
/* A part is cut in two: the next one gets the corners from the one before `cut->next` on that are on that side. */
static inline void cut_part(Part* part, const u8* along, const Cut* cut, s32 made) {
    s8* from = cut->next;
    s8* to = from;
    s8* other = part[1].corners;
    const s32 at = cut->at, side = cut->side;
    s32 last = from[-1]; /* on that side */
    s32 n, low, high, start, part2;
    other[0] = made;
    other[1] = last;
    other += 2;
    while ((n = *from++) >= 0) {
        s32 d = ALONG(n) - at;
        if (d != 0 && (d ^ side) < 0) {
            break;
        }
        *other++ = n;
        last = n;
    }
    high = n >= 0 ? n : part->corners[0];
    to[-1] = made;
    *to++ = made + 1;
    while (n >= 0) {
        s32 next = *from++;
        *to++ = n;
        n = next;
    }
    *to = -1;
    other[0] = made + 1;
    other[1] = -1;
    low = last;
    if (side >= 0) {
        low = high;
        high = last;
    }
    corner_between(&CORNERS[made], &CORNERS[cut->low], &CORNERS[cut->high], cut->part);
    start = ALONG(low);
    part2 = (((at - start) << 12) + 0x800) / (ALONG(high) - start);
    corner_between(&CORNERS[made + 1], &CORNERS[low], &CORNERS[high], part2);
}
static inline s32 corners_in(const Part* part) {
    s32 n = 0;
    while (part->corners[n] >= 0) {
        n++;
    }
    return n;
}
/* in which cell a part is (0xFF00: its number) */
static inline u32 cell_along(const s8* corners, const u8* along) {
    s32 at = (u16)ALONG(corners[0]);
    s32 cell = at & 0xFF00;
    if (cell == at) { /* between two: where its middle is */
        s32 n = corners[1];
        corners += 2;
        do {
            at = (u16)ALONG(n);
            if (at != cell) {
                return (((s16)at >> 1) + ((s16)cell >> 1)) & 0xFF00;
            }
            n = *corners++;
        } while (n >= 0);
    }
    return cell;
}
/* the block at a place: 0..7: x, 8..15: y, 16..23: z */
static inline u32* block_at(u32 place, s32 mirrors) {
    u32* const world = WORDS(D_8009A998, 0);
    Cell* cell;
    place ^= 0x8080;
    if (mirrors) {
        const s32 up = MIRROR_UP >> 8 << 16;
        place += (s32)(place >> 16) >= MIRROR_FLOOR >> 8 ? (MIRROR_ROWS << 8) - up : up;
    }
    cell = (Cell*)world + (place & 0xFFFF) - WORLD_ROW(world) * 256;
    return world + (cell->blocks & 0x1FFFF) + ((place >> 16) - CELL_BOTTOM(cell->colors));
}
/* A new Thing in a block, where it belongs in its order; NULL: that is no block (a mover that is not in the world; what
 * looks like a MoversIn there is not in the list, which goes from `top` to `end`). */
static inline Thing* add_to_block(u32* block, u32 order, u32* top, const u32* end) {
    u8* const world = (u8*)D_8009A998;
    u32 word = *block;
    u32 link = word & BLOCK_LINK;
    Thing* thing;
    if (!(word & BLOCK_MOVERS)) {
        MoversIn* in = (MoversIn*)((u8*)top - sizeof(MoversIn));
        MoversIn* last = WORK->in;
        WORK->in = in;
        last->block |= ((u8*)last - (u8*)in) << 15;
        *block = (word ^ link) | BLOCK_MOVERS | ((u8*)in - world) << 9;
        in->faces = link != 0 ? (u32*)(world + (link >> 9)) : NULL;
        in->block = (u32)((u8*)block - world) >> 2;
        thing = (Thing*)in - 1;
        thing->next = 0;
        in->first = (u32)thing << 9 | order;
    } else {
        u32* at = (u32*)(world + (link >> 9)); /* (MoversIn.first) */
        u32 next;
        for (;; at = &THING_AT(next)->next) {
            if (at < top || at >= end) { /* (lifts that leave the world in levels 8 and 10: the original writes a link
                                          * over a face of the level there) */
                return NULL;
            }
            next = *at;
            if (next == 0 || (next & 0x7FF) >= order) {
                break;
            }
        }
        thing = (Thing*)top - 1;
        *at = (u32)thing << 9 | order;
        thing->next = next;
    }
    return thing;
}
/* the packets: triangles and quads around the part's first corner, of one color or of more */
#define RGB(COLOR) ((COLOR) & 0xFFFFFF)
#define SET_RGB(P, COLOR) (*(u16*)(P) = (COLOR), ((u8*)(P))[2] = (COLOR) >> 16) /* (the byte after it is nothing) */
static inline u32* part_packets(const s8* corners, u32* p, Thing* thing) {
    const u32 what = WORK->page;
    const u32 uv = what >> 15;
    const u32 clut = ((what & 0x3FC0) | 0x14) << 16;
    const u32 plain = what & 0x4000; /* as the picture is */
    u32 page = (what & 0xF) << 16;
    u32 code = 0x24000000 | (plain ? 0x01000000 : 0);
    u32* const first = p;
    u32* last;
    const Corner* a = &CORNERS[corners[0]];
    const Corner* b = &CORNERS[corners[1]];
    const u32 color = RGB(a->color);
    s32 n = corners[2];
    if (what & 0x30) {
        page |= ((what & 0x30) - 0x10) << 17;
        code |= 0x02000000;
    }
    corners += 3;
    do {
        const s32 n3 = *corners;
        const Corner* c = &CORNERS[n];
        const Corner* d = n3 < 0 ? c : &CORNERS[n3];
        u32 cb = b->color;
        last = p;
        if (plain || (RGB(cb) == color && RGB(c->color) == color && RGB(d->color) == color)) {
            p[1] = RGB(plain ? cb >> 8 : cb) | code;
            p[2] = b->xy;
            p[3] = ((*(u16*)&b->u + uv) & 0xFFFF) | clut;
            p[4] = c->xy;
            p[5] = ((*(u16*)&c->u + uv) & 0xFFFF) | page;
            p[6] = a->xy;
            p[7] = *(u16*)&a->u + uv;
            if (c->xy != d->xy) {
                p[1] |= 0x08000000;
                p[8] = d->xy;
                p[9] = *(u16*)&d->u + uv;
                p += 10;
                last[0] = TAG(9, p);
            } else {
                p += 8;
                last[0] = TAG(7, p);
            }
        } else {
            p[1] = RGB(cb) | code | 0x10000000;
            p[2] = b->xy;
            p[3] = ((*(u16*)&b->u + uv) & 0xFFFF) | clut;
            SET_RGB(p + 4, c->color);
            p[5] = c->xy;
            p[6] = ((*(u16*)&c->u + uv) & 0xFFFF) | page;
            SET_RGB(p + 7, color);
            p[8] = a->xy;
            p[9] = *(u16*)&a->u + uv;
            if (c->xy != d->xy) {
                p[1] |= 0x08000000;
                SET_RGB(p + 10, d->color);
                p[11] = d->xy;
                p[12] = *(u16*)&d->u + uv;
                p += 13;
                last[0] = TAG(12, p);
            } else {
                p += 10;
                last[0] = TAG(9, p);
            }
        }
        if (n3 < 0) {
            break;
        }
        b = d;
        n = corners[1];
        corners += 2;
    } while (n >= 0);
    thing->packets = (u32)first << 10 | (last - first);
    return p;
}
/* A face that is seen, cut into the world's blocks: each part and its packets are a Thing there. Its corners' numbers;
 * `more`: what comes after it in the piece. */
static inline u32* draw_mover_face(s32 n0, s32 n1, s32 n2, s32 n3, u32 texture, const u8* more, s32 bytes, s32 mirrors,
                                   u32* top, const u32* end) {
    u8* const base = SCRATCH(0);
    Part* part = PARTS;
    const u8* order = ORDER;
    const Texture* t = WORK->textures[texture];
    const u32 all = face_order(more, bytes, WORK->frame);
    s32 cuts = CUTS;
    s32 made = NEW_CORNER;
    s32 axis = 4;
    *(u16*)&CORNERS[n1].u = t->uv01;
    *(u16*)&CORNERS[n0].u = t->uv01 >> 16;
    *(u16*)&CORNERS[n2].u = t->uv23;
    part->corners[0] = n0;
    part->corners[1] = n1;
    part->corners[2] = n2;
    if (n2 == n3) {
        part->corners[3] = -1;
    } else {
        *(u16*)&CORNERS[n3].u = t->uv23 >> 16;
        part->corners[3] = n3;
        part->corners[4] = -1;
    }
    WORK->page = t->page;
    for (;;) {
        u32 place;
        Thing* thing;
        while (cuts != 0) {
            Cut cut;
            while (!find_cut(part->corners, base + axis, &cut)) {
                axis -= 2;
                if (axis < 0) {
                    break;
                }
            }
            if (axis < 0 || corners_in(part) == MOST_IN_PART) {
                break;
            }
            cut_part(part, base + axis, &cut, made < NEW_CORNER + NEW_CORNERS ? made : LAST_CORNERS);
            made += 2;
            part->made = made;
            part->axis = axis;
            part++;
            cuts--;
        }
        place = cell_along(part->corners, base + 4) << 8;
        place |= cell_along(part->corners, base + 2);
        place |= cell_along(part->corners, base) >> 8;
        thing = add_to_block(block_at(place, mirrors), *order << 7 | all, top, end);
        if (thing != NULL) {
            WORK->packets = part_packets(part->corners, WORK->packets, thing);
            top = (u32*)thing;
        }
        if (part == PARTS) {
            return top;
        }
        /* (the one it was cut off from) */
        order++;
        part--;
        made = part->made;
        axis = part->axis;
    }
}
/* the same face for who looks for what is near */
static inline void copy_corner(u32* to, const Corner* c) {
    to[0] = *(u32*)&c->x;
    to[1] = (u16)c->z ^ 0x8000;
}
static inline u32* list_mover_face(s32 n0, s32 n1, s32 n2, s32 n3, FaceKind* kind, u8* more, u32* top) {
    FaceOfMover* last = WORK->face;
    FaceOfMover* face = (FaceOfMover*)top - 1;
    top = (u32*)face;
    WORK->face = face;
    if (last == NULL) { /* (the mover's first) */
        FacesOfMover* faces = (FacesOfMover*)top - 1;
        const s32* box = (const s32*)(WORK->mover - 4);
        top = (u32*)faces;
        faces->box[0] = box[0];
        faces->box[1] = box[1];
        faces->box[2] = box[2];
        *LAST_FACES = faces;
        LAST_FACES = &faces->next;
    }
    ((FaceOfMover*)OR_RAM(last))->next = face; /* (the first one is written to address 0) */
    face->kind = kind;
    face->more = more;
    copy_corner(&face->corners[0].xy, &CORNERS[n0]);
    copy_corner(&face->corners[1].xy, &CORNERS[n1]);
    copy_corner(&face->corners[2].xy, &CORNERS[n2]);
    copy_corner(&face->corners[3].xy, &CORNERS[n3]);
    return top;
}
/* Some faces of a piece: 15: which of the two kinds (PIECE_HIDES), 14..10: a corner, 9..1: how many bytes come after it
 * (its parts' order), 0: the last; then a word: 31: nobody looks for it, 30..13: three corners more, 12..0: its
 * FaceKind. What is behind them. */
#define FACE_WORD(FACE) (((u16*)(FACE))[1] | ((u16*)(FACE))[2] << 16)
#define FACE_LEFT_OUT 0x41040000 /* one of those is not one of MOST_CORNERS */
static inline u8* piece_faces(u8* from, u32 piece, s32 mirrors, u32** top, const u32* end) {
    s32 what;
    do {
        s32 bytes;
        what = *(s16*)from;
        bytes = what & 0x3FE;
        if (!(piece & (what < 0 ? PIECE_HIDES_2 : PIECE_HIDES)) && !(FACE_WORD(from) & FACE_LEFT_OUT)) {
            const u32 word = FACE_WORD(from);
            const s32 n0 = what >> 10 & 0x1F, n1 = word >> 25 & 0x3F, n2 = word >> 19 & 0x3F, n3 = word >> 13 & 0x3F;
            FaceKind* kind = WORK->kinds + (word & 0x1FFF);
            GTE_SET(GTE_SXY1, CORNERS[n0].xy);
            GTE_SET(GTE_SXY0, CORNERS[n1].xy);
            GTE_SET(GTE_SXY2, CORNERS[n2].xy);
            GTE_NCLIP();
            if ((s32)word >= 0) {
                *top = list_mover_face(n0, n1, n2, n3, kind, from + 6, *top);
            }
            if (GTE_GET(GTE_MAC0) < 0 &&
                (CORNERS[n0].color & CORNERS[n1].color & CORNERS[n2].color & CORNERS[n3].color) >> 24 == 0) {
                u32 texture = kind->what & 0xFFF;
                if (texture != 0) {
                    *top = draw_mover_face(n0, n1, n2, n3, texture, from + 6, bytes, mirrors, *top, end);
                }
            }
        }
        from += 6 + bytes;
    } while (!(what & 1));
    return from;
}
/* All movers go on for so many frames, and are drawn: their packets are there (`packets`; where they end now is
 * returned), and Things in the world's blocks, until func_80056824 comes. Those, and other lists, are in front of
 * `top`, from there down: how far is in the first word that is free for packets. `seen`: the number of who is seen
 * now (one at most: another one takes its place), and 0; behind that is room for colors. It has the top bit if the
 * floor mirrors. bottom: how deep one sees. */
u32* func_80055148(s32 frames, u8* seen, u32* top, s32 bottom, u32* packets) {
    const s32 mirrors = (u32)seen >> 31;
    const u32* const lists = top; /* (their other end) */
    u32* movers = D_8009A9A4;
    u32 state;
    seen = (u8*)((u32)seen & 0x7FFFFFFF);
    top[-2] = 0;
    LAST_FACES = (FacesOfMover**)(top - 1);
    WORK->face = NULL;
    WORK->in = (MoversIn*)(top - 4);
    top -= 2;
    WORK->bottom = bottom;
    WORK->packets = packets;
    WORK->textures = D_8009A990;
    WORK->kinds = D_8009A994;
    *(u32*)seen = 0;
    while ((state = *movers++) != 0) {
        Mover* m;
        s32 how, frame;
        u32* p;
        Pose* pose;
        if (!(state & (MOVER_BACK | MOVER_RUNS | MOVER_WAITS | MOVER_CALLED))) {
            continue;
        }
        if (state >> 15 == 0) {
            WORK->mover = WORDS(D_8009A998, 0);
            movers[-1] = 1;
            continue;
        }
        m = THE_MOVER(state);
        WORK->mover = &m->head;
        how = move_mover(movers - 1, m, frames, &frame);
        if (how == MOVER_STANDS) {
            continue;
        }
        p = how == MOVER_SEEN ? mover_colors(m->colors, (u32*)(seen + 8)) : (u32*)((u8*)&m->head + m->pieces);
        PACKETS_BEFORE = WORK->packets;
        WORK->frame = frame;
        *(u32*)&NO_POSE->x = 0;
        *(u32*)&NO_POSE->z = 0;
        ((u32*)NO_POSE->m)[0] = 0;
        ((u32*)NO_POSE->m)[1] = 0;
        for (pose = NO_POSE - 1; pose != NO_POSE;) { /* its pieces */
            u32* const head = p;
            u32 piece = *p++;
            u8* keys;
            Place place;
            s32 event;
            if (piece & PIECE_SOUNDS) {
                p += sizeof(PieceSound) / 4;
            }
            keys = (u8*)p + (piece & PIECE_CORNERS);
            event = place_at((u16*)(keys + 2), piece, frame, how == MOVER_SEEN, &place);
            if (event != 0) {
                piece = key_happens(piece, event, (PieceSound*)p - 1, seen);
            } else {
                piece &= ~PIECE_SOUND;
            }
            *head = piece;
            if (how == MOVER_HEARD) {
                p = (u32*)(keys + *(u16*)keys);
            } else {
                s32 bytes = piece & PIECE_CORNERS;
                const s32 turned = place_piece(pose, &place, bytes != 0);
                if (bytes == 0) {
                    p = (u32*)((u8*)p + PIECE_KEYS(piece));
                } else {
                    for (;;) {
                        u32* end = (u32*)((u8*)p + (bytes < MOST_CORNERS * 8 ? bytes : MOST_CORNERS * 8));
                        u32 more;
                        if (turned) {
                            turn_corners(p, end, seen + 8);
                        } else {
                            place_corners(p, end, seen + 8, pose);
                        }
                        p = (u32*)piece_faces((u8*)p + bytes + PIECE_KEYS(piece), piece, mirrors, &top, lists);
                        if (!(piece & PIECE_MORE)) {
                            break;
                        }
                        more = *p++;
                        piece = (piece & (PIECE_HIDES | PIECE_HIDES_2)) | more;
                        bytes = more & PIECE_CORNERS;
                    }
                }
            }
            /* the next piece: one that hangs on this one, or on what this one hangs on, or ... */
            pose->children = PIECE_CHILDREN(piece);
            if (pose->children != 0) {
                pose--;
            } else {
                while (--pose[1].children <= 0 && pose++ != NO_POSE - 1) {
                }
            }
        }
        if (WORK->face != NULL) {
            WORK->face->next = NULL;
            WORK->face = NULL;
        }
        if (PACKETS_BEFORE == WORK->packets && (movers[-1] & (MOVER_BACK | MOVER_RUNS | MOVER_WAITS)) == MOVER_BACK) {
            movers[-1] |= MOVER_FRAME; /* it has moved, and nobody sees it */
        }
    }
    *LAST_FACES = NULL;
    packets = WORK->packets;
    *packets = (u32)top;
    return packets;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_800552E4);
#else
/* While something moves the world has other faces than when it stands: some words of its blocks are exchanged for what
 * is in a list, which goes on in front of `list`; once more, and they are as before. First a word that says how many
 * (0..6: 1 and twice the number after the first; an even number: and one more list) and where they are (15..), then
 * what is changed in each. */
static void func_800552E4(u32* list) {
    u32 head;
    while ((head = *list) != 0) {
        u32* at = WORDS(D_8009A998, head >> 15);
        s32 left = head & 0x7F;
        do {
            u32 change = *--list;
            u32 word = *at;
            if (word & BLOCK_MOVERS) {
                MoversIn* in = (MoversIn*)((u8*)D_8009A998 + ((word & BLOCK_LINK) >> 9));
                u32 rest = in->faces != NULL ? ((u8*)in->faces - (u8*)D_8009A998) << 9 : 0;
                *at = word ^ (change & ~BLOCK_LINK);
                rest ^= change & BLOCK_LINK;
                in->faces = rest != 0 ? (u32*)((u8*)D_8009A998 + (rest >> 9)) : NULL;
            } else {
                *at = word ^ change;
            }
            at++;
            left -= 2;
        } while (left >= 0);
        list--;
        if (left == -1) {
            return;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80056824);
#else
/* The movers' faces are out of the world's cells again (func_80055148 has put them there; `top` is what it had). */
void func_80056824(void* top) {
    MoversIn* in = (MoversIn*)((u8*)top - 16);
    u32 next = in->block >> 17;
    while (next != 0) {
        u32* block;
        in = (MoversIn*)((u32*)in - next);
        next = in->block >> 17;
        block = WORDS(D_8009A998, in->block & 0x1FFFF);
        if (in->faces != NULL) {
            *block = (*block & ~(BLOCK_LINK | BLOCK_MOVERS)) | ((u8*)in->faces - (u8*)D_8009A998) << 9;
        } else {
            *block = 0;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_8005688C);
#else
/* The color of the world at a place (as it is lit now); -1: it has none there. Which cells a row of it has: how many
 * bytes after its word in D_80099128 are pairs, from and to; 0: the end. */
s32 func_8005688C(SVec* at) {
    s32 x = (u16)(at->x ^ 0x8000) >> 8;
    s32 y = (u16)(at->y ^ 0x8000) >> 8;
    s32 z = (u16)(at->z ^ 0x8000);
    u16* row;
    u8* cells;
    Cell* cell;
    s32 colors;
    if (D_80057C94 != 0) {
        if (z >= MIRROR_FLOOR) {
            z -= MIRROR_UP;
            y += MIRROR_ROWS;
        } else {
            z += MIRROR_UP;
        }
    }
    row = D_80099128 + y;
    if (*row == 0) {
        return -1;
    }
    for (cells = (u8*)(row + 1) + *row;; cells += 2) {
        if (cells[0] == 0 || x < cells[0]) {
            return -1;
        }
        if (x < cells[1]) {
            break;
        }
    }
    cell = &WORLD_CELL(x, y);
    z >>= 8;
    if (z > (s32)CELL_TOP(cell->colors)) {
        return -1;
    }
    z -= CELL_BOTTOM(cell->colors);
    if (z < 0) {
        return -1;
    }
    colors = cell->colors & CELL_COLORS;
    if (colors >= ONE_COLOR) {
        u32 four = *WORDS(D_8009A998, colors - ONE_COLOR + z);
        if ((s32)four < 0) { /* (LIT) */
            return *(u32*)(four & 0x7FFFFFFF);
        }
        colors = four & 0x7F;
    }
    return D_8009A99C[colors];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_800569A8);
#else
/* ---- What is far away, behind the world: ground of its own, with its own pictures. Behind the movers (D_8009A9A4)
 * are: how many bytes from there its first part is, its pictures, its parts. ---- */
typedef struct {
    /* 0x0 */ u16 clut, page; /* (as the world has it: a texture's number, two for each; func_80056E70) */
    /* 0x4 */ u16 uv[4];
} FarTexture; /* size = 0xC */
SIZE(FarTexture, 0xC);
extern u32* D_80057254;
/* A part: 31..23: so much further back in the drawing order, 10..3: how many words behind it is the next one that is
 * not in this one, 2..0: how many corners its box has, but one; 0: the end. The box's corners: x, y, z in 8, 8 and 7
 * bits, 256 each; the first is where it begins. Then corners: x, z, y from there, 32 each (8 bits); and how bright, 5
 * bits */
#define FAR_BOX_XY(WORD) ((WORD) << 8)
#define FAR_BOX_Z(WORD) ((WORD) >> 16 & 0x7F00)
#define FAR_HAZE 0x40000000 /* the haze takes it */
#define FAR_LAST 0x80000000 /* (of the corners, of the faces: they are the numbers of four corners, 6 bits each, and of
                             * a picture) */
/* a corner, in the scratchpad */
typedef struct {
    /* 0x0 */ u32 xy;    /* on the screen */
    /* 0x4 */ u32 light; /* 31..8: how bright (three times the same), 7..0: where it is (OUT_) */
    /* 0x8 */ u32 haze;  /* the haze's color */
    /* 0xC */ u16 z, pad;
} FarCorner; /* size = 0x10 */
#define OUT_LEFT 1
#define OUT_RIGHT 2
#define OUT_UP 4
#define OUT_DOWN 8
#define OUT_BEHIND 0x10
#define OUT_FAR 0x20
#define OUT_CLEAR 0x80 /* there is no haze */
/* the packets: a picture, brighter and darker; and the haze over it */
typedef struct {
    u32 tag;
    struct {
        u32 color, xy;
        u16 uv, what; /* the clut, the page; the third one's: how far back (SORTED_BY) */
    } corners[4];
} FarPicture; /* size = 0x34 */
SIZE(FarPicture, 0x34);
typedef struct {
    u32 tag;
    struct {
        u32 color, xy;
    } corners[4];
    u16 pad, depth;
} FarHaze; /* size = 0x28 */
SIZE(FarHaze, 0x28);
#define SORTED_BY(PACKET) (((u16*)(PACKET))[0x13]) /* what is DEPTHS away and more is sorted in the list's last place */
/* What is in sight of it is drawn: packets from `packets` on, into the drawing order `list`; where they end is
 * returned. The haze: its color, and how thick it is (func_80056F44). */
void* func_800569A8(void* packets, u32* list, s32 slope, u32 color) {
    s32 farthest = -0x1000000 / slope; /* nothing but haze from there on */
    FarTexture* textures = (FarTexture*)(D_80057254 + 1);
    FarCorner* const corners = SCRATCH(0);
    u32* part = (u32*)((u8*)D_80057254 + *D_80057254);
    GTE_SET(GTE_RGBC, color);
    GTE_CSET(GTE_RFC, 0);
    GTE_CSET(GTE_GFC, 0);
    GTE_CSET(GTE_BFC, 0);
    for (;;) {
        u32 head = part[0];
        u32 xy0 = FAR_BOX_XY(part[1]);
        u32 z0 = FAR_BOX_Z(part[1]);
        u32* p = part;
        u32* last = part + (head & 7) + 1;
        u32 out = OUT_LEFT | OUT_RIGHT | OUT_UP | OUT_DOWN | OUT_BEHIND | OUT_FAR;
        u32 word, next;
        FarCorner* c;
        GTE_SET(GTE_VXY0, xy0);
        GTE_SET(GTE_VZ0, z0);
        if (head == 0) {
            return packets;
        }
        /* is some of its box in sight? (each corner is asked for while the one before it is looked at) */
        GTE_RTPS();
        next = p[2];
        do {
            u32 xy;
            s32 x, y, z;
            GTE_SET(GTE_VXY0, FAR_BOX_XY(next));
            GTE_SET(GTE_VZ0, FAR_BOX_Z(next));
            xy = GTE_GET(GTE_SXY2);
            corners[0].xy = xy;
            z = GTE_GET(GTE_SZ3);
            GTE_RTPS();
            next = p[3];
            p++;
            x = (s16)xy;
            y = (s32)xy >> 16;
            if (x >= -160) {
                out &= ~OUT_LEFT;
            }
            if (x < 160) {
                out &= ~OUT_RIGHT;
            }
            if (y >= -120) {
                out &= ~OUT_UP;
            }
            if (y < 120) {
                out &= ~OUT_DOWN;
            }
            if (z != 0) {
                out &= ~OUT_BEHIND;
            }
            if (z < farthest) {
                out &= ~OUT_FAR;
            }
        } while (out != 0 && p != last);
        if (out != 0) {
            part = (u32*)((u8*)part + ((head & 0x7F8) >> 1));
            continue;
        }
        xy0 ^= 0x8000;
#define FAR_CORNER(WORD) \
    (GTE_SET(GTE_VXY0, ((((WORD) & 0xFF00FF) << 5) + xy0) ^ 0x8000), GTE_SET(GTE_VZ0, (((WORD) & 0xFF00) >> 3) + z0))
        p = last + 1;
        word = p[0];
        next = p[1];
        FAR_CORNER(word);
        GTE_RTPS();
        for (c = corners;; c++) {
            u32 here = word;
            u32 light = here >> 24 & 0x1F;
            u32 xy;
            s32 x, y, z, clear;
            word = next;
            FAR_CORNER(word);
            xy = GTE_GET(GTE_SXY2);
            c->xy = xy;
            z = GTE_GET(GTE_SZ3);
            GTE_RTPS();
            next = p[2];
            p++;
            x = (s16)xy;
            y = (s32)xy >> 16;
            out = OUT_CLEAR;
            if (x < -160) {
                out |= OUT_LEFT;
            }
            if (x >= 160) {
                out |= OUT_RIGHT;
            }
            if (y < -120) {
                out |= OUT_UP;
            }
            if (y >= 120) {
                out |= OUT_DOWN;
            }
            if (z == 0) {
                out |= OUT_BEHIND;
            }
            clear = (slope * z >> 11) + 0x2000;
            if ((here & FAR_HAZE) && clear < 0x1000) {
                out ^= OUT_CLEAR;
                GTE_SET(GTE_IR0, clear);
                if (clear > 0) {
                    GTE_DPCS();
                    light = light * clear >> 9;
                    c->haze = GTE_GET(GTE_RGB2);
                } else {
                    light = 0;
                    c->haze = GTE_GET(GTE_RGBC);
                    out |= OUT_FAR;
                }
            } else {
                light <<= 3;
                c->haze = 0;
            }
            c->z = z;
            c->light = out | light << 8 | light << 16 | light << 24;
            if (here & FAR_LAST) {
                break;
            }
        }
        for (;; p++) { /* the faces */
            FarCorner* c0 = &corners[word >> 7 & 0x3F];
            FarCorner* c1 = &corners[word >> 13 & 0x3F];
            FarCorner* c2 = &corners[word >> 19 & 0x3F];
            FarCorner* c3 = &corners[word >> 25 & 0x3F];
            GTE_SET(GTE_SXY0, c0->xy);
            GTE_SET(GTE_SXY1, c1->xy);
            GTE_SET(GTE_SXY2, c2->xy);
            GTE_NCLIP();
            out = c0->light & c1->light & c2->light & c3->light;
            if (GTE_GET(GTE_MAC0) > 0 && !(out & (OUT_LEFT | OUT_RIGHT | OUT_UP | OUT_DOWN | OUT_BEHIND | OUT_FAR))) {
                u32* t = (u32*)&textures[word & 0x7F];
                FarPicture* poly = packets;
                FarHaze* haze;
                u32 what = t[0], uv01 = t[1], uv23 = t[2];
                s32 depth;
                u32* to;
                u32 behind;
                poly->corners[0].uv = uv01;
                poly->corners[0].what = what;
                *(u32*)&poly->corners[1].uv = (what & 0xFFFF0000) | uv01 >> 16;
                poly->corners[2].uv = uv23;
                poly->corners[3].uv = uv23 >> 16;
                poly->corners[0].color = c0->light >> 8 | 0x3C000000;
                poly->corners[1].color = c1->light >> 8 | (uv23 & 0xFF000000); /* (the top bytes are nothing) */
                poly->corners[2].color = c2->light >> 8 | (uv01 & 0xFF000000);
                poly->corners[3].color = c3->light >> 8 | (uv23 & 0xFF000000);
                poly->corners[0].xy = c0->xy;
                poly->corners[1].xy = c1->xy;
                poly->corners[2].xy = c2->xy;
                poly->corners[3].xy = c3->xy;
                depth = ((u32)(c0->z + c1->z + c2->z + c3->z) >> 5) + ((s32)head >> 23);
                if ((u32)depth >= DEPTHS) {
                    depth <<= 2;
                    SORTED_BY(poly) = depth;
                    to = &list[DEPTHS];
                    for (;;) {
                        u32* other = ADDR24(*to);
                        behind = (u32)other;
                        if (*other >> 24 == 0 || SORTED_BY(other) < depth) {
                            break;
                        }
                        to = other;
                    }
                    *to = (*to & 0xFF000000) | ((u32)poly & 0xFFFFFF);
                } else {
                    depth <<= 2;
                    to = (u32*)((u8*)list + depth);
                    behind = *to;
                    *to = TAG(0, poly);
                }
                poly->tag = TAG(12, behind);
                packets = poly + 1;
                if (!(out & OUT_CLEAR)) {
                    u32 h0, h1, h2, h3;
                    haze = packets;
                    haze->tag = TAG(8, behind);
                    haze->depth = depth;
                    haze->corners[0].xy = c0->xy;
                    haze->corners[1].xy = c1->xy;
                    haze->corners[2].xy = c2->xy;
                    haze->corners[3].xy = c3->xy;
                    haze->corners[0].color = h0 = c0->haze;
                    haze->corners[1].color = h1 = c1->haze;
                    haze->corners[2].color = h2 = c2->haze;
                    haze->corners[3].color = h3 = c3->haze;
                    if ((h0 | h1 | h2 | h3) != 0) {
                        haze->corners[0].color = (h0 & 0xFFFFFF) | 0x3A000000;
                        poly->tag = TAG(12, haze);
                        packets = haze + 1;
                    }
                }
            }
            if (word & FAR_LAST) {
                part = p + 1;
                break;
            }
            word = next;
            next = p[2];
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80056E70);
#else
/* A level begins: the pictures of what is far away, as the packets have them. */
void func_80056E70(void) {
    u32* end = D_8009A9A4;
    FarTexture* t;
    while (*end++ != 0) {
    }
    D_80057254 = end;
    for (t = (FarTexture*)(end + 1); *(u32*)t != 0; t++) {
        u32 number = *(u32*)t;
        if (number >> 18 == 0) { /* (not yet) */
            Texture* from = D_8009A990[0] + number - 2;
            u32 what = from->page;
            u32 at = what >> 15 | what >> 15 << 16;
            u32 uv01 = from->uv01 + at;
            u32 uv23 = from->uv23 + at;
            u8* uv = (u8*)t->uv;
            s32 i;
            for (i = 0; i < 4; i++) {
                uv[i] += uv01 >> i * 8;
                uv[i + 4] += uv23 >> i * 8;
            }
            t->clut = (what & 0x3FC0) + 0x14 + (number & 1);
            t->page = (what & 0xF) | 0x20;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80056F44);
#else
/* What the haze is like where the camera is: its color, how thick, and how deep one sees. */
typedef struct {
    /* 0x0 */ u32 color; /* and 31..24: `bottom`, 256 each */
    /* 0x4 */ s16 slope;
    /* 0x6 */ s16 rooms; /* so many bytes from here, and four: where it is another one */
} Haze; /* size = 0x8 */
typedef struct {
    /* 0x0 */ u8 y1, y0, x1, x0; /* 256 each; all 0: the end */
    /* 0x4 */ u8 z1, z0;
    /* 0x6 */ s16 what; /* another `bottom`; or (0 or less) so many bytes before 0x4, that is after it, is another color */
} HazeRoom; /* size = 0x8 */
extern Haze D_80057060[]; /* the levels' */
extern s32 D_80057248, D_8005724C, D_80057250; /* color, slope, bottom */
void func_80056F44(Vec3* at) {
    Haze* haze = &D_80057060[WORLD_LEVEL(D_8009A998)];
    u32 bottom = haze->color >> 24;
    u32 color = haze->color & 0xFFFFFF;
    if (color != 0) {
        color |= 0x040404;
    }
    if (haze->rooms != 0) {
        s32 x = (u16)(at->x ^ 0x8000) + (((s8*)D_8009A998)[-0x1C] << 8);
        s32 y = (u16)(at->y ^ 0x8000) + (((s8*)D_8009A998)[-0x1B] << 8);
        s32 z = (u16)(at->z ^ 0x8000);
        HazeRoom* r = (HazeRoom*)((u8*)haze + haze->rooms + 4);
        for (; *(u32*)r != 0; r++) {
            if (y >= r->y0 << 8 && y < r->y1 << 8 && x >= r->x0 << 8 && x < r->x1 << 8 && z >= r->z0 << 8 &&
                z < r->z1 << 8) {
                if (r->what > 0) {
                    bottom = r->what;
                    break;
                }
                color = *(u32*)(&r->z1 - r->what);
            }
        }
    }
    D_80057248 = color;
    D_8005724C = haze->slope;
    D_80057250 = bottom << 8;
}
#endif

/* (with the tables, and the functions after them up to 0x80057734) */
#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hand1", func_80057060);
#else
/* (the tables of func_80056F44; what is behind them are functions of their own:) */
extern s32 D_80057258, D_8005725C, D_80057260;
/* the pictures that change are in front of the textures, the last one first */
typedef struct {
    /* 0x0 */ u16 lo, hi; /* 31..20: the first of its pictures, 19..8: the one that becomes them, 7..0: how many */
    /* 0x4 */ s16 speed;  /* 14..0, 0: the end; less than 0: when it is over it begins again (if not it goes back) */
} TextureAnim; /* size = 6 */
SIZE(TextureAnim, 6);
/* the world's pictures that change; time: the level's */
void func_80057264(s32 time) {
    Texture(*textures)[2] = D_8009A990;
    TextureAnim* t = (TextureAnim*)textures;
    s32 passed = time - D_80057260 - 184;
    s32 often = D_8005725C + 1; /* (these two are regular: they do not jump if a frame was long) */
    s32 seldom = D_80057258 + 2;
    D_80057260 = time;
    if (passed >= 0) {
        often++;
        seldom += passed >= 75 ? 2 : 1;
    }
    D_8005725C = often;
    D_80057258 = seldom;
    while ((--t)->speed != 0) {
        u32 what = t->lo | t->hi << 16;
        s32 speed = t->speed & 0x7FFF;
        u32 count = what & 0xFF;
        u32 all = t->speed < 0 ? count : count * 2 - 2;
        u32 n = speed < 300 ? speed * time : speed < 960 ? often << 16 : seldom << 17;
        n = (n >> 17) % all;
        if (n >= count) {
            n = all - n;
        }
        textures[what >> 8 & 0xFFF][0] = textures[(what >> 20) + n][0];
        textures[what >> 8 & 0xFFF][1] = textures[(what >> 20) + n][1];
    }
}
void func_80057398(void* face, FaceHit* hit);
void func_800573D8(SVec* unused, SVec* normal);
s32 func_800573FC(void);
SVec* func_8005740C(void);
s32 func_8006031C(s32 x, s32 y, s32 z, SVec* to);
/* a face, and its normal, for who asked for it */
void func_80057398(void* face, FaceHit* hit) {
    FoundFace* f = face;
    hit->face = f->face;
    hit->thing = f->thing;
    hit->normal = SEARCH->normal;
    hit->corner = f->corners[0];
}
/* The face that func_80057418 has found: its normal, */
void func_800573D8(SVec* unused, SVec* normal) {
    normal->x = SEARCH->bestNormal[0];
    normal->y = SEARCH->bestNormal[1];
    normal->z = SEARCH->bestNormal[2];
}
/* whose it is, */
s32 func_800573FC(void) {
    return SEARCH->crate;
}
/* and its first corner. */
SVec* func_8005740C(void) {
    return (SVec*)SEARCH->bestCorner;
}
/* Which face does somebody (so wide, his middle so far up) touch on his way? 0: none. If he stays where he is: one that
 * he touches there. */
u32 func_80057418(SVec* from, SVec* to, s32 up, s32 radius, s32 kinds, s32 how, s32 all) {
    Search* const s = SEARCH;
    s32 dx = to->x - from->x;
    s32 dy = to->y - from->y;
    s32 z = from->z + up;
    s32 toZ = to->z + up;
    s32 far;
    FoundFace* face;
    s->all = all;
    s->moves = dx | dy | (toZ - z);
    s->from.x = from->x;
    s->from.y = from->y;
    s->from.z = z;
    s->to.x = to->x;
    s->to.y = to->y;
    s->to.z = toZ;
    far = func_8006031C(dx, dy, toZ - z, (SVec*)s->way);
    s->far = far;
    s->length = far;
    func_8005FE28(&s->from, radius, how, &s->to, radius);
    s->face = 0;
    s->bestKind = 0;
    s->kind = 0;
    while ((face = func_8005F880(kinds, 1, 0)) != NULL) {
        if (s->moves == 0) {
            if (func_8005B3A0(face, radius)) {
                s->face = face->face;
                s->crate = face->crate;
                break;
            }
        } else if (func_8005A7E4(face, radius, far)) {
            s32 distance = s->distance < 0 ? 0 : s->distance;
            s32 kind = s->kind;
            s32 i;
            if (distance < far - 1 || s->bestKind < kind) {
                s->bestKind = kind;
                s->face = face->face;
                s->crate = face->crate;
                s->bestCorner[0] = face->corners[0].x;
                s->bestCorner[1] = face->corners[0].y;
                s->bestCorner[2] = face->corners[0].z;
                s->bestAt[0] = s->at.x;
                s->bestAt[1] = s->at.y;
                s->bestAt[2] = s->at.z;
                for (i = 0; i < 3; i++) {
                    s->bestHit[i] = s->hit[i];
                }
                s->bestNormal[0] = s->normal.x;
                s->bestNormal[1] = s->normal.y;
                s->bestNormal[2] = s->normal.z;
                far = distance;
            }
        }
    }
    return s->face;
}
/* How far up is the lowest ceiling over a place, if there is one that somebody hits his head at? 0: there is not. */
#define HEAD 716
s32 func_8005765C(SVec* at, s32 unused) {
    s32 lowest = 972;
    FoundFace* face;
    func_8005FE28(at, 2, 1, at, 0);
    while ((face = func_8005F880(0x800, 1, 0)) != NULL) {
        if (func_8005A09C(at, face)) {
            s32 up = func_8005A1B0();
            if (up <= lowest && up <= HEAD && up > 128) {
                lowest = up;
            }
        }
    }
    return lowest <= HEAD ? lowest : 0;
}
#endif

