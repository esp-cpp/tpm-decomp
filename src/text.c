#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "text.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_800153BC);
#else
/* a box, darker at its left side */
typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u8 r0, g0, b0, code;
    /* 0x08 */ s16 x0, y0;
    /* 0x0C */ u8 r1, g1, b1, pad1;
    /* 0x10 */ s16 x1, y1;
    /* 0x14 */ u8 r2, g2, b2, pad2;
    /* 0x18 */ s16 x2, y2;
    /* 0x1C */ u8 r3, g3, b3, pad3;
    /* 0x20 */ s16 x3, y3;
} PolyG4; /* size = 0x24 */
SIZE(PolyG4, 0x24);
void func_800153BC(s32 x, s32 y, s32 width, s32 height, s32 color, s32 blend) {
    PolyG4* p = (PolyG4*)D_80088A08;
    u8* c = D_80077B90[color];
    D_80088A08 += sizeof(PolyG4);
    p->tag = 8 << 24;
    p->code = 0x38;
    p->r0 = p->r2 = c[0] >> 1;
    p->g0 = p->g2 = c[1] >> 1;
    p->b0 = p->b2 = c[2] >> 1;
    p->r1 = p->r3 = c[0];
    p->g1 = p->g3 = c[1];
    p->b1 = p->b3 = c[2];
    p->x0 = p->x2 = x;
    p->x1 = p->x3 = x + width;
    p->y0 = p->y1 = y;
    p->y2 = p->y3 = y + height;
    if (blend != 0) {
        p->code = 0x3A;
    }
    LEFT(LEFT_ADDRESS);
    AddPrim(D_80088A14, p);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_800154FC);
#else
void func_800154FC(s32 glyph, u16* width, u16* height) {
    *width = D_800B2F3C[glyph].width;
    *height = D_800B2F3C[glyph].height;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_80015524);
#else
#define GLYPH_8_BITS 9 /* the one with 256 colors */
#ifdef TPM_PORT
s32 leftOver __attribute__((section(".bss.kept"))); /* (text.h) */
#endif
/* A picture with its corner at x, y, as large as asked (0: as it is), or only a part of it (partX, partY; 0: all): how
 * wide it is drawn */
s32 func_80015524(s32 glyph, s32 x, s32 y, s32 width, s32 height, s32 color, s32 partX, s32 partY) {
    PolyFT4* p = (PolyFT4*)D_80088A08;
    Glyph* g;
    s32 w, h, u, v, right, bottom, deep, foot;
    if ((u32)(D_80088A2C - D_80088A08) < sizeof(PolyFT4)) {
        return 1;
    }
    D_80088A08 += sizeof(PolyFT4);
    p->tag = 9 << 24;
    p->code = 0x2C;
    p->r0 = D_80077B90[color][0];
    p->g0 = D_80077B90[color][1];
    p->b0 = D_80077B90[color][2];
    g = &D_800B2F3C[glyph];
    w = g->width;
    h = g->height;
    if (leftOver + w > 255) { /* (u + w, it seems, was meant: text.h) */
        w--;
    }
    u = g->u;
    v = g->v;
    right = partX != 0 ? u + partX : u + w;
    bottom = (partY != 0 ? v + partY : v + h) - D_800B3BCC.big;
    if (glyph == GLYPH_8_BITS) {
        u >>= 1;
        right = 127;
        deep = 1;
        p->clut = D_800B3BCC.clut;
    } else {
        deep = 0;
        p->clut = g->clut;
    }
    p->u0 = p->u2 = u;
    p->u1 = p->u3 = right;
    p->v0 = p->v1 = v;
    p->v2 = p->v3 = bottom;
    if (width != 0) {
        w = width;
    }
    if (height != 0) {
        h = height;
    }
    foot = y + (h << D_800B3BCC.big);
    p->x0 = p->x2 = x;
    p->x1 = p->x3 = x + w;
    p->y0 = p->y1 = y;
    p->y2 = p->y3 = foot;
    p->tpage = deep << 7 | ((D_800B3BCC.blend - 1) & 3) << 5 | (g->foot >> 7 & 0x100) >> 4 | (g->foot >> 8 & 15);
    if (D_800B3BCC.blend != 0) {
        p->code |= 2;
    }
    LEFT(u);
    AddPrim(D_80088A14, p);
    return w;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_80015738);
#else
/* all of it, in a color */
void func_80015738(s32 glyph, s32 x, s32 y, s32 color, s32 width, s32 height) {
    func_80015524(glyph, x, y, width, height, color, 0, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_8001576C);
#else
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
    LEFT(u + g->width);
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
    if (*text > 1) {
        LEFT(32);
    }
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

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_80015BE8);
#else
/* the menus' lines of text */
typedef struct {
    /* 0x0 */ u16 text;
    /* 0x2 */ u8 font, unk3;
    /* 0x4 */ u16 color;
    /* 0x6 */ u16 x; /* | TEXT_CENTERED */
    /* 0x8 */ u16 y;
} TextLine; /* size = 0xA */
SIZE(TextLine, 0xA);
#define TEXT_CENTERED 0x8000 /* around x */
extern TextLine D_800783F8[];
extern u8* D_80078018[]; /* the texts */
s32 func_800170EC(s32 x, s32 font, u8* text); /* where it starts, to be centered */
void func_80015BE8(s32 n) {
    TextLine* line = &D_800783F8[n];
    u8* text = D_80078018[line->text];
    s32 x = line->x;
    if (x & TEXT_CENTERED) {
        x = (u16)func_800170EC(x & 0x7FFF, line->font, text);
    }
    func_8001597C(line->font, x, line->y, text, line->color);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_80015C90);
#else
typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u8 r0, g0, b0, code;
    /* 0x08 */ s16 x0, y0;
    /* 0x0C */ s16 x1, y1;
} LineF2; /* size = 0x10 */
typedef struct {
    /* 0x0 */ u16 x0, y0, x1, y1;
    /* 0x8 */ u16 color;
} MenuLine;
/* a line, moved; a level one is shorter by that much */
void func_80015C90(MenuLine* line, s32 dx, s32 dy, s32 shorter) {
    LineF2* p = (LineF2*)D_80088A08;
    D_80088A08 += sizeof(LineF2);
    p->tag = 3 << 24;
    p->code = 0x40;
    p->r0 = D_80077B90[line->color][0];
    p->g0 = D_80077B90[line->color][1];
    p->b0 = D_80077B90[line->color][2];
    if (line->y0 != line->y1) {
        shorter = 0;
    }
    p->x0 = line->x0 + dx;
    p->y0 = line->y0 + dy;
    p->x1 = line->x1 + dx - shorter;
    p->y1 = line->y1 + dy;
    LEFT(LEFT_ADDRESS);
    AddPrim(D_80088A14, p);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_80015D8C);
#else
void func_80015D8C(s32 x0, s32 y0, s32 x1, s32 y1, s32 color) {
    LineF2* p = (LineF2*)D_80088A08;
    D_80088A08 += sizeof(LineF2);
    p->tag = 3 << 24;
    p->code = 0x40;
    p->r0 = D_80077B90[color][0];
    p->g0 = D_80077B90[color][1];
    p->b0 = D_80077B90[color][2];
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y1;
    LEFT(LEFT_ADDRESS);
    AddPrim(D_80088A14, p);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_80015E18);
#else
/* text with an edge that is see-through: where the last line's end is */
s32 func_80015E18(s32 font, s32 x, s32 y, u8* text, s32 color, s32 unused) {
    s32 end;
    u8 blend = D_800B3BCC.blend;
    func_8001597C(font, x, y, text, color);
    D_800B3BCC.blend = 3;
    func_8001597C(font, x + 1, y + 1, text, color);
    func_8001597C(font, x, y - 1, text, 25);
    end = func_8001597C(font, x - 1, y, text, 25);
    D_800B3BCC.blend = blend;
    return end;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/text", func_80015EE4);
#else
/* The movie player is a program of its own, loaded from the disc. Two words mark the place in it with its start (the
 * result; 0: not found) and, after that, what it is to play. */
s32 func_80015EE4(u32* program, u32** what) {
    u32 i;
    for (i = 0; i < 50000; i++, program++) {
        if (program[0] == 0xA0A1A2A3 && program[1] == 0x90919293) {
            *what = &program[4];
            return program[3];
        }
    }
    return 0;
}
#endif
