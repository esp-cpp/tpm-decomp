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
/* the menus' state, and how text is drawn */
typedef struct {
    /* 0x00 */ u8 over;     /* not 0: the menus are, OVER_ */
    /* 0x01 */ u8 unk1;
    /* 0x02 */ u8 unk2;     /* a page's own: 0 when it comes */
    /* 0x03 */ u8 unk3, unk4, unk5, unk6, unk7;
    /* 0x08 */ u8 back[4];  /* the pages one came through, the last one first */
    /* 0x0C */ u8 unkC;     /* the title's line */
    /* 0x0D */ u8 item;     /* what the last message was about (func_8001ECA8) */
    /* 0x0E */ u8 level;    /* the title: the one to start with */
    /* 0x0F */ u8 unkF, unk10;
    /* 0x11 */ u8 backdrop; /* 1: the next frame has the title's picture behind it */
    /* 0x12 */ u8 unk12, unk13, unk14;
    /* 0x15 */ u8 unk15;    /* the options' line */
    /* 0x16 */ u8 unk16, unk17, unk18, unk19, unk1A;
    /* 0x1B */ s8 unk1B;    /* the title's lines move: so far yet */
    /* 0x1C */ u8 unk1C, unk1D;
    /* 0x1E */ u8 blend;    /* 0: not see-through */
    /* 0x1F */ u8 dark;     /* more than 1: the screen is off for some frames */
    /* 0x20 */ u8 big;      /* twice as high */
    /* 0x22 */ u16 deaf;    /* so many frames the title does not look at the buttons */
    /* 0x24 */ u16 page;    /* PAGE_ */
    /* 0x26 */ u16 unk26;
    /* 0x28 */ u16 unk28;   /* the debug page's line */
    /* 0x2A */ u16 unk2A, unk2C;
    /* 0x2E */ u16 clut;    /* of glyph 9 */
    /* 0x30 */ u16 held;    /* so many frames start and select are down */
    /* 0x32 */ u16 unk32[5];
    /* 0x3C */ s16 frames, seconds; /* since the menus began */
    /* 0x40 */ s16 ones, minutes, hours; /* the level's time (func_8001E848) */
    /* 0x46 */ u16 unk46;
    /* 0x48 */ s16 count;   /* the characters of the last line measured */
    /* 0x4A */ s16 unk4A;
    /* 0x4C */ s16 bottom;  /* how far down there is some */
    /* 0x4E */ u16 unk4E;
    /* 0x50 */ s32 unk50;
    /* 0x54 */ u32 right;   /* not further than this, if */
    /* 0x58 */ s32 clip;
    /* 0x5C */ s32 clipped;
    /* 0x60 */ s32 scroll;  /* (credits) lines, 16.16 */
    /* 0x64 */ s32 flags;   /* 1: no level is there */
    /* 0x68 */ u32 idle;    /* so many frames no button was down */
} TextState; /* size = 0x6C */
AT(TextState, big, 0x20);
AT(TextState, clut, 0x2E);
AT(TextState, bottom, 0x4C);
AT(TextState, right, 0x54);
SIZE(TextState, 0x6C);
enum {
    PAGE_TITLE, PAGE_SAVES, PAGE_OPTIONS, PAGE_MOVIE, PAGE_DEBUG, PAGE_LEVEL, PAGE_CARD, PAGE_CONTROLS, PAGE_CREDITS,
    PAGE_THE_END,     /* the credits, and then: */
    PAGE_LOAD = 10,   /* PAGE_SAVES, when a level is over */
    PAGE_LEAVE,       /* (back from there) */
    PAGE_LOAD_FAILED,
    PAGE_RATING,
    PAGE_14           /* (never) */
};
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
