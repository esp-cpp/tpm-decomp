#ifndef TEXT_H
#define TEXT_H

#include "common.h"
#include "game.h"

/* What the menus and texts are drawn with (text.c) */
extern u8 D_80077B90[][4]; /* the colors of texts and lines */
/* The characters and small pictures of the menus, in textures */
typedef struct {
    /* 0x00 */ u16 foot; /* how far below the line; bits 8 to 14: its texture page's column */
    /* 0x02 */ u16 clut;
    /* 0x04 */ u8 v, u;
    /* 0x06 */ u8 height;
    /* 0x07 */ u8 width;
} Glyph; /* size = 0x8 */
SIZE(Glyph, 0x8);
extern Glyph D_800B2F3C[];
/* how text is drawn */
typedef struct {
    /* 0x00 */ u8 unk0[0x1E];
    /* 0x1E */ u8 blend; /* 0: not see-through */
    /* 0x1F */ u8 unk1F;
    /* 0x20 */ u8 big; /* twice as high */
    /* 0x21 */ u8 unk21[0xD];
    /* 0x2E */ u16 clut; /* of glyph 9 */
    /* 0x30 */ u8 unk30[0x18];
    /* 0x48 */ s16 count;  /* the characters of the last line measured */
    /* 0x4A */ s16 unk4A;
    /* 0x4C */ s16 bottom; /* how far down there is some */
    /* 0x4E */ s16 unk4E[3];
    /* 0x54 */ u32 right;  /* not further than this, if */
    /* 0x58 */ s32 clip;
    /* 0x5C */ s32 clipped;
    /* 0x60 */ s32 unk60[3];
} TextState; /* size = 0x6C */
AT(TextState, clut, 0x2E);
AT(TextState, right, 0x54);
extern TextState D_800B3BCC;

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
