#ifndef TEXT_H
#define TEXT_H

#include "common.h"
#include "game.h"

/* What the menus and texts are drawn with (text.c) */
extern u8 D_80077B90[][4]; /* the colors of texts and lines */
/* The characters and small pictures of the menus, in textures */
typedef struct {
    /* 0x00 */ u16 foot; /* how far below the line; bits 8 to 11: its texture page's column, 15: the lower ones */
    /* 0x02 */ u16 clut;
    /* 0x04 */ u8 v, u;
    /* 0x06 */ u8 height;
    /* 0x07 */ u8 width;
} Glyph; /* size = 0x8 */
SIZE(Glyph, 0x8);
extern Glyph D_800B2F3C[];

/* func_80015524 looks at a register (t2) that it has not set yet: at what the function before it left there. That is the
 * same number each time, so the game draws some pictures of its menus a column narrower. LEFT: who leaves what (an address
 * of the PlayStation's is a negative number). */
#define LEFT_ADDRESS (-0x8000)
#ifdef TPM_PORT
extern s32 leftOver;
#define LEFT(VALUE) (leftOver = (VALUE))
#else
#define LEFT(VALUE) ((void)0)
#endif

#endif
