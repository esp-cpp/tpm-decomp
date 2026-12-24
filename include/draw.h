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

/* Colors as the GTE mixes them (DPCS, and 16 bits of fraction are cut off), without it: these run for each particle. */
/* a color, `part` of 4096 of it (not more than 36864: there the GTE begins again at black); the top byte stays */
static inline u32 dimmed(u32 color, u32 part) {
    u32 r = (color & 0xFF) * part >> 12;
    u32 g = ((color >> 8) & 0xFF) * part >> 12;
    u32 b = ((color >> 16) & 0xFF) * part >> 12;
    if (part > 4096) {
        r = r > 255 ? 255 : r;
        g = g > 255 ? 255 : g;
        b = b > 255 ? 255 : b;
    }
    return (color & 0xFF000000) | b << 16 | g << 8 | r;
}
/* one of a color's three, `part` of 4096 of the way to another; `to` has four more bits than `from` */
static inline u32 between(s32 from, s32 to, s32 part) {
    s32 v = ((from << 16) + part * (to - (from << 4))) >> 16;
    return (u32)v <= 255 ? v : v < 0 ? 0 : 255;
}
#define XY(X, Y) (((u32)(X) & 0xFFFF) | (u32)(Y) << 16) /* a place on the screen, as the packets have it */
/* `part` of 4096 of a number, as the GTE's GPF: 16 bits, no more */
static inline s32 part_of(s16 n, s16 part) {
    s32 v = n * part >> 12;
    return (s16)v == v ? v : v < 0 ? -0x8000 : 0x7FFF;
}

#endif
