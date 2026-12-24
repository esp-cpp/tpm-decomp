#ifndef DRAW_H
#define DRAW_H

#include "common.h"
#include "game.h"

/* Packets that are linked already, to go into the list at one depth */
typedef struct {
    /* 0x0 */ u32* first; /* 0: none */
    /* 0x4 */ u32* last;
    /* 0x8 */ s32 cue; /* (the GTE's, by its depth; explosions: how far they are; nobody reads it) */
    /* 0xC */ s32 depth;
} PacketList; /* size = 0x10 */
void func_8004E968(PacketList* list);
/* pictures the billboards are of, each some frames in rows and columns */
typedef struct {
    /* 0x00 */ u16 u, v, width, height;
    /* 0x08 */ u16 clutX, clutY;
    /* 0x0C */ u16 colors;        /* (as in a tpage) */
    /* 0x0E */ u16 blend;         /* 0: none, or the tpage's and 1 */
    /* 0x10 */ u16 rows, columns; /* 0: one */
    /* 0x14 */ s32 first;         /* the first of its frames in D_800B62C0 */
} Picture; /* size = 0x18 */
SIZE(Picture, 0x18);
extern Picture D_80078FEC[16];

#endif
