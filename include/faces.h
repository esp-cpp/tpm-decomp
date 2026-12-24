#ifndef FACES_H
#define FACES_H

#include "game.h"

/* The faces of the level (and of crates and other things in it) that are near a point or a way: func_8005FE28 says
 * where to look, func_8005F880 gives one after the other. What the search knows is in the scratchpad: its cells before
 * 0x120, where it looks and what its callers have found (Search), and after 0x237 which face comes next. */

/* a face, as the search has it */
typedef struct {
    /* 0x00 */ u32 face;  /* where its FACE_ flags are (24 bits; the top byte: of its cell); 0: the end of a list */
    /* 0x04 */ s32 thing; /* whose it is (FaceHit), 0: the level's */
    /* 0x08 */ SVec corners[4];
    /* 0x28 */ s32 crate; /* (a crate's only: it is not set for others) */
} FoundFace; /* size = 0x2C */
SIZE(FoundFace, 0x2C);

/* how to look (func_8005FE28) */
#define FACES_BELOW 0 /* in the cells from a point down, */
#define FACES_ABOVE 1 /* or up; */
#define FACES_NEAR 2  /* in all the cells of the box around two points, `margin` larger; */
#define FACES_WAY 3   /* in those that the way from one to the other goes through */

typedef struct {
    /* 0x000 */ struct {
        s32 xy, z;
    } points[32]; /* of a cell: 1 to 8 its corners, then its own. (The first word is 0: an empty list) */
    /* 0x100 */ s32 unk100[2];
    /* 0x108 */ u8* cells; /* (load.c) 256 to a row, 8 bytes each, */
    /* 0x10C */ u8* faces; /* what is known of a face, 8 bytes each, */
    /* 0x110 */ u8* rows;  /* where there are cells in a row, */
    /* 0x114 */ s32 firstRow;
    /* 0x118 */ s32 unk118[2];
} SearchCells; /* size = 0x120 */
AT(SearchCells, cells, 0x108);
SIZE(SearchCells, 0x120);
#define SEARCH_CELLS ((SearchCells*)SCRATCH(0))

typedef struct {
    /* 0x120 */ SVec from;
    /* 0x128 */ SVec to;
    /* 0x130 */ SVec normal;  /* of the face looked at last (func_8005A510) */
    /* 0x138 */ SVec at;      /* where it is hit, */
    /* 0x140 */ s32 distance; /* how far on the way */
    /* 0x144 */ s32 unk144;
    /* 0x148 */ s32 radius2; /* FACES_NEAR: the radius times itself. Other searches do not set it, and func_8005A7E4
                                * reads it then, too: what is there by then, often something that was drawn */
    /* 0x14C */ s32 unk14C;
    /* 0x150 */ s16 unk150;
    /* 0x152 */ s16 all;
    /* 0x154 */ struct FaceThing* thing; /* func_8005F880 is at the faces of this one */
    /* 0x158 */ u32 face;  /* the one that counts (FACE_ flags), */
    /* 0x15C */ s32 crate; /* whose it is */
    /* 0x160 */ s16 bestKind, kind; /* HITS_. func_8005A7E4 does not set it for an edge if `all` is 0, nor `hit` */
    /* 0x164 */ s16 hit[3]; /* the way out from there (4096 long) */
    /* 0x16A */ s16 edgeFrom[3]; /* an edge that is touched already: a corner, */
    /* 0x170 */ s16 edge[3];     /* and from there to the other one */
    /* 0x176 */ s16 unk176;
    /* 0x178 */ s16 bestNormal[3];
    /* 0x17E */ s16 bestHit[3];
    /* 0x184 */ s16 bestAt[3];
    /* 0x18A */ s16 bestCorner[3];
    /* 0x190 */ s32 length; /* of the way */
    /* 0x194 */ s16 low[3], high[3]; /* the box around it: x, y, z */
    /* 0x1A0 */ SVec corners[4]; /* the face's, as it is looked at; func_8005A1B0 needs the first */
    /* 0x1C0 */ SVec sides[4];   /* from the corner before to each */
    /* 0x1E0 */ s16 way[4]; /* its direction, 4096 long */
    /* 0x1E8 */ s32 far;
    /* 0x1EC */ s32 unk1EC[4];  /* (func_8005A258, which nobody calls) */
    /* 0x1FC */ s32 unk1FC[10]; /* (the original's registers) */
    /* 0x224 */ void* step;     /* which cell is the next one (game_5D970.c) */
    /* 0x228 */ s32 unk228[3];  /* (registers) */
    /* 0x234 */ s32 moves; /* 0: `to` is `from` */
} Search; /* size = 0x118 */
#define SEARCH_AT(FIELD, OFFSET) AT(Search, FIELD, (OFFSET) - 0x120)
SEARCH_AT(radius2, 0x148);
SEARCH_AT(thing, 0x154);
SEARCH_AT(kind, 0x162);
SEARCH_AT(edgeFrom, 0x16A);
SEARCH_AT(bestNormal, 0x178);
SEARCH_AT(low, 0x194);
SEARCH_AT(corners, 0x1A0);
SEARCH_AT(way, 0x1E0);
SEARCH_AT(step, 0x224);
SEARCH_AT(moves, 0x234);
SIZE(Search, 0x118);
#define SEARCH ((Search*)SCRATCH(0x120))
#define HITS_EDGE 2
#define HITS_FACE 3

typedef struct {
    /* 0x238 */ s32 unk238[14]; /* (registers; func_80057738 has a distance in 0x26C) */
    /* 0x270 */ void* next;     /* the list goes on here */
    /* 0x274 */ s32 unk274;
    /* 0x278 */ u8 unk278;
    /* 0x279 */ s8 things;    /* the level's faces are over, and now come those of what moves in it */
    /* 0x27A */ s8 cellsOver; /* there is no other cell */
    /* 0x27C */ union { /* the next cell: x, y, z (<< 8: where it is) */
        struct { /* FACES_BELOW, FACES_ABOVE */
            s32 cell; /* x | y << 8 | z << 16 */
            s8 done, most;
        } column;
        struct { /* FACES_NEAR */
            s8 x, unk1, y, unk3, z;
        } box;
        struct { /* FACES_WAY */
            /* 0x27C */ s16 way[3];
            /* 0x282 */ s16 edge[3]; /* from its start to where the next cell begins, in each direction */
            /* 0x288 */ s8 at[3];
            /* 0x28B */ s8 over;     /* a bit for each direction that is at its end; 7: the last cell, -1: none */
        } line;
    } cell;
} SearchList; /* size = 0x54 */
#define SEARCH_LIST_AT(FIELD, OFFSET) AT(SearchList, FIELD, (OFFSET) - 0x238)
SEARCH_LIST_AT(next, 0x270);
SEARCH_LIST_AT(things, 0x279);
SEARCH_LIST_AT(cell.line.edge, 0x282);
SEARCH_LIST_AT(cell.line.over, 0x28B);
#define SEARCH_LIST ((SearchList*)SCRATCH(0x238))

/* where to look: `how` is FACES_; `radius`, `to` and `margin` are not used for FACES_BELOW and
 * FACES_ABOVE, nor is `radius` for FACES_WAY */
void func_8005FE28(SVec* at, s32 radius, s32 how, SVec* to, s32 margin);
/* the next face that has one of these FACE_ flags (with 0: none of them; kinds 0: any face); NULL: there are no more */
FoundFace* func_8005F880(s32 kinds, s32 with, s32 near);
s32 func_8005F838(SVec* at);       /* how far the water's surface is above a place; FAR_AWAY: there is no water */
void func_8005A510(SVec* corners); /* a face's normal, to Search.normal */
s32 func_8005A1B0(void);           /* how far Search.from is from that face, whose first corner is in Search.corners */
s32 func_8005A09C(SVec* at, void* face); /* is a point over or under a face? */
/* does a ball touch a face? With `far`: on its way (Search.way) from Search.from, not farther than that */
s32 func_8005B3A0(void* face, s32 radius);
s32 func_8005A7E4(void* face, s32 radius, s32 far);

#endif
