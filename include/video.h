#ifndef VIDEO_H
#define VIDEO_H

#include "common.h"
#include "file.h"
#include "game.h"

/* PSY-Q's: what is shown of VRAM, */
typedef struct {
    /* 0x00 */ Rect shown;
    /* 0x08 */ Rect screen; /* where on it */
    /* 0x10 */ u8 interlaced, rgb24, pad[2];
} DispEnv; /* size = 0x14 */
SIZE(DispEnv, 0x14);
/* and where is drawn */
typedef struct {
    /* 0x00 */ Rect clip;
    /* 0x08 */ s16 x, y; /* 0, 0 is there */
    /* 0x0C */ Rect window;
    /* 0x14 */ u16 tpage;
    /* 0x16 */ u8 dither, drawShown;
    /* 0x18 */ u8 clears, r, g, b; /* first, in that color */
    /* 0x1C */ u32 packet[16];
} DrawEnv; /* size = 0x5C */
SIZE(DrawEnv, 0x5C);
typedef struct {
    DrawEnv draw[2];
    DispEnv disp[2];
} ScreenEnvs;
extern DispEnv D_80088898[2]; /* the two frames' places in VRAM */
extern DrawEnv D_800888C0[2];
extern s32 D_80077928;        /* which one is drawn into */

#endif
