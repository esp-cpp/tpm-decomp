#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

INCLUDE_ASM("asm/us/nonmatchings/text", func_800153BC);

INCLUDE_ASM("asm/us/nonmatchings/text", func_800154FC);

INCLUDE_ASM("asm/us/nonmatchings/text", func_80015524);

INCLUDE_ASM("asm/us/nonmatchings/text", func_80015738);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_8001576C);
#else
typedef struct {
    /* 0x00 */ u16 foot; /* how far below the line; bits 8 to 14: its texture page's column */
    /* 0x02 */ u16 clut;
    /* 0x04 */ u8 v, u;
    /* 0x06 */ u8 height;
    /* 0x07 */ u8 width;
} Glyph; /* size = 0x8 */
extern Glyph D_800B2F3C[];
/* how text is drawn */
typedef struct {
    /* 0x00 */ u8 unk0[0x1E];
    /* 0x1E */ u8 blend; /* 0: not see-through */
    /* 0x1F */ u8 unk1F;
    /* 0x20 */ u8 big; /* twice as high */
    /* 0x21 */ u8 unk21[0x27];
    /* 0x48 */ s16 count;  /* the characters of the last line measured */
    /* 0x4A */ s16 unk4A;
    /* 0x4C */ s16 bottom; /* how far down there is some */
    /* 0x4E */ s16 unk4E[3];
    /* 0x54 */ u32 right;  /* not further than this, if */
    /* 0x58 */ s32 clip;
    /* 0x5C */ s32 clipped;
} TextState;
AT(TextState, right, 0x54);
extern TextState D_800B3BCC;
/* a character at x, y (its foot): how wide it is */
s32 func_8001576C(s32 glyph, s32 x, s32 y, u8* color) {
    Glyph* g = &D_800B2F3C[glyph];
    PolyFT4* p = (PolyFT4*)D_80088A08;
    s32 u, v, column, bottom, top;
    if ((u32)(D_80088A2C - D_80088A08) < sizeof(PolyFT4)) {
        return 0;
    }
    if (D_800B3BCC.right < (u32)x && D_800B3BCC.clip) {
        D_800B3BCC.clipped |= 1;
        return g->width;
    }
    p->tag = 9 << 24;
    p->code = 0x2C;
    p->r0 = color[0];
    p->g0 = color[1];
    p->b0 = color[2];
    p->clut = g->clut;
    column = (g->foot & 0x7F00) >> 2;
    bottom = y + ((g->foot & 0xFF) << D_800B3BCC.big);
    top = bottom - (g->height << D_800B3BCC.big);
    p->x0 = p->x2 = x;
    p->x1 = p->x3 = x + g->width;
    p->y0 = p->y1 = top;
    p->y2 = p->y3 = bottom;
    u = g->u;
    v = g->v;
    p->u0 = p->u2 = u;
    p->u1 = p->u3 = u + g->width;
    p->v0 = p->v1 = v;
    p->v2 = p->v3 = v + g->height - (D_800B3BCC.big != 0);
    p->tpage = ((D_800B3BCC.blend - 1) & 3) << 5 | 0x10 | (column & 0x3FF) >> 6;
    if (D_800B3BCC.blend != 0) {
        p->code = 0x2E;
    }
    if (D_800B3BCC.clip && D_800B3BCC.right < (u32)p->x1) {
        s32 over = p->x1 - D_800B3BCC.right;
        p->x1 -= over;
        p->x3 -= over;
        p->u1 -= over;
        p->u3 -= over;
    }
    AddPrim(D_80088A14, p);
    D_80088A08 += sizeof(PolyFT4);
    return g->width;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_8001597C);
#else
extern u8 D_80077B90[][4]; /* colors */
extern u8 D_8007858C[];    /* characters to glyphs */
s32 func_8001576C(s32 glyph, s32 x, s32 y, u8* color);
/* lines of text (0 or 1 ends them): where the last one's end is */
s32 func_8001597C(s32 font, s32 x, s32 y, u8* text, s32 color) {
    u8 rgb[4];
    s32 at = x;
    s32 height;
    if (text == NULL) {
        return 0;
    }
    height = 11;
    if ((font & 0xFFF) == 60) {
        height = 19;
    }
    rgb[0] = D_80077B90[color][0];
    rgb[1] = D_80077B90[color][1];
    rgb[2] = D_80077B90[color][2];
    while (*text >= 2) {
        s32 width;
        if (*text == 10) {
            at = x;
            y += height;
            text++;
        }
        switch (*text) {
        case 9:
        case 32:
        case 160:
            width = 3;
            break;
        default:
            width = func_8001576C(font + D_8007858C[*text], at, y, rgb);
            break;
        }
        if ((u32)D_800B3BCC.bottom < (u32)y) {
            D_800B3BCC.bottom = y;
        }
        text++;
        at += 1 + width;
    }
    return at;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_80015B10);
#else
/* how wide a line of text is */
s32 func_80015B10(s32 font, u8* text) {
    s32 n = 0;
    s32 width;
    if (text == NULL) {
        return 0;
    }
    width = 0;
    while (*text > 1) {
        switch (*text) {
        case 9:
        case 10:
        case 13:
        case 32:
        case 160:
            width += 4;
            break;
        default:
            width += D_800B2F3C[D_8007858C[*text] + font].width + 1;
            break;
        }
        text++;
        n++;
    }
    D_800B3BCC.count = n;
    return width;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/text", func_80015BE8);

INCLUDE_ASM("asm/us/nonmatchings/text", func_80015C90);

INCLUDE_ASM("asm/us/nonmatchings/text", func_80015D8C);

INCLUDE_ASM("asm/us/nonmatchings/text", func_80015E18);

INCLUDE_ASM("asm/us/nonmatchings/text", func_80015EE4);
