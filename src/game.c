#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

/* not yet named */
void func_80060F58(void);
void func_8001ED34(void);
void func_80010204(void);
void EnterCriticalSection(void);
void ExitCriticalSection(void);
void func_800616CC(int);
void func_80061840(int);
void InitGeom(void);
void func_80067F14(void);
void func_80067174(void);
void func_80011ED4(void);
void func_8001109C(void);
void func_80011CA4(void);
void func_800141A4(void);
void func_80023CB0(void);
void func_800237BC(void);
extern u8* D_80088A1C[3];
extern u8 D_800BBCE4[];
void func_8001164C(int, int, int, int);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010000);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010074);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800100E8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010204);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800102A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010BAC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010BEC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010C80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010DB8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010EBC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010F54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80010F84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011050);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011080);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001109C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800110F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011614);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001164C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001185C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800118A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800119B8);

/* NON_MATCHING (File_RebaseFiles, File_RebaseStreams): the original
 * zeroes the loop counter first in the prologue; GCC 2.8.1 schedules it after
 * the argument copies. Same instructions otherwise. File_Init: one register
 * ($v1 for the loop test where GCC picks $v0). */
#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", File_RebaseFiles);
#else
/* Rebase a FILE.000 table from archive-relative to absolute disc positions. */
void File_RebaseFiles(u32 count, CdlLOC* base, FileEntry* table) {
    u32 i;

    for (i = 0; i < count; i++) {
        CdIntToPos(CdPosToInt(base) + CdPosToInt(&table[i].pos), &table[i].pos);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", File_RebaseStreams);
#else
void File_RebaseStreams(u32 count, CdlLOC* base, StreamEntry* table) {
    u32 i;

    for (i = 0; i < count; i++) {
        CdIntToPos(CdPosToInt(base) + CdPosToInt(&table[i].pos), &table[i].pos);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", File_Init);
#else
void File_Init(void) {
    CdlLOC base[NUM_DISC_FILES];
    CdlFILE unused;
    u32 i;

    for (i = 0; i < NUM_DISC_FILES; i++) {
        CdIntToPos(g_DiscFileSectors[i], &base[i]);
    }
    File_RebaseFiles(NUM_FILES, &base[0], g_FileTable);
    File_RebaseStreams(NUM_STREAMS_001, &base[1], g_StreamTable);
    File_RebaseStreams(NUM_STREAMS_002, &base[2], g_StreamTable002);
    File_RebaseStreams(NUM_STREAMS_003, &base[3], g_MovieTable);
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011CA4);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80011CB4);
#else
void* func_80011CB4(s32 size) {
    void* p = func_80011CFC(size);
    if (p != NULL) {
        func_8008470C(p, 0, size);
    }
    return p;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80011CFC);
#else
/* The small heap: blocks one after the other, each with its length and the last one's (in 4 bytes, 0x8000: in use). */
typedef struct {
    s16 size, before;
} HeapBlock;
#define HEAP_WORDS 14336
#define HEAP_USED 0x8000
extern HeapBlock D_80088A4C[HEAP_WORDS];
/* the first that is big enough; NULL: none */
void* func_80011CFC(s32 bytes) {
    s32 at = 0;
    s32 size = 0;
    s32 words = (bytes + 7) >> 2;
    s32 next;
    HeapBlock* b;
    do {
        at += size & 0x7FFF;
        if (at >= HEAP_WORDS) {
            return NULL;
        }
        b = &D_80088A4C[at];
        size = b->size;
    } while ((size & HEAP_USED) || (size & 0x7FFF) < words);
    next = at + words;
    if (size == words) {
        size |= HEAP_USED;
        b->size = size;
    } else {
        HeapBlock* rest = &D_80088A4C[next];
        size -= words;
        next += size;
        b->size = words | HEAP_USED;
        rest->before = words | HEAP_USED;
        rest->size = size;
    }
    if (next < HEAP_WORDS) {
        D_80088A4C[next].before = size;
    }
    return b + 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80011DC4);
#else
/* a block is free again, one with the free ones next to it */
void func_80011DC4(void* p) {
    s32 at = (HeapBlock*)p - D_80088A4C - 1;
    s32 size = D_80088A4C[at].size & 0x7FFF;
    s32 next = at + size;
    s32 last;
    D_80088A4C[at].size = size;
    if (!(D_80088A4C[next].size & HEAP_USED) && next < HEAP_WORDS) {
        D_80088A4C[at].size = size + D_80088A4C[next].size;
        next += D_80088A4C[next].size;
    }
    last = at - (D_80088A4C[at].before & 0x7FFF);
    if (!(D_80088A4C[last].size & HEAP_USED) && at != 0) {
        D_80088A4C[last].size += D_80088A4C[at].size;
        at = last;
    }
    if (next < HEAP_WORDS) {
        D_80088A4C[next].before = D_80088A4C[at].size;
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011E94);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011ED4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80011F7C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012034);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001214C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012210);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012300);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800123A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800123E0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012418);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800124AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012580);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800125DC);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_800126A8);
#else
/* PSY-Q's, as far as the game uses it */
typedef struct {
    s16 left, right;
} SpuVolume;
typedef struct {
    /* 0x00 */ u32 voice; /* a bit for each */
    /* 0x04 */ u32 mask;  /* which of these are set */
    /* 0x08 */ SpuVolume volume;
    /* 0x0C */ s32 unkC[13];
} SpuVoiceAttr;
#define SPU_VOICE_VOLL 1
#define SPU_VOICE_VOLR 2
void SpuSetVoiceAttr(SpuVoiceAttr* attr);
extern SpuVoiceAttr D_80096A4C;
extern u8 D_80077B36; /* sound on */
void func_800126A8(s32 voice, SpuVolume* volume) {
    D_80096A4C.voice = 1 << voice;
    D_80096A4C.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    if (D_80077B36 == 0) {
        D_80096A4C.volume.left = 0;
        D_80096A4C.volume.right = 0;
    } else {
        D_80096A4C.volume.left = volume->left;
        D_80096A4C.volume.right = volume->right;
    }
    SpuSetVoiceAttr(&D_80096A4C);
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001271C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012778);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_800127D0);
#else
void SpuSetKey(s32 on, u32 voices);
void func_80065C48(u8* status); /* (SpuGetAllKeysStatus, it seems: 1 is on) */
/* these voices off, and those that are done and still on */
void func_800127D0(u32 voices) {
    u8 status[24];
    u32 bit;
    u16 i;
    func_80065C48(status);
    for (i = 5, bit = 1 << 5; i < 24; i++, bit <<= 1) {
        if ((D_80098CB8 & bit) && status[i] == 1) {
            voices |= bit;
            D_80098CB8 &= ~bit;
        }
    }
    if (voices != 0) {
        SpuSetKey(0, voices);
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012864);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8001289C);
#else
/* is the voice done? */
s32 func_8001289C(s32 voice) {
    return D_80098CB8 & (1 << voice);
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_800128B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001290C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012940);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012974);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800129B8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800129F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012CC4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012DCC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012EE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80012F54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001300C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013040);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013060);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013080);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800130A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800130C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013138);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800131C8);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80013218);
#else
/* The music: two streams of two voices each, one fades out while the other fades in. */
typedef struct {
    /* 0x00 */ s32 state; /* 1: plays, 2: fades in, 4: fades out */
    /* 0x04 */ s32 volume;
    /* 0x08 */ s32 at;
    /* 0x0C */ s32 unkC[4];
} MusicStream; /* size = 0x1C */
extern MusicStream D_8009A9C0[2];
extern u8 D_80077B41; /* left and right the other way */
#define SPU_VOICE_ALL 0xF
/* a stream's volume to its two voices, the left and the right one */
void func_80013218(s32 stream) {
    SpuVoiceAttr attr;
    s32 volume = D_8009A9C0[stream].volume;
    attr.voice = 1 << (stream * 2);
    attr.mask = SPU_VOICE_ALL;
    attr.unkC[0] = 0;
    attr.volume.left = volume;
    attr.volume.right = D_80077B41 ? 0 : volume;
    SpuSetVoiceAttr(&attr);
    volume = D_8009A9C0[stream].volume;
    attr.voice = 1 << (stream * 2 + 1);
    attr.mask = SPU_VOICE_ALL;
    attr.unkC[0] = 0;
    attr.volume.right = volume;
    attr.volume.left = D_80077B41 ? 0 : volume;
    SpuSetVoiceAttr(&attr);
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013314);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001337C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013408);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013490);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8001359C);
#else
typedef struct {
    /* 0x00 */ u32 mask;
    /* 0x04 */ SpuVolume volume;
    /* 0x08 */ s32 unk8[8];
} SpuCommonAttr; /* size = 0x28 */
void func_800656F8(SpuCommonAttr* attr); /* SpuSetCommonAttr */
void func_80013218(s32 stream);
extern u16 D_80077B3A; /* the music's volume (options) */
extern s32 D_80077AE8; /* the sound is to go down */
extern s32 D_80077AF0;
extern s32 D_800A2EA0; /* the volume of it all */
#define VOLUME_MOST 14592
/* the volumes, each frame: all of it fades in or out, the music's is the options' */
void func_8001359C(void) {
    SpuCommonAttr attr;
    s32 i;
    D_80077AF0 = (D_80077B3A * VOLUME_MOST >> 8) + 1;
    if (D_800A2EA0 != VOLUME_MOST) {
        if (D_80077AE8 != 0) {
            D_800A2EA0 -= 1024;
            if (D_800A2EA0 < 0) {
                D_800A2EA0 = 0;
            }
        } else {
            D_800A2EA0 += 1024;
            if (D_800A2EA0 > VOLUME_MOST) {
                D_800A2EA0 = VOLUME_MOST;
            }
        }
    }
    attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    attr.volume.left = D_800A2EA0;
    attr.volume.right = D_800A2EA0;
    func_800656F8(&attr);
    if (!(D_8009A9C0[0].state & 6) && !(D_8009A9C0[1].state & 6)) {
        for (i = 0; i < 2; i++) {
            if (D_8009A9C0[i].volume != 0 && D_8009A9C0[i].volume != D_80077AF0) {
                D_8009A9C0[i].volume = D_80077AF0;
                func_80013218(i);
            }
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_800136C8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80013734);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001389C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001398C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014000);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014054);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014094);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800141A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800144E0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014640);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014678);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014750);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8001480C);
#else
extern s32 D_800A2EA4[3];
void func_8001359C(void);
s32 func_8001480C(void) {
    s32 all = 0;
    func_8001359C();
    if (D_800A2EA4[0] == 2 && D_800A2EA4[1] == 2) {
        all = D_800A2EA4[2] == 2;
    }
    return all;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014864);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014A54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014AD0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014D34);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80014D74);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800150E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800151BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800151E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015214);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001525C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001527C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015330);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800153BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800154FC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015524);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015738);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8001576C);
#else
typedef struct {
    /* 0x00 */ u16 at; /* in its picture: the column, the row << 8 */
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
    s32 u, v, row, bottom, top;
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
    row = (g->at & 0x7F00) >> 2;
    bottom = y + ((g->at & 0xFF) << D_800B3BCC.big);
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
    p->tpage = ((D_800B3BCC.blend - 1) & 3) << 5 | 0x10 | (row & 0x3FF) >> 6;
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
INCLUDE_ASM("asm/us/nonmatchings/game", func_8001597C);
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
INCLUDE_ASM("asm/us/nonmatchings/game", func_80015B10);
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

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015BE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015C90);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015D8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015E18);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015EE4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80015F5C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800162D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016308);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016388);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016438);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016480);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016638);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016760);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800167A8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016830);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016C04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016CF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016E14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016EE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80016F4C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800170EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017120);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017154);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800171D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017234);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001758C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800175B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017604);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001769C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017744);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017840);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017CBC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017D38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017D5C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80017FB0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018284);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800184A8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018530);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018608);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800187BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018854);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018B58);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018DA8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018E04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018E2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018E64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80018EB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800191DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800195F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800199C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80019A74);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A164);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A300);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A470);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A4C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A550);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A5EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A698);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A7AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001A91C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001AB78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001AC88);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B2F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B390);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B4A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B69C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B6B0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B794);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001B950);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001BA88);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001BD58);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001BF7C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C04C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C284);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C2D4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C808);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C868);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001C9A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CA1C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CC08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CCB8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CDEC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CE14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001CFEC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D018);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D04C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D108);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D304);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D578);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D6D4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D758);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D79C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001D910);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001DD08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001DE0C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001DE9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001DEC0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001DF38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E208);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E284);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E414);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E5AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E60C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E764);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E848);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001E940);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EA2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EA9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EAD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EB38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EBF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EC64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001ECA8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001ED1C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001ED34);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001ED54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EDD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EF58);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EF8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001EFD0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F050);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F0A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F14C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F1F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F228);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F2D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F324);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F958);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F970);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001F9CC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001FA84);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8001FAB0);
#else
/* Trails behind what moves: sixteen that go with something, 32 lists of what is left of them. */
typedef struct {
    /* 0x00 */ s32 xy; /* on the screen */
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 on;
    /* 0x0C */ s32 unkC[2];
    /* 0x14 */ s32 depth;
    /* 0x18 */ u32 packets; /* the last one of its list */
    /* 0x1C */ void* first;
    /* 0x20 */ SVec at;
    /* 0x28 */ u32 mode;
    /* 0x2C */ s32 unk2C[5];
} Trail; /* size = 0x40 */
typedef struct {
    void* trail;
    void* points;
} TrailList;
extern Trail D_800B4250[16];
extern TrailList D_800B4650[32];
extern u32 D_800B4750; /* a bit for each that is used */
typedef struct {
    /* 0x0 */ u32* last;
    /* 0x4 */ void* first;
    /* 0x8 */ s32 depth;
    /* 0xC */ s32 at;
} TrailDraw; /* size = 0x10 */
extern TrailDraw D_800B4754[16];
s32 RotTransPers(SVec* v, s32* xy, s32* p, s32* flag);
void* func_8005B67C(u32* used, TrailList* lists, void* packets);
/* the packets from `packets` on: where they end; how many lists, and the lists */
void* func_8001FAB0(void* packets, s32 unused, TrailDraw** lists, s32* count) {
    s32 flag;
    s32 i, n;
    u32 before;
    u32* p;
    func_80084368();
    for (i = 0; i < 16; i++) {
        if (D_800B4250[i].on) {
            RotTransPers(&D_800B4250[i].at, &D_800B4250[i].xy, &D_800B4250[i].depth, &flag);
        }
        D_800B4250[i].packets = 0;
        D_800B4250[i].first = NULL;
    }
    before = D_800B4750;
    p = func_8005B67C(&D_800B4750, D_800B4650, ADDR24(packets));
    before ^= D_800B4750;
    for (i = 0; i < 32; i++) {
        if (before & (1 << i)) {
            func_80011DC4(D_800B4650[i].points);
            D_800B4650[i].points = NULL;
        }
    }
    n = 0;
    for (i = 0; i < 16; i++) {
        Trail* t = &D_800B4250[i];
        if (t->first != NULL) {
            s32 at;
            p[0] = TAG(1, t->packets);
            p[1] = t->mode;
            D_800B4754[n].last = p;
            D_800B4754[n].first = t->first;
            D_800B4754[n].depth = t->depth;
            at = func_800848A4(&t->at) - 16;
            p += 2;
            if (at < 0) {
                at = 0;
            } else if (at >= 0x40E) {
                at = 0x40D;
            }
            D_800B4754[n].at = at;
            n++;
        }
    }
    if (count != NULL) {
        *count = n;
    }
    if (lists != NULL) {
        *lists = D_800B4754;
    }
    return p;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001FD00);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001FF0C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8001FF90);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002003C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800201C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80020350);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800206EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80020768);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80020798);
#else
/* Particles: sixteen places they come from, each with a list of its own. */
typedef struct Particle {
    /* 0x00 */ struct Particle* next;
    /* 0x04 */ u32 from, to; /* colors */
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s16 x, y;
    /* 0x14 */ s16 vx, vy;
    /* 0x18 */ s16 dragX, dragY; /* what is left of the speed, of 256 */
    /* 0x1C */ s16 z;
    /* 0x1E */ s16 life;
    /* 0x20 */ s16 aging;
    /* 0x22 */ s16 swayX, swayY; /* angles */
    /* 0x26 */ s16 swaySpeedX, swaySpeedY;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s16 vz;
    /* 0x2E */ s16 swaySizeX, swaySizeY;
} Particle; /* size = 0x34 */
SIZE(Particle, 0x34);
typedef struct {
    /* 0x00 */ s32 every, count; /* so many frames, so many at a time */
    /* 0x08 */ s16 x, unkA;
    /* 0x0C */ s16 y, unkE;
    /* 0x10 */ s16 z, unk12;
    /* 0x14 */ s16 randomX, unk16, randomY, unk1A, randomZ, unk1E; /* (masks) */
    /* 0x20 */ s16 life, aging;
    /* 0x24 */ s16 randomLife, randomAging;
    /* 0x28 */ s16 sway[6];       /* swayX, swayY, their speeds, their sizes */
    /* 0x34 */ s16 randomSway[6];
    /* 0x40 */ s16 size, randomSize;
    /* 0x44 */ s16 vz, randomVz;
    /* 0x48 */ u32 from, to;
    /* 0x50 */ s16 turnX, turnY;  /* added to swayX, swayY with each */
    /* 0x54 */ s16 dragX, dragY;
} ParticleKind;
AT(ParticleKind, dragX, 0x54);
typedef struct {
    /* 0x00 */ s32 unk0[2];
    /* 0x08 */ struct { s16 x, y, z; u16 flags; }* source; /* what they come from; 1: it is gone */
    /* 0x0C */ s32 on;
    /* 0x10 */ s32 timer;
    /* 0x14 */ s16 x, y, z; /* where that was */
    /* 0x1A */ u16 flags;   /* 4: once */
    /* 0x1C */ s16 vx, vy;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 at[2];
    /* 0x2C */ ParticleKind* kind;
    /* 0x30 */ Particle* first;
} ParticleSource; /* size = 0x34 */
SIZE(ParticleSource, 0x34);
extern ParticleSource D_800B4F08[16];
extern s32 D_800B4EF8; /* how many there are */
#define PARTICLES_MOST 256
extern struct {
    u8* packets;
    s32 unk4[2];
    s32 depth;
} D_800B5248;
extern s16 D_8007B03C[256]; /* sines */
/* pictures the billboards are of */
typedef struct {
    /* 0x00 */ s32 unk0[3];
    /* 0x0C */ s16 unkC;
    /* 0x0E */ u16 unkE;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 first;
} Picture; /* size = 0x18 */
extern Picture D_80078FEC[];
/* they move on, and are drawn */
void func_80020798(void) {
    s32 i;
    for (i = 0; i < 16; i++) {
        ParticleSource* src = &D_800B4F08[i];
        Particle* p = src->first;
        Particle* last = NULL;
        Billboard* b = SCRATCH(0);
        s32 n = 0;
        s32 depth;
        D_800B5248.packets = D_80088A08;
        depth = func_800848A4(src->at) - 6;
        if (depth < 0) {
            depth = 0;
        } else if (depth >= 1024) {
            depth = 1023;
        }
        D_800B5248.depth = depth;
        while (p != NULL) {
            Particle* next = p->next;
            s32 life = p->life;
            s32 sway;
            u32 size;
            if (life > 255) {
                life = 255;
            }
            sway = 63 - (life >> 2);
            b->x = p->x + (sway * (D_8007B03C[(p->swayX * 2) & 0x1FE] * p->swaySizeX) >> 19);
            b->y = p->y + (sway * (D_8007B03C[(p->swayY * 2 + 128) & 0x1FF] * p->swaySizeY) >> 19);
            b->z = p->z;
            /* small, big in the middle of its life, small */
            b->size = life < 128 ? life + 32 : 287 - life;
            if (b->size == 0) {
                b->size = 1;
            }
            size = b->size * src->kind->size;
            b->size = size > 0xFFFE ? 0xFFFE : size;
            b->picture = ((life >> 4) + D_80078FEC[7].first) << 12;
            func_8005D970(p->from, p->to, life);
            b->color = func_8005DA3C();
            b++;
            if (++n == BILLBOARDS) {
                b = SCRATCH(0);
                func_80084AF8(b, BILLBOARDS);
                n = 0;
            }
            if (life < p->aging) {
                if (last != NULL) {
                    last->next = next;
                } else {
                    src->first = next;
                }
                func_80011DC4(p);
                D_800B4EF8--;
            } else {
                s32 vx = p->vx;
                s32 vy = p->vy;
                last = p;
                p->x += vx;
                p->y += vy;
                p->vx = vx * p->dragX >> 8;
                p->vy = vy * p->dragY >> 8;
                p->swayX += p->swaySpeedX;
                p->swayY += p->swaySpeedY;
                p->life -= p->aging;
                p->z += p->vz;
            }
            p = next;
        }
        if (n != 0) {
            func_80084AF8(SCRATCH(0), n);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80020B40);
#else
void func_80020798(void);
/* new ones, between where a source was and where it is now */
void func_80020B40(void) {
    s32 i, k;
    func_80084368();
    for (i = 0; i < 16; i++) {
        ParticleSource* src = &D_800B4F08[i];
        if (!src->on) {
            continue;
        }
        if (src->source->flags & 1) {
            src->on = 0;
        } else {
            ParticleKind* kind = src->kind;
            src->timer++;
            if (src->timer == kind->every) {
                s32 x = src->x << 8;
                s32 y = src->y << 8;
                s32 z = src->z << 8;
                s32 dx = ((src->source->x << 8) - x) / kind->count;
                s32 dy = ((src->source->y << 8) - y) / kind->count;
                s32 dz = ((src->source->z << 8) - z) / kind->count;
                src->timer = 0;
                for (k = 0; k < kind->count; k++) {
                    Particle* p;
                    u32 r;
                    if (D_800B4EF8 >= PARTICLES_MOST) {
                        break;
                    }
                    p = func_80011CFC(sizeof(Particle));
                    if (p == NULL) {
                        break;
                    }
                    D_800B4EF8++;
#define RANDOM(MASK) ((MASK) & (r & 0x7FFF))
                    RND_START(r);
                    p->x = kind->x + (x >> 8) + RANDOM(kind->randomX);
                    RND_NEXT(r);
                    p->y = kind->y + (y >> 8) + RANDOM(kind->randomY);
                    RND_NEXT(r);
                    p->z = kind->z + (z >> 8) + RANDOM(kind->randomZ);
                    RND_NEXT(r);
                    p->life = kind->life + RANDOM(kind->randomLife);
                    RND_NEXT(r);
                    p->aging = kind->aging + RANDOM(kind->randomAging);
                    RND_NEXT(r);
                    p->swayX = kind->sway[0] + RANDOM(kind->randomSway[0]);
                    RND_NEXT(r);
                    p->swayY = kind->sway[1] + RANDOM(kind->randomSway[1]);
                    RND_NEXT(r);
                    p->swaySpeedX = kind->sway[2] + RANDOM(kind->randomSway[2]);
                    RND_NEXT(r);
                    p->swaySpeedY = kind->sway[3] + RANDOM(kind->randomSway[3]);
                    RND_NEXT(r);
                    p->swaySizeX = kind->sway[4] + RANDOM(kind->randomSway[4]);
                    RND_NEXT(r);
                    p->swaySizeY = kind->sway[5] + RANDOM(kind->randomSway[5]);
                    RND_NEXT(r);
                    p->unkC = kind->size + RANDOM(kind->randomSize);
                    RND_NEXT(r);
                    p->vz = kind->vz + RANDOM(kind->randomVz);
                    RND_NEXT(r);
                    RND_END(r);
                    p->vx = src->vx;
                    p->vy = src->vy;
                    p->dragX = kind->dragX;
                    p->dragY = kind->dragY;
                    p->from = kind->from;
                    p->to = kind->to;
                    kind->sway[0] += kind->turnX;
                    kind->sway[1] += kind->turnY;
                    x += dx;
                    y += dy;
                    z += dz;
                    p->next = src->first;
                    src->first = p;
                }
            }
            src->x = src->source->x;
            src->y = src->source->y;
            src->z = src->source->z;
        }
        if (src->flags & 4) {
            src->on = 0;
        }
    }
    func_80020798();
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80021188);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002135C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80021378);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002138C);
#else
typedef struct {
    s32 id;
    s32 unk4[12];
} Unk800B546C; /* size = 0x34 */
extern Unk800B546C D_800B546C[16];
extern u32 D_800B57AC; /* a bit for each that is used */
s32 func_8002138C(s32 id) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if ((D_800B57AC & (1 << i)) && D_800B546C[i].id == id) {
            return 1;
        }
    }
    return 0;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_800213E8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800214FC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002155C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800217C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800218DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80021938);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800219AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80021C70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80021D10);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800220AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800220E8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022108);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002212C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022150);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022174);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022194);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800221B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800221F4);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80022280);
#else
/* Rings that grow, like a wave in water. */
typedef struct {
    /* 0x00 */ s16 x, y, z, pad;
    /* 0x08 */ s32 time, life;
    /* 0x10 */ u32 color;
} Ring; /* size = 0x14 */
extern Ring D_800B58B0[32];
extern u32 D_80078FE8; /* a bit for each that is used */
#define RING_POINTS 16
void func_80022280(void) {
    SVec* const points = SCRATCH(0);
    u32* const xy = SCRATCH(0);
    u32* const colors = SCRATCH(0x80);
    s32 i, k;
    func_80084368();
    for (i = 0; i < 32; i++) {
        Ring* r = &D_800B58B0[i];
        if (!(D_80078FE8 & (1 << i))) {
            continue;
        }
        r->time += D_800B7780 >> 1;
        if (r->time <= r->life) {
            s32 size;
            u32 color;
            u32* ot;
            u32* mode;
            u32* p;
            s32 fade = (r->time << 12) / r->life;
            s32 depth = func_800848A4(r) - 8;
            if ((u32)depth >= 1024) {
                break;
            }
            color = func_8005DA0C(r->color, fade * 2);
            for (k = 0; k < RING_POINTS; k++) {
                colors[k] = func_8005DA0C(color, k * 16);
            }
            size = (r->time * r->life) >> 12;
            for (k = 0; k < RING_POINTS; k++) {
                points[k].x = r->x + (func_80084ADC(k * 256) * size >> 17);
                points[k].y = r->y + (func_80084AD8(k * 256) * size >> 17);
                points[k].z = r->z;
            }
            func_80084448(points, xy, RING_POINTS);
            mode = (u32*)D_80088A08;
            D_80088A08 += 8;
            mode[0] = TAG(1, mode + 2);
            mode[1] = 0xE1000220;
            for (k = 0; k < RING_POINTS; k++) {
                p = (u32*)D_80088A08;
                D_80088A08 += 20;
                p[0] = TAG(4, p + 5);
                p[1] = colors[k] | 0x52000000;
                p[2] = xy[k];
                p[3] = colors[(k + 1) & (RING_POINTS - 1)];
                p[4] = xy[(k + 1) & (RING_POINTS - 1)];
            }
            ot = &D_80088A14[depth];
            p[0] = *ot | 4 << 24;
            *ot = TAG(0, mode);
        } else {
            D_80078FE8 &= ~(1 << i);
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_800225D4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022704);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80022BA0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80023070);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800230B0);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002331C);
#else
/* Pictures that fly: 32, each with a speed of its own and somebody to ask whether it goes on. */
typedef struct Flyer {
    /* 0x00 */ s16 x, y, z;
    /* 0x06 */ u16 flags; /* 1: it is over */
    /* 0x08 */ u32 from, to;
    /* 0x10 */ s32 time;
    /* 0x14 */ s32 size, sizeSpeed; /* << 16 */
    /* 0x1C */ s16 kind, unk1E;
    /* 0x20 */ s32 angle, angleSpeed; /* << 16 */
    /* 0x28 */ s16 vx, vy, vz, unk2E;
    /* 0x30 */ s16 ax, ay, az, unk36;
    /* 0x38 */ s32 (*step)(struct Flyer* f); /* 0: enough */
} Flyer; /* size = 0x3C */
SIZE(Flyer, 0x3C);
extern Flyer D_800B5B40[32];
extern u32 D_8007916C; /* a bit for each that is used */
typedef struct {
    /* 0x00 */ s32 picture;
    /* 0x04 */ s32 life;
    /* 0x08 */ s32 unk8[2];
    /* 0x10 */ s32 speed;
    /* 0x14 */ u16 frames, unk16;
} FlyerKind; /* size = 0x18 */
extern FlyerKind D_80079170[];
void func_8002331C(s32 time) {
    Billboard* b = SCRATCH(0);
    s32 n = 0;
    s32 i;
    func_80084368();
    for (i = 0; i < 32; i++) {
        Flyer* f = &D_800B5B40[i];
        FlyerKind* kind;
        if (!(D_8007916C & (1 << i))) {
            continue;
        }
        kind = &D_80079170[(u16)f->kind];
        f->time += time;
        if (f->time <= kind->life) {
            Picture* picture = &D_80078FEC[kind->picture];
            s32 frame = (f->time * kind->frames * kind->speed + 0x800) >> 16;
            if (frame > kind->frames - 1) {
                frame = kind->frames - 1;
            }
            func_8005D970(f->from, f->to, f->time * kind->speed >> 8);
            f->x += f->vx * time >> 12;
            f->y += f->vy * time >> 12;
            f->z += f->vz * time >> 12;
            f->vx += f->ax * time >> 12;
            f->vy += f->ay * time >> 12;
            f->vz += f->az * time >> 12;
            b->x = f->x;
            b->y = f->y;
            b->z = f->z;
            b->size = f->size >> 16 > 0 ? f->size >> 16 : 1;
            b->color = func_8005DA3C();
            b->picture = (picture->unkE == 0) << 31 | (frame + picture->first) << 12 | ((f->angle >> 16) & 0xFFF);
            b++;
            n++;
            f->angle += f->angleSpeed * time;
            f->size += f->sizeSpeed * time;
            if (f->step != NULL && f->step(f) == 0) {
                D_8007916C &= ~(1 << i);
                f->flags |= 1;
            }
        } else {
            D_8007916C &= ~(1 << i);
            f->flags |= 1;
        }
    }
    if (n != 0) {
        func_80084AF8(SCRATCH(0), n);
    }
}
#endif

void func_80023680(void) {
}

void func_80023688(void) {
}

void func_80023690(void) {
}

void func_80023698(void) {
}

void func_800236A0(void) {
}

void func_800236A8(void) {
}

void func_800236B0(void) {
}

void func_800236B8(void) {
}

void func_800236C0(void) {
}

void func_800236C8(void) {
}

void func_800236D0(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", main);
#else
/* NON_MATCHING: one instruction: the original loads the 4th argument of
 * func_8001164C as a fresh constant (li $a3, 1) where GCC 2.8.1 copies $a2. */
void main(void) {
    func_80060F58();
    func_8001ED34();
    func_80010204();
    EnterCriticalSection();
    func_800616CC(0);
    func_80061840(0);
    InitGeom();
    func_80067F14();
    func_80067174();
    ExitCriticalSection();
    File_Init();
    func_80011ED4();
    func_8001109C();
    func_8001164C(320, 240, 1, 1);
    func_80011CA4();
    func_800141A4();
    D_80088A1C[0] = D_800BBCE4;
    D_80088A1C[1] = D_80088A1C[0] + 0x1B800;
    D_80088A1C[2] = D_80088A1C[1] + 0x1B800;
    func_80023CB0();
    func_800237BC();
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_800237BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80023B30);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80023C7C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80023CB0);

void func_80023DE0(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_80023DE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002401C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80024108);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800241D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80024734);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800247D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80024850);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80024918);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80024D1C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800253D4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800253F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800256A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800256DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002585C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80025AF8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80025B2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026074);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026358);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026498);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800265E0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800266F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026B38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026D84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026F9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80026FA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80027480);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002788C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80027AC0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80027DE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028050);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028238);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028314);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002846C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028858);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028898);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028954);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028998);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028B04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028B40);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028C64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028C74);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028DA8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028E78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80028EE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002995C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029974);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029980);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800299E8);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80029A14);
#else
extern Matrix D_800B7740; /* the camera's */
extern Skeleton* D_800B6EA8;
extern Model* D_800B6EAC;
extern Model* D_800B6EB0;
extern s32 D_80059AC4;
extern struct { s16 unk0, light, unk4[4]; } D_80077A58[];
extern struct { u32 color; s32 unk4; } D_800792FC[];
s32 func_80058D28(s32 x, s32 y, s32 z, s32 radius); /* is it out of sight? */
void func_8002F654(Skeleton* s, Matrix* at);
void func_80059084(Skeleton* s, Matrix* at);        /* the bones' matrices */
void func_80058D98(s32* at);
u32 func_80057A24(u32 color, u32 light);
struct Hero* func_8004C144(void);
s32 func_8002ABD8(Body* b, s32 kind);
void* func_800838E4(ModelPart* part, void* packets, u32* ot, Matrix* m);
struct Hero {
    /* 0x00 */ s32 unk0[12];
    /* 0x30 */ u32 color;
    /* 0x34 */ s16 unk34[5];
    /* 0x3E */ s16 lit;
};
void func_80029A14(Skeleton* s, Matrix* at) {
    u32* const color = SCRATCH(0);
    s16* const depth = SCRATCH(4);
    u32 own = 0;
    s32 bone = 0;
    s32 i;
    ModelPart* part;
    s->drawn = 0;
    if (s->flags < 0) {
        func_8002F654(s, at);
    }
    if (func_80058D28(at->t[0] - D_800B7740.t[0], at->t[1] - D_800B7740.t[1], at->t[2] - D_800B7740.t[2],
                      ((Model*)ADDR24(s->model))->radius)) {
        s->bones->t[0] = at->t[0];
        s->bones->t[1] = at->t[1];
        s->bones->t[2] = at->t[2];
        return;
    }
    D_800B6EA8 = s;
    D_800B6EAC = ADDR24(s->model);
    D_800B6EB0 = D_800B6EAC;
    if (!(s->flags & 0x80000000)) {
        func_80059084(s, at);
        s->drawn = -1;
    }
    if (D_800B6AD4 == 4 && ((void**)D_8009A9A0->unk1C)[3] == s->body->unk4) {
        D_80059AC4 = -192;
    } else {
        D_80059AC4 = D_80077A58[D_800B6AD4].light;
    }
    func_80058D98(s->bones->t);
    *(s32*)SCRATCH(8) = 0;
    if (s->body->actor != NULL) {
        *color = s->body->actor->color;
    } else {
        struct Hero* hero = func_8004C144();
        u32 c = hero->color;
        if (hero->lit != 0) {
            own = c;
            c = func_80057A24(own, D_800792FC[D_800B6AD4].color);
            bone = func_8002ABD8(s->body, 1);
        }
        *color = c;
    }
    for (i = 0; i < D_800B6EAC->boneCount; i++) {
        s32 n = D_800B6EAC->bones[i].part;
        if ((own != 0 && i == bone) || n == -1 || ((D_800B6EA8->flags >> i) & 1) || ((D_800B6EA8->hidden >> i) & 1)) {
            continue;
        }
        part = &D_800B6EB0->parts[n];
        if (D_80088A2C - D_80088A08 < (part->points + part->quads * 5) * 8) {
            break;
        }
        D_80088A08 = func_800838E4(part, D_80088A08, D_80088A14 + 2, &D_800B6EA8->bones[i]);
    }
    if (own != 0) {
        part = &D_800B6EB0->parts[D_800B6EAC->bones[bone].part];
        if (D_80088A2C - D_80088A08 >= (part->points + part->quads * 5) * 8) {
            *color = own;
            *depth -= 20;
            D_80088A08 = func_800838E4(part, D_80088A08, D_80088A14 + 2, &D_800B6EA8->bones[bone]);
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029E64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029F10);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80029FC4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A1A0);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A37C);
#else
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ AnimState* anim;
    /* 0x08 */ s32 unk8[2];
    /* 0x10 */ s32 flags;
} Unk8002A37C_0;
typedef struct {
    /* 0x00 */ u8 unk0[0x3A];
    /* 0x3A */ s16 count;
    /* 0x3C */ AnimSounds* sounds;
} Unk8002A37C_4;
typedef struct {
    /* 0x00 */ Unk8002A37C_0* unk0;
    /* 0x04 */ Unk8002A37C_4* unk4;
    /* 0x08 */ s16 unk8[5];
    /* 0x12 */ s16 channel; /* the sound that plays; -1: none */
    /* 0x14 */ s16 unk14[6];
    /* 0x20 */ s16 at[4];
} Unk8002A37C;
void func_8002E5E0(void* sound, s16* owner, s16* at);
void func_8002A37C(Unk8002A37C* obj, s32 n, s32 step) {
    AnimTrack* track = &obj->unk0->anim->tracks[n];
    AnimSeq* anim = track->anim;
    s32 i, k;
    for (i = 0; i < obj->unk4->count; i++) {
        AnimSounds* list = &obj->unk4->sounds[i];
        if (list->anim == anim && list->count > 0) {
            s32 from = track->time - step;
            AnimSound* s = list->sounds;
            for (k = 0; k < list->count; k++, s++) {
                s32 key = s->key << 12;
                if (key < track->time && key >= from) {
                    if (s->what & 2) {
                        s16* owner = (s->flags & 0x10) ? &obj->channel : NULL;
                        if (obj->unk0->flags >= 0) {
                            func_8002E5E0(s->sound, owner, obj->at);
                        }
                    }
                    if ((s->what & 1) && obj->channel >= 0) {
                        func_8002E3C8(obj->channel);
                    }
                }
            }
            return;
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A510);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A574);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A814);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002A858);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AA60);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AAC8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AB74);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002ABD8);
#else
/* the model's bone of that kind (0 if there is none) */
s32 func_8002ABD8(Body* b, s32 kind) {
    Model* m = ADDR24(b->skeleton->model);
    s32 i;
    for (i = 0; i < m->boneCount; i++) {
        if (m->bones[i].kind == kind) {
            return i;
        }
    }
    return 0;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AC38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AD18);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002ADA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002ADF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002AE50);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B5F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B6F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B76C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B7B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B7F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B840);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B884);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B8FC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002B950);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002BA78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002BC08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002BD9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002BE64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002BF64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002C464);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002C4E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002C548);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002C6DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002CA5C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002CB74);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002CBE4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D1D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D304);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D400);
#else
/* Something the actors take or meet is over: up to four numbers, a byte each. */
extern u32* D_8009A9A4;
void func_8002D400(u32* what) {
    if (what != NULL) {
        u32* p = ADDR24(what[0]);
        if ((what[0] & 0xFFFFFF) != 0 && (p[0] & 0x40000)) {
            s32 list = p[2];
            s32 i;
            for (i = 0; i < 4; i++) {
                s32 n = list & 0xFF;
                list >>= 8;
                if (n == 0) {
                    break;
                }
                D_8009A9A4[n - 1] |= 0x4000;
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D470);
#else
void func_8002D470(s32 list) {
    s32 i;
    for (i = 0; i < 4; i++) {
        s32 n = list & 0xFF;
        list >>= 8;
        if (n == 0) {
            break;
        }
        D_8009A9A4[n - 1] |= 0x4000;
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D4B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D524);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D58C);
#else
/* What a point stands on or is behind: the level's faces near it, the nearest is kept. */
typedef struct {
    /* 0x00 */ s32 unk0[6];
    /* 0x18 */ s32 distance; /* (negative: behind the face) */
    /* 0x1C */ s32 size;     /* that without its sign */
    /* 0x20 */ s32 behind, nearest;
} FaceHit;
#define FAR_AWAY 0x7FFFFFFF
void func_8005FE28(SVec* at, s32 unused, s32 kind); /* the faces of a part of the level, */
void* func_8005F880(s32 a, s32 b, s32 c);           /* one after the other */
void func_80057398(void* face, FaceHit* hit);
s32 func_8002D748(void* face, SVec* at);
#define ABS(X) ((X) < 0 ? -(X) : (X))
void func_8002D58C(SVec* at, FaceHit* hit) {
    void* face;
    hit->unk0[0] = 0;
    hit->distance = FAR_AWAY;
    hit->size = FAR_AWAY;
    hit->nearest = FAR_AWAY;
    hit->behind = FAR_AWAY;
    func_8005FE28(at, 0, 0);
    while ((face = func_8005F880(9, 0, 0)) != NULL) {
        s32 d = func_8002D748(face, at);
        s32 size = ABS(d);
        if (d < 0 && size < ABS(hit->behind)) {
            hit->behind = d;
        }
        if (size < ABS(hit->nearest) && d < 0x100) {
            hit->nearest = d;
        }
        if ((hit->size > 64 && size < hit->size && d < 0x100) || (d < 64 && hit->distance < d)) {
            func_80057398(face, hit);
            hit->distance = d;
            hit->size = size;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D748);
#else
s32 func_8005A09C(SVec* at, void* face); /* is the point over the face? */
s32 func_8005A1B0(void);                 /* and how far from it */
s32 func_8002D748(void* face, SVec* at) {
    if (func_8005A09C(at, face) == 0) {
        return FAR_AWAY;
    }
    return func_8005A1B0();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D788);
#else
s32 func_80057418(SVec* a, SVec* b, s32 c, s32 d, s32 e, s32 f, s32 g);
/* how far from one place to the other, if there is a way */
static s32 are_near(SVec* a, SVec* b) {
    s16 dx = a->x - b->x;
    s16 dy = a->y - b->y;
    s16 dz = a->z - b->z;
    return ABS(dx) < 0x4000 && ABS(dy) < 0x4000 && ABS(dz) < 0x4000;
}
s32 func_8002D788(SVec* a, SVec* b) {
    if (!are_near(a, b)) {
        return FAR_AWAY;
    }
    return func_80057418(a, b, 0, 1, 0, 3, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D878);
#else
s32 func_8002D878(SVec* a, SVec* b) {
    if (!are_near(a, b)) {
        return FAR_AWAY;
    }
    return func_80057418(a, b, 0, 1, 18, 3, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D96C);
#else
#define VOICE_VOLUME_MOST 14417
s32 func_8002D96C(s32 volume) {
    u32 v = (u32)(volume * D_80077B3C) >> 2;
    return v > VOICE_VOLUME_MOST ? VOICE_VOLUME_MOST : v;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D99C);
#else
/* the sound's number in the bank (0x8000: by the level's list) */
s32 func_8002D99C(s32 id) {
    if (id & 0x8000) {
        return D_8009A9A0->soundIds[id & 0x7FFF];
    }
    return id;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002D9D8);
#else
s32 func_8002DAA4(void);
s32 func_8002DAF8(void);
s32 func_8002DB34(void);
s32 func_8002DB98(void);
s32 func_8002DBD8(void);
void func_80012778(void);
void func_8001C808(void);
/* the sound's part of what the main loop tells everybody */
s32 func_8002D9D8(s32 what) {
    s32 r = 2;
    switch (what) {
    case 1:
        r = func_8002DAA4();
        break;
    case 2:
        r = func_8002DAF8();
        break;
    case 5:
        r = func_8002DB34();
        break;
    case 6:
        r = func_8002DB98();
        break;
    case 8:
    case 9:
        r = 0;
        break;
    case 13:
        r = 0;
        if (D_8007A0F4 == 1) {
            r = func_8002DBD8();
        }
        func_80012778();
        func_8001C808();
        break;
    }
    return r;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DAA4);
#else
extern s32 D_8007A0E4;
void func_8002DCC8(void);
s32 func_8002DAA4(void) {
    if (D_8007A0F4 == 1) {
        return 1;
    }
    D_8007A0E4 = -1;
    func_8002DCC8();
    D_8007A0F4 = 1;
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DAF8);
#else
void func_8002E460(void);
s32 func_8002DAF8(void) {
    if (D_8007A0F4 != 0) {
        func_8002E460();
        D_8007A0F4 = 0;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DB34);
#else
extern s32 D_8007A0EC; /* a level's sounds are to be heard */
s32 func_8002DC30(void);
void func_8002DC74(s16* at);
void func_800129B8(s32 a);
s32 func_8002DB34(void) {
    if (D_8007A0F4 != 0) {
        func_8002DCC8();
        if (func_8002DC30() == 0) {
            func_8002DC74(D_8007A08C->at);
            func_800129B8(0);
            return 0;
        }
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DB98);
#else
s32 func_8002DB98(void) {
    if (D_8007A0F4 != 0) {
        func_8002E460();
        D_8007A0EC = 0;
        return 0;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DBD8);
#else
extern s32 D_8007A0EC;
void func_8002E658(void);
void func_8002EA8C(void);
void func_8002E68C(s32 voice);
/* the sounds, each frame (the first six voices are the music's) */
s32 func_8002DBD8(void) {
    s32 i;
    if (D_8007A0EC == 1) {
        func_8002E658();
        func_8002EA8C();
    }
    for (i = 6; i < 24; i++) {
        func_8002E68C(i);
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DC30);
#else
s32 func_8002DC30(void) {
    if (D_8007A0F4 != 0) {
        func_8002E460();
        D_8007A0EC = 1;
        return 0;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DC74);
#else
/* sounds are heard from there */
void func_8002DC74(s16* at) {
    D_800B7024.source = at;
    D_800B7024.unkC = D_8007A08C->unk1C;
    if (at != NULL) {
        D_800B7024.x = at[0];
        D_800B7024.y = at[1];
        D_800B7024.z = at[2];
    } else {
        D_800B7024.x = 0;
        D_800B7024.y = 0;
        D_800B7024.z = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DCC8);
#else
void func_8001290C(void);
#define VOICES 24
#define FIRST_VOICE 6 /* (those before it are the music's) */
void func_8002DCC8(void) {
    s32 i;
    func_8001290C();
    for (i = FIRST_VOICE; i < VOICES; i++) {
        SndChannel* ch = &D_800B70C0[i];
        func_8002E3C8(i);
        ch->unk0 = 0;
        ch->id = 0;
        ch->flags = SND_FREE;
        ch->voice = i;
        ch->volume = 0;
        ch->unk14 = 0;
        ch->range = 0;
        ch->distance = 0;
        ch->x = 0;
        ch->y = 0;
        ch->z = 0;
        ch->unk28 = 0;
        ch->owner = NULL;
        ch->source = NULL;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DE24);
#else
void func_8002DFD0(s32 sound, s16* owner);
s32 func_8002E0E0(SoundDef* def, s16* at);
/* one of the level's sounds; the owner gets its channel */
void func_8002DE24(s32 sound, s16* owner, s16* at, s32 what) {
    if (sound > 0 && sound < D_8009A9A0->soundCount) {
        SoundDef* def = &D_8009A9A0->sounds[sound];
        if (def->flags & (SND_SPEECH | SND_MUSIC)) {
            func_8002DFD0(sound, owner);
        } else {
            s32 voice = func_8002E0E0(def, at);
            if (voice >= FIRST_VOICE) {
                if (what == 16) {
                    D_800B70C0[voice].flags |= 0x100000;
                }
                D_800B70C0[voice].owner = owner;
                if (owner != NULL) {
                    *owner = voice;
                }
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DF5C);
#else
void func_8002DF5C(s32 sound, s16* owner, s16* at) {
    if (D_8009A9A0->sounds[sound].flags & 1) {
        at = NULL;
    }
    func_8002DE24(sound, owner, at, 16);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DFB0);
#else
void func_8002DFB0(s32 sound, s16* owner, s16* at) {
    func_8002DE24(sound, owner, at, 1);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002DFD0);
#else
extern s32 D_8007A0D4, D_8007A0D8; /* the last piece of music: its track, its number */
extern s32 D_8007A0DC, D_8007A0E0; /* and of speech */
extern u8 D_80077B35;              /* music on (options) */
void func_80013408(s32 id);
void func_8001337C(s32 id);
void func_8002DFD0(s32 sound, s16* owner) {
    if (sound > 0 && sound < D_8009A9A0->soundCount) {
        SoundDef* def = &D_8009A9A0->sounds[sound];
        if (def->flags & SND_SPEECH) {
            if (D_8007A0DC != def->track && D_80077B35 != 0) {
                D_8007A0DC = def->track;
                D_8007A0E0 = def->id;
                *owner = 1;
                func_80013408(def->id);
            }
        } else if (def->flags & SND_MUSIC) {
            if (D_80077B35 == 0) {
                *owner = -1;
            } else if (D_8007A0D4 != def->track) {
                D_8007A0D4 = def->track;
                D_8007A0D8 = def->id;
                *owner = 1;
                func_8001337C(def->id);
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E0E0);
#else
s32 func_8002E9EC(s32 voice, SoundDef* def);
s32 func_8002D96C(s32 volume);
s32 func_8002D99C(s32 id);
s32 func_80012418(s32 id, s32 volume, s32 c, s32 d, s32 voice);
/* a sound begins, on a channel that is free: which one; -1: none, or it is too far away */
s32 func_8002E0E0(SoundDef* def, s16* at) {
    s32 fixed = 0;
    s32 found = -1;
    s32 id = def->id;
    s32 i;
    if (D_8007A0F4 == 0) {
        return -1;
    }
    if (at != NULL) {
        s32 dx = at[0] - D_800B7024.x;
        s32 dy = at[1] - D_800B7024.y;
        s32 dz = at[2] - D_800B7024.z;
        if (def->range * def->range < dx * dx + dy * dy + dz * dz) {
            return -1;
        }
    }
    if (id == -1) {
        return -1;
    }
    id = func_8002D99C(id);
    if (def->flags & SND_ONCE) {
        for (i = FIRST_VOICE; i < VOICES; i++) {
            if (D_800B70C0[i].id == id) {
                return -1;
            }
        }
    }
    if ((def->flags & (SND_FADES | SND_FIXED)) == SND_FIXED) {
        fixed = 1;
    }
    for (i = FIRST_VOICE; i < VOICES; i++) {
        SndChannel* ch = &D_800B70C0[i];
        if (func_8002E984(i) == 2 && ch->id != -1) {
            func_8002E42C(ch);
        }
        if (ch->flags & SND_FREE) {
            s32 volume;
            ch->id = id;
            ch->source = at;
            at = OR_RAM(at);
            ch->x = at[0];
            ch->y = at[1];
            ch->z = at[2];
            if (func_8002E9EC(i, def) == 0) {
                return -1;
            }
            volume = 0;
            if (!(ch->flags & SND_FADES)) {
                volume = func_8002D96C(ch->volume);
            }
            i = func_80012418(def->id, volume, 0, 0, i);
            if (i == VOICES) {
                return -1;
            }
            func_8002E718(i, 1);
            found = i;
            break;
        }
    }
    if (fixed == 1) {
        D_800B70C0[found].flags |= SND_FIXED;
    }
    return found;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E3C8);
#else
void func_800128B4(s32 voice);
/* silence */
void func_8002E3C8(s32 voice) {
    if ((u32)voice < VOICES) {
        SndChannel* ch = &D_800B70C0[voice];
        func_800128B4(voice);
        if (ch->id != 0) {
            func_8002E42C(ch);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E42C);
#else
/* the channel is free */
void func_8002E42C(SndChannel* ch) {
    if (ch->owner != NULL) {
        *ch->owner = -1;
        ch->owner = NULL;
    }
    ch->id = -1;
    ch->source = NULL;
    ch->flags = 0x80000;
    ch->distance = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E460);
#else
void func_8002E460(void) {
    s32 i;
    func_8001290C();
    for (i = FIRST_VOICE; i < VOICES; i++) {
        func_8002E3C8(i);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E49C);
#else
/* for the next sound that is made up (SND_OWN_VOLUME): 0 how loud, 3 how far it is heard */
extern s32 D_8007A0C0, D_8007A0C4, D_8007A0C8, D_8007A0CC;
void func_8002E49C(s32 what, s32 value) {
    switch (what) {
    case 0:
        D_8007A0C0 = value;
        break;
    case 1:
        D_8007A0C4 = value;
        break;
    case 2:
        D_8007A0C8 = value;
        break;
    case 3:
        D_8007A0CC = value;
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E4F0);
#else
extern SoundDef D_8007A0B0; /* a made up sound's first values */
s32 func_8002E4F0(s32 unused, s32 id, s16* owner, s16* at, s32 flags) {
    if (!(flags & SND_SPEECH) && !(flags & SND_MUSIC)) {
        SoundDef def;
        s32 voice;
        if (D_8007A0F4 == 0) {
            return -1;
        }
        def = D_8007A0B0;
        def.flags = flags;
        if (flags & SND_OWN_VOLUME) {
            def.volume = D_8007A0C0;
            def.range = D_8007A0CC;
        }
        def.id = id & 0xFFFF;
        voice = func_8002E0E0(&def, at);
        if (owner != NULL) {
            *owner = voice;
        }
        if (voice >= 0) {
            D_800B70C0[voice].owner = owner;
            return voice;
        }
    }
    return -1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E5E0);
#else
void func_8002E5E0(void* sound, s16* owner, s16* at) {
    if (D_8007A0F4 != 0) {
        s32 voice = func_8002E0E0(sound, at);
        if (owner != NULL) {
            *owner = voice;
        }
        if (voice >= 0) {
            D_800B70C0[voice].owner = owner;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E658);
#else
void func_8002E658(void) {
    D_800B7024.x = D_800B7024.source[0];
    D_800B7024.y = D_800B7024.source[1];
    D_800B7024.z = D_800B7024.source[2];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E68C);
#else
void func_8002E68C(s32 voice) {
    switch (func_8002E984(voice)) {
    case 4:
        func_8002E718(voice, 0);
        break;
    case 2:
        if (D_800B70C0[voice].id != -1) {
            func_8002E42C(&D_800B70C0[voice]);
        }
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E718);
#else
/* where the sound is now, and how loud; 1: too far away, it is stopped */
s32 func_8002E718(s32 voice, s32 moved) {
    s32 dx, dy;
    u32 range;
    if (D_800B70C0[voice].source != NULL) {
        if (!(D_800B70C0[voice].flags & SND_FIXED) || moved) {
            D_800B70C0[voice].x = D_800B70C0[voice].source[0];
            D_800B70C0[voice].y = D_800B70C0[voice].source[1];
            D_800B70C0[voice].z = D_800B70C0[voice].source[2];
        }
        dx = D_800B70C0[voice].x - D_800B7024.x;
        dy = D_800B70C0[voice].y - D_800B7024.y;
        range = D_800B70C0[voice].range;
        D_800B70C0[voice].distance = SquareRoot0(dx * dx + dy * dy);
        if (range < D_800B70C0[voice].distance) {
            func_8002E3C8(voice);
            return 1;
        }
    }
    func_8002E88C(voice, &D_800B70C0[voice].x, &D_800B7024.x);
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E88C);
#else
void func_8002EA54(s32 voice);
/* how loud a sound is by its distance; it is let go when its voice is done */
void func_8002E88C(s32 voice, s16* at, s16* listener) {
    if (D_800B70C0[voice].flags & 2) {
        SpuVolume volume;
        u32 loud = D_800B70C0[voice].range - D_800B70C0[voice].distance;
        if (loud > D_800B70C0[voice].range) {
            loud = 0;
        } else {
            loud = (loud << 14) / D_800B70C0[voice].range;
        }
        loud = loud * D_80077B3C >> 8;
        if (loud > 14417) {
            loud = 14417;
        }
        volume.left = loud;
        volume.right = loud;
        func_800126A8(voice, &volume);
    }
    switch (func_8002E984(voice)) {
    case 4:
    case 8:
        break;
    default:
        func_8002EA54(voice);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E984);
#else
/* what a channel is at: 2 it plays, 4 its voice is done, 8 done and it goes on */
s32 func_8002E984(s32 voice) {
    if (!func_8001289C(voice)) {
        return 2;
    }
    return (D_800B70C0[voice].flags & SND_LOOPS) ? 8 : 4;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002E9EC);
#else
/* the channel gets the sound's values */
s32 func_8002E9EC(s32 voice, SoundDef* def) {
    SndChannel* ch = &D_800B70C0[voice];
    ch->unk0 = voice;
    ch->flags = def->flags & ~4 & ~SND_FREE;
    ch->id = def->id;
    ch->volume = def->volume;
    ch->range = def->range;
    ch->distance = 0;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EA54);
#else
void func_8002EA54(s32 voice) {
    SndChannel* ch = &D_800B70C0[voice];
    ch->unk0 = voice;
    ch->flags |= 0x20000;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EA8C);
#else
void func_8002DE24(s32 sound, s16* owner, s16* at, s32 what);
/* the level's own sounds: each now and then, if its place is not too far away */
void func_8002EA8C(void) {
    SVec here;
    Emitter* e = D_8009A9A0->emitters;
    s32 count = D_8009A9A0->emitterCount;
    s32 i;
    here.x = D_800B7024.x;
    here.y = D_800B7024.y;
    here.z = D_800B7024.z;
    for (i = 0; i < count; i++, e++) {
        s32 now, dx, dy, dz;
        SoundDef* s;
        if (!e->on) {
            continue;
        }
        now = D_8009A9A0->time;
        if (now < e->next) {
            continue;
        }
        e->next = now + e->every;
        if (e->random != 0) {
            e->next += ((rand() & 0xFFF) * e->random) >> 12;
        }
        s = &D_8009A9A0->sounds[e->sound];
        if (e->channel >= 0) {
            continue;
        }
        dx = (s16)(here.x - e->x);
        dy = (s16)(here.y - e->y);
        dz = (s16)(here.z - e->z);
        if (s->range < (dx < 0 ? -dx : dx) || s->range < (dz < 0 ? -dz : dz) || s->range < (dy < 0 ? -dy : dy)) {
            continue;
        }
        dx = e->x - D_800B7024.x;
        dy = e->y - D_800B7024.y;
        dz = e->z - D_800B7024.z;
        if ((u32)(dx * dx + dy * dy + dz * dz) < (u32)(s->range * s->range)) {
            s->flags |= 2;
            func_8002DE24(e->sound, &e->channel, &e->x, 2);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002ECE8);
#else
s32 func_8002E4F0(s32 unused, s32 id, s16* owner, s16* at, s32 flags);
void func_8002ECE8(s32 id, s32 flags) {
    if (D_8007A0F4 != 0) {
        func_8002E4F0(-1, func_8002D99C(id) & 0xFFFF, NULL, NULL, flags);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002ED40);
#else
void func_8002E49C(s32 what, s32 value);
/* a sound of the menus', that loud */
s32 func_8002ED40(s32 id, s32 volume, s32 flags) {
    s32 voice;
    if (D_8007A0F4 == 0) {
        return -1;
    }
    func_8002E49C(0, volume);
    voice = func_8002E4F0(-1, id & 0xFFFF, NULL, NULL, flags | SND_OWN_VOLUME);
    func_8002E49C(0, 204);
    return voice;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EDB8);
#else
/* a place's sound is on, or off again */
void func_8002EDB8(Emitter* e) {
    if (e != NULL && !e->on && D_8009A9A0 != NULL) {
        e->on = 1;
        e->next = D_8009A9A0->time;
        if (e->random != 0) {
            e->next += ((rand() & 0xFFF) * e->random) >> 12;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EE3C);
#else
void func_8002EE3C(Emitter* e) {
    if (e != NULL) {
        e->on = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EE50);
#else
void func_8002EDB8(Emitter* e);
void func_8002EE3C(Emitter* e);
void func_8002EE50(s32 n, s32 on) {
    if (D_8009A9A0 != NULL && D_8009A9A0->emitters != NULL && n >= 0 && n < D_8009A9A0->emitterCount) {
        if (on) {
            func_8002EDB8(&D_8009A9A0->emitters[n]);
        } else {
            func_8002EE3C(&D_8009A9A0->emitters[n]);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EEC4);
#else
s32 func_8002EEC4(s32 sound) {
    if (sound > 0 && sound < D_8009A9A0->soundCount) {
        return (D_8009A9A0->sounds[sound].flags & 16) != 0;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EF0C);
#else
void func_8001271C(s32 voice, SpuVolume* volume);
extern SpuVolume D_800B705C[VOICES - FIRST_VOICE];
/* silent for a while (a menu), and as loud as before */
void func_8002EF0C(void) {
    SpuVolume none;
    u32 i;
    none.left = 0;
    none.right = 0;
    for (i = FIRST_VOICE; i < VOICES; i++) {
        func_8001271C(i, &D_800B705C[i - FIRST_VOICE]);
        func_800126A8(i, &none);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EF70);
#else
void func_8002EF70(void) {
    u32 i;
    for (i = FIRST_VOICE; i < VOICES; i++) {
        func_800126A8(i, &D_800B705C[i - FIRST_VOICE]);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EFC0);
#else
/* What light swords leave behind: the last places of an edge on the screen, each darker than the one before. */
typedef struct {
    /* 0x00 */ u32* face; /* the edge's */
    /* 0x04 */ s32 seen;  /* in this frame */
    /* 0x08 */ u32 points[8][2];
    /* 0x48 */ s32 at, count;
} Streak; /* size = 0x50 */
SIZE(Streak, 0x50);
extern Streak D_800B75FC[4];
/* the edges that were drawn (func_800838E4) */
typedef struct {
    u32* face;
    u32* packet;
} StreakEdge;
extern StreakEdge D_800B75D8[4];
void func_8002EFC0(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        D_800B75FC[i].face = NULL;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002EFE8);
#else
#define COLOR_DARKER(C) ((((C) >> 3 & 0x1F1F1F) + ((C) >> 1 & 0x7F7F7F)) | ((C) & 0xFF000000))
void func_8002EFE8(void) {
    StreakEdge* e;
    s32 i, k;
    for (e = D_800B75D8; e->face != NULL; e++) {
        s32 n = -1;
        for (i = 0; i < 4 && n == -1; i++) {
            if (D_800B75FC[i].face == e->face) {
                n = i;
            }
        }
        for (i = 0; i < 4 && n == -1; i++) {
            if (D_800B75FC[i].face == NULL) {
                D_800B75FC[i].count = 0;
                D_800B75FC[i].face = e->face;
                n = i;
            }
        }
        if (n >= 0) {
            Streak* s = &D_800B75FC[n];
            u32* edge = e->packet;
            u32 color = e->face[-1];
            s32 at;
            s->seen = 1;
            if (s->count < 8) {
                s->count++;
            }
            s->at = (s->at + 1) % 8;
            s->points[s->at][0] = edge[5];
            s->points[s->at][1] = edge[7];
            at = s->at;
            for (k = 1; k < s->count; k++) {
                s32 before = (at + 7) % 8;
                u32* p = (u32*)D_80088A08;
                if ((u32)(D_80088A2C - (u8*)p) < 37) {
                    break;
                }
                D_80088A08 += 36;
                ((u8*)p)[3] = 8;
                ((u8*)p)[7] = 0x38;
                p[1] = color; /* (the code is in the face's color) */
                p[5] = color;
                p[2] = s->points[at][0];
                p[6] = s->points[at][1];
                p[4] = s->points[before][0];
                p[8] = s->points[before][1];
                color = COLOR_DARKER(color);
                p[3] = color;
                p[7] = color;
                p[0] = (p[0] & 0xFF000000) | (edge[0] & 0xFFFFFF);
                edge[0] = (edge[0] & 0xFF000000) | ((u32)p & 0xFFFFFF);
                at = before;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        D_800B75D8[i].face = NULL;
        if (D_800B75FC[i].seen) {
            D_800B75FC[i].seen = 0;
        } else {
            D_800B75FC[i].face = NULL;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002F340);
#else
void func_800214FC(Body* b);
void func_800201C4(SVec* at, s32 b, s32 c, s32 d, s32 e);
void func_8001FD00(s32 kind, SVec* at, s32 c, s32 d, s32 e, s32 f, s32 g, u32 color, u32 color2, s32 h);
/* A piece's place while it falls: the matrix's translation has the place (low) and the speed (high) of each axis; the
 * word that is over in the rotation, how it turns: three times 5 bits, or 0x8000 and what is left of a last turn. */
#define PIECE(SPEED, AT) ((SPEED) << 16 | ((AT) & 0xFFFF))
/* it comes apart (or is whole again) */
void func_8002F340(Skeleton* s) {
    Model* model = ADDR24(s->model);
    SVec v;
    s16 i;
    func_800214FC(s->body);
    v.x = s->bones[0].t[0];
    v.y = s->bones[0].t[1];
    v.z = s->bones[0].t[2] + 80;
    if (model->flags & 1) {
        func_800201C4(&v, 64, 0x640, 0, rand() & 1);
        func_8001FD00(6, &v, 18, 1, 0x100, 1, 1, 0x80FFD0, 0x40FFD0, 0x7D0);
        func_8002E49C(3, 0x1400);
        func_8002E49C(0, 255);
        func_8002E4F0(-1, 0x8116, NULL, &v.x, 0x822);
    }
    if (s->flags >= 0) {
        for (i = 1; i < model->boneCount; i++) {
            if (model->bones[i].part >= 0) {
                Matrix* m = &s->bones[i];
                s32 x = (s16)m->t[0];
                s32 y = (s16)m->t[1];
                s32 z = (s16)m->t[2];
                s32 a, b;
                v.x = rand() >> 8;
                v.y = rand() >> 8;
                v.z = (rand() >> 9) + 0x180;
                if (v.z & 1) {
                    v.x = -v.x;
                }
                if (v.z & 2) {
                    v.y = -v.y;
                }
                m->t[0] = PIECE(v.x, x + (v.x >> 4));
                m->t[1] = PIECE(v.y, y + (v.y >> 4));
                m->t[2] = PIECE(v.z, z + (v.z >> 4));
                a = rand() * 64 >> 16;
                b = rand() * 64 >> 16;
                m->turn = a | b * 32 | (rand() * 64 >> 16) * 1024;
            }
        }
        s->flags |= SKEL_IN_PIECES | SKEL_FALLS;
    } else {
        s->flags &= ~(SKEL_IN_PIECES | SKEL_FALLS);
    }
    s->drawn = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002F654);
#else
void func_80059AC8(Matrix* m, SVec* angles); /* a rotation */
void func_80059AD4(Matrix* m, SVec* angles, Vec3* t);
void func_80059C04(Matrix* to, Matrix* a, Matrix* b); /* a * b */
#define SLOWER(V) ((V) - ((V) > 0 ? 5 : -5))
/* the pieces fall a frame long, on a floor at `at`'s height */
void func_8002F654(Skeleton* s, Matrix* at) {
    Model* model = ADDR24(s->model);
    s16 floor = at->t[2];
    s32 moves = 0;
    s16 i;
    if (s->flags & SKEL_FALLS) {
        for (i = 1; i < model->boneCount; i++) {
            Matrix turn;
            SVec angles, v;
            Vec3 none;
            Matrix* m = &s->bones[i];
            s16 x, y, z, turning;
            if (model->bones[i].part < 0) {
                continue;
            }
            angles.y = m->turn;
            if (m->turn & 0x8000) {
                if (m->turn & 0x7FFF) {
                    angles.y -= 16;
                    m->turn = angles.y;
                }
                angles.x = 0;
                angles.z = 0;
                angles.y = (angles.y & 0x7FFF) >> 1;
            } else {
                u16 t = m->turn;
                angles.x = (s16)(t << 11) >> 7;
                angles.y = (s16)(t << 6) >> 7;
                angles.z = (s16)(t << 1) >> 7;
            }
            x = m->t[0];
            y = m->t[1];
            z = m->t[2];
            v.x = m->t[0] >> 16;
            v.y = m->t[1] >> 16;
            v.z = m->t[2] >> 16;
            v.x = ABS(v.x) - 5 <= 0 ? 0 : SLOWER(v.x);
            v.y = ABS(v.y) - 5 <= 0 ? 0 : SLOWER(v.y);
            v.z -= 40;
            if (z == floor) {
                v.z = 0;
            }
            z += v.z >> 4;
            x += v.x >> 4;
            y += v.y >> 4;
            if (floor >= z && v.z != 0) {
                /* it bounces, half as fast, */
                s32 up = -v.z >> 1;
                z = ((floor - z) >> 1) + floor;
                v.z = up;
                if (up == 0) {
                    z = floor;
                }
                if (!(m->turn & 0x8000)) {
                    /* and lies flat from now on */
                    angles.x = 0x400;
                    angles.y = 0;
                    angles.z = 0;
                    func_80059AC8(m, &angles);
                    angles.x = 0;
                    m->turn = (rand() >> 9) * 16 | 0x8000;
                }
            }
            none.x = 0;
            none.y = 0;
            none.z = 0;
            turning = m->turn;
            func_80059AD4(&turn, &angles, &none);
            func_80059C04(m, &turn, m);
            m->turn = turning;
            m->t[0] = PIECE(v.x, x);
            m->t[1] = PIECE(v.y, y);
            m->t[2] = PIECE(v.z, z);
            moves = (s16)(moves | v.x | v.y | v.z | (m->turn & 0x7FFF));
        }
    }
    if (moves == 0) {
        s->flags &= ~SKEL_FALLS;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FA44);
#else
/* the rotation the other way round */
void func_8002FA44(Matrix* m) {
    Matrix n;
    n.m[0][0] = m->m[0][0];
    n.m[0][1] = m->m[1][0];
    n.m[0][2] = m->m[2][0];
    n.m[1][0] = m->m[0][1];
    n.m[1][1] = m->m[1][1];
    n.m[1][2] = m->m[2][1];
    n.m[2][0] = m->m[0][2];
    n.m[2][1] = m->m[1][2];
    n.m[2][2] = m->m[2][2];
    n.turn = m->turn;
    n.t[0] = m->t[0];
    n.t[1] = m->t[1];
    n.t[2] = m->t[2];
    *m = n;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FB08);
#else
/* the inverse of a rotation and a move */
void func_8002FB08(Matrix* to, Matrix* m) {
    s32 x, y, z;
    to->m[0][1] = m->m[1][0];
    to->m[0][2] = m->m[2][0];
    to->m[1][2] = m->m[2][1];
    to->m[1][0] = m->m[0][1];
    to->m[2][0] = m->m[0][2];
    to->m[2][1] = m->m[1][2];
    to->m[0][0] = m->m[0][0];
    to->m[1][1] = m->m[1][1];
    to->m[2][2] = m->m[2][2];
    x = m->t[0];
    y = m->t[1];
    z = m->t[2];
    to->t[0] = (-x * m->m[0][0] - y * m->m[0][1] - z * m->m[0][2]) >> 12;
    to->t[1] = (-x * m->m[1][0] - y * m->m[1][1] - z * m->m[1][2]) >> 12;
    to->t[2] = (-x * m->m[2][0] - y * m->m[2][1] - z * m->m[2][2]) >> 12;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FC50);
#else
void func_8002FE68(AnimState* anim, s32 n);
static void anim_init(AnimState* anim, Skeleton* s) {
    u32 i;
    anim->paused = 0;
    anim->skeleton = s;
    for (i = 0; i < 4; i++) {
        anim->tracks[i].anim = NULL;
        *(s32*)&anim->tracks[i].from = 0;
        func_8002FE68(anim, i);
    }
}
AnimState* func_8002FC50(Skeleton* s) {
    AnimState* anim = func_80011CB4(sizeof(AnimState));
    if (anim == NULL) {
        return NULL;
    }
    anim_init(anim, s);
    return anim;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FCDC);
#else
s32 func_8002FCDC(AnimState* anim, Skeleton* s) {
    anim_init(anim, s);
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FD44);
#else
void func_8003039C(AnimState* anim, s32 n);
/* an animation on a track that is free, or fades out: which one (-1: none) */
s32 func_8002FD44(AnimState* anim, AnimSeq* seq, s32 a, s32 b) {
    AnimTrack* track;
    u32 i;
    for (i = 0; i < 4; i++) {
        if (anim->tracks[i].flags == 0) {
            break;
        }
    }
    if (i >= 4) {
        for (i = 0; i < 4; i++) {
            if ((anim->tracks[i].flags & TRACK_FADES_OUT) && !(anim->tracks[i].flags & (TRACK_KEPT | TRACK_STAYS))) {
                func_8002FE68(anim, i);
                break;
            }
        }
        if (i >= 4) {
            return -1;
        }
    }
    track = &anim->tracks[i];
    track->anim = seq;
    track->blend = 0;
    track->unk2 = a;
    track->unk3 = b;
    track->speed = seq->speed;
    track->flags |= TRACK_PLAYS;
    func_8003039C(anim, i);
    return i;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FE68);
#else
void func_8002FE68(AnimState* anim, s32 n) {
    anim->tracks[n].flags = 0;
    anim->tracks[n].anim = NULL;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FE94);
#else
/* blended in, or out, in that time */
void func_8002FE94(AnimState* anim, s32 n, s32 time) {
    AnimTrack* track = &anim->tracks[n];
    track->flags = (track->flags & ~TRACK_FADES_OUT) | TRACK_SHOWS | TRACK_FADES_IN;
    track->blendSpeed = time > 0 ? 0x100000 / time : 0x1000;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FF10);
#else
void func_8002FF10(AnimState* anim, s32 n, s32 time) {
    AnimTrack* track = &anim->tracks[n];
    track->flags &= ~TRACK_FADES_IN;
    if (track->anim != NULL) {
        track->flags |= TRACK_FADES_OUT;
        track->blendSpeed = time > 0 ? 0x100000 / time : 0x1000;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FF9C);
#else
s32 func_8002FF9C(AnimState* anim, s32 n, s32 flags) {
    anim->tracks[n].flags |= flags;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8002FFC8);
#else
void func_8002FFC8(AnimState* anim, s32 n) {
    AnimTrack* track = &anim->tracks[n];
    track->blend = 0x1000;
    track->flags = (track->flags | TRACK_SHOWS) & ~TRACK_STOPS;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80030004);
#else
void func_8002FF10(AnimState* anim, s32 n, s32 time);
/* a track's time goes on; at the animation's end it stops, starts again or is over */
void func_80030004(AnimState* anim, s32 n, s32 step) {
    AnimTrack* track = &anim->tracks[n];
    AnimSeq* seq;
    s32 over = 0;
    if (track->anim == NULL || step == 0) {
        return;
    }
    track->time = track->last + step;
    if (track->marks & MARK_KEY) {
        s32 key = track->key << 12;
        if (track->last < key && track->time >= key) {
            track->marks |= MARK_PASSED;
        }
    }
    seq = track->anim;
    if (track->time >= seq->length << 12) {
        s32 again = -1;
        track->marks |= MARK_ENDED;
        if (track->flags & TRACK_ENDS) {
            over = 1;
        } else if (track->marks & MARK_HOLD) {
        } else if (track->marks & MARK_STOP) {
            track->flags |= TRACK_STOPS;
        } else if (track->marks & MARK_FROM) {
            again = track->from << 12;
        } else if (track->flags & TRACK_STAYS) {
            track->flags |= TRACK_STOPS;
        } else if (track->flags & TRACK_FADES_AT_END) {
            track->time = seq->length << 12;
            func_8002FF10(anim, n, 0x400);
            track->flags |= TRACK_STOPS;
        } else if (!(track->flags & TRACK_HOLDS)) {
            again = track->time - seq->length * (track->time / seq->length & ~0xFFF);
        }
        if (again == -1) {
            track->time = seq->length << 12;
        } else {
            track->time = again;
            if (anim->skeleton != NULL) {
                func_8008470C(track->state, 0, sizeof(track->state));
            }
        }
    }
    if (over) {
        func_8002FE68(anim, n);
    } else {
        track->last = track->time;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80030228);
#else
void func_80030004(AnimState* anim, s32 n, s32 step);
void func_8002FE68(AnimState* anim, s32 n);
/* one of an animation's tracks goes on by a frame's time, and blends in or out; the step it made */
s32 func_80030228(AnimState* anim, s32 time, s32 n, s32 step) {
    AnimTrack* track = &anim->tracks[n];
    if (anim->paused || track->flags == 0) {
        return 0;
    }
    if (!(track->flags & 0x10)) {
        if (step == 0) {
            step = time * track->speed * 2;
        }
        func_80030004(anim, n, step);
    }
    if (track->flags & 4) {
        track->blend += (time * track->blendSpeed) >> 8;
        if (track->blend >= 0x1000) {
            track->blend = 0x1000;
            track->flags &= ~4;
        }
    } else if (track->flags & 8) {
        track->blend -= (time * track->blendSpeed) >> 8;
        if (track->blend <= 0) {
            if (track->flags & 0x100) {
                track->flags = (track->flags & ~8) | 0x10;
            } else {
                func_8002FE68(anim, n);
            }
        }
    }
    return step;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8003039C);
#else
void func_8003039C(AnimState* anim, s32 n) {
    AnimTrack* track = &anim->tracks[n];
    func_8008470C(track->state, 0, sizeof(track->state));
    track->marks &= ~(MARK_ENDED | MARK_PASSED);
    track->time = 0;
    track->last = 0;
    track->flags = TRACK_PLAYS | TRACK_SHOWS;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80030400);
#else
AnimState* func_8002FC50(Skeleton* s);
#define SKEL_HAS_BONES(S) (((u8*)&(S)->model)[3])
Skeleton* func_80030400(Body* body) {
    Skeleton* s = func_80011CB4(sizeof(Skeleton));
    if (s == NULL) {
        return NULL;
    }
    s->anim = func_8002FC50(s);
    if (s->anim == NULL) {
        func_80011DC4(s);
        return NULL;
    }
    SKEL_HAS_BONES(s) = 0;
    s->body = body;
    s->scale = 0x1000;
    return s;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80030474);
#else
s32 func_80030474(Skeleton* s, Model* model) {
    SKEL_HAS_BONES(s) = 1;
    s->model = (s->model & 0xFF000000) | ((u32)model & 0xFFFFFF);
    s->bones = func_80011CFC(model->boneCount * sizeof(Matrix));
    s->unkC = func_80011CB4(model->boneCount * 8);
    if (s->bones == NULL || s->unkC == NULL) {
        return 0;
    }
    s->flags = 0;
    s->hidden = 0;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80030514);
#else
void func_8002FA44(Matrix* m);
void func_8002FB08(Matrix* to, Matrix* m);
extern Matrix D_800B3F44; /* the camera's, for the models */
void func_80030514(Matrix* m) {
    func_8002FB08(&D_800B3F44, m);
    func_8002FA44(&D_800B3F44);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8003054C);
#else
void func_80030580(Skeleton* s);
void func_8003054C(Skeleton* s) {
    if (s != NULL) {
        func_80030580(s);
        func_80011DC4(s);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80030580);
#else
void func_80030580(Skeleton* s) {
    if (SKEL_HAS_BONES(s) == 1) {
        if (s->bones != NULL) {
            func_80011DC4(s->bones);
        }
        if (s->unkC != NULL) {
            func_80011DC4(s->unkC);
        }
    }
    if (s->anim != NULL) {
        func_80011DC4(s->anim);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_800305F8);
#else
extern s32 D_8007788C, D_80077890;
extern s32 D_800B7788; /* vertical blanks since the last frame, */
extern s32 D_80077914; /* and if that is not to be counted */
/* the time a frame stands for */
void func_800305F8(void) {
    s32 blanks;
    if (D_8007788C == 0 && D_80077890 == 0) {
        blanks = D_80077914;
    } else {
        blanks = D_800B7788;
    }
    D_800B7780 = (blanks << 12) / 60;
    D_8009A9A0->time += D_800B7780;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003067C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800306A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800307C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030870);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800308C8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030974);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030A2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030A70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030AC0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030B38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030BB0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030BFC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030C24);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030C44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030C64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030C84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030CA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030D04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030DA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030E60);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030E80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030F8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030F9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030FA8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030FC4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030FD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80030FE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003102C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800310B8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80031100);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800311A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80031658);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80031CF4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80031E2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003251C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80032548);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80032600);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800326B8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003289C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003409C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003462C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003500C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80035048);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80037E0C);
#else
extern s32 D_800B8938; /* how many are made at most, by their kind */
s32 func_80042E0C(void);
s32 func_80037F94(Spawn* s, s32 n, s32 what);
/* the actors that are to be there when the player is near */
void func_80037E0C(void) {
    struct { s32 unk0[8]; s16 x, y, z; }* player = (void*)func_80042E0C();
    s32 i;
    if (player == NULL) {
        return;
    }
    for (i = 0; i < D_8009A9A0->spawnCount; i++) {
        Spawn* s = D_8009A9A0->spawns[i];
        if (!(s->flags & 1) || s->made) {
            continue;
        }
        if (s->radius != 0) {
            s32 dx = s->x - player->x;
            s32 dy = s->y - player->y;
            s32 dz = s->z - player->z;
            if ((dx * dx + dy * dy + dz * dz) >> 12 >= (s->radius * s->radius) >> 12) {
                continue;
            }
        }
        if (D_800B8938 >= s->unk19 && func_80037F94(s, i, -1)) {
            s->made = 1;
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80037F94);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800383F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800385A8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038790);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038928);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038960);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038A60);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038A6C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038B38);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038B4C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038BB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80038FD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800390B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800392CC);

void func_80039534(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003953C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800395C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80039798);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80039B80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80039C9C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80039DF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80039E94);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003A5EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003AB6C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003ABD8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003ACA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003B5F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003BDDC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003E5EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003E61C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003F164);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003F310);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003F5B0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003FE58);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8003FF14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040018);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040800);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040844);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040888);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800408F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040934);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040A44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040A6C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040A90);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040AF4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040B70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040BE4);

void func_80040D08(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_80040D10);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004164C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800417B0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800417F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041818);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041C2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041C64);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041DAC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041DEC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80041E60);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004217C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800421D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800423B0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042848);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004294C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042A34);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042D40);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042DF0);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_80042E0C);
#else
typedef struct {
    /* 0x000 */ s32 unk0[3];
    /* 0x00C */ s32 unkC;
    /* 0x010 */ s32 unk10[20];
    /* 0x060 */ s32* state;
    /* 0x064 */ s32 unk64[119];
    /* 0x240 */ s32 unk240;
} Unk8007A7A8;
extern Unk8007A7A8* D_8007A7A8;
extern s32 D_8007A9B0[];
extern s32 D_8007A90C[];
s32 func_80042E0C(void) {
    if (D_8007A7A8->state == D_8007A9B0 || (D_8007A7A8->state == D_8007A90C && D_8007A7A8->unk240 == 2)) {
        return 0;
    }
    return D_8007A7A8->unkC;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042E58);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80042FA0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043458);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800434D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800435C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800435EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043600);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800437AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043998);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043B70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043CE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043E8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80043F84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044204);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004428C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044394);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800445E8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004479C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044888);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044948);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044A50);

void func_80044B44(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044B4C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044C44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044CB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044E04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80044EB8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800451BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800453F0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004586C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045888);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800459A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045AF4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045BB8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045CAC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045CE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80045E50);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046054);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046244);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004626C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800462E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046458);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046500);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004673C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046950);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80046BCC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004703C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800470C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800471FC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004726C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800472D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800473C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047410);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004749C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047508);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004764C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800477A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047864);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800478D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047BA0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047DCC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80047F90);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048038);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800480AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800481D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048258);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004833C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004837C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800483B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048674);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048744);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048A78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048AC8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048CCC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80048E4C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004913C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049198);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004930C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800494B8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049608);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049688);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049910);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049A08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049A8C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049BA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049D00);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80049DA8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004A4F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004A5D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004A6B8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004A700);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004AB14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004AC80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004ACF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004AF88);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B0BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B1F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B594);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B63C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B6C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B858);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004B9D8);

void func_8004BA44(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BA4C);

void func_8004BACC(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BAD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BB0C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BBF8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BDB0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BE24);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004BECC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C040);

void func_8004C0B4(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C0BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C124);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C144);
#else
extern struct Hero D_800B8448;
struct Hero* func_8004C144(void) {
    return &D_800B8448;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C150);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C168);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C218);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C360);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C3A4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C3E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C490);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C4BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C55C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C5D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C60C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C640);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C658);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C70C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C734);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004C834);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CB54);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CD80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CDFC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CE50);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CE70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CEE4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CF08);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004CF70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004D078);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004D184);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004D4C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004DEC4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004DF20);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004DFDC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E06C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E098);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E0CC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E170);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E1C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E1DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E200);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E238);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E280);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E2AC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E2DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E30C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E330);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E390);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E424);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E44C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E498);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E4F8);

/* the next one of a list (what follows its link), NULL at the end; then it starts again */
typedef struct ListNode {
    struct ListNode* next;
} ListNode;
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ ListNode* first;
    /* 0x08 */ ListNode* at;
} List;
void* func_8004E50C(List* list) {
    ListNode* n = list->at;
    if (n != NULL) {
        list->at = n->next;
        return n + 1;
    }
    list->at = list->first;
    return NULL;
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E53C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E5C4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E67C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E6C8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E6F4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E728);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E74C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E774);

void func_8004E7F0(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E7F8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E8B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E968);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004E9D4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004EB80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004ECE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004ED1C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F280);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F35C);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F428);
#else
void func_8004ED1C(Trigger* t, u32 what);
#define NEAR_TRIGGER(T, DX, DY, DZ) ((T)->radius * (T)->radius >= (DX) * (DX) + (DY) * (DY) + (DZ) * (DZ))
void func_8004F428(void) {
    s32 i;
    for (i = 0; i < D_8009A9A0->triggerCount; i++) {
        Trigger* t = &D_8009A9A0->triggers[i];
        s32 what = t->what;
        if (what == -1) {
            continue;
        }
        if (t->state == 0) {
            if (!(what & 0x8000) &&
                NEAR_TRIGGER(t, t->x - D_8007A08C->x, t->y - D_8007A08C->y, t->z - D_8007A08C->z)) {
                continue;
            }
            t->state = 1;
        } else {
            if ((what & 0x8000) ||
                (t->x - D_8007A08C->x) * (t->x - D_8007A08C->x) + (t->y - D_8007A08C->y) * (t->y - D_8007A08C->y) +
                        (t->z - D_8007A08C->z) * (t->z - D_8007A08C->z) >= t->radius * t->radius) {
                continue;
            }
            func_8004ED1C(t, what);
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F5E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F64C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F6A8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004F708);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FA24);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FBB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FCE8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FEB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FF14);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8004FF78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005001C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005004C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005011C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800501EC);

void func_80050254(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005025C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050298);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050350);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800504DC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005055C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050590);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800505BC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050644);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050814);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800508A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005099C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050BA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050DF0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80050EF8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005139C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800516D8);

void func_80051700(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051708);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800517C8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800518A0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051AE0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051BD8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051DA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051E0C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051E2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051E84);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051EA4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051F10);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80051F80);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80052070);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800520D0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800521C0);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80052538);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80052618);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80052668);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80052EB4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80053BD4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80053D2C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800545B4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054B78);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054C04);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054CF4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054D44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054E20);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054E40);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80054E7C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800550EC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80055124);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80055148);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800552E4);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80056824);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005688C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800569A8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80056E70);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80056F44);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80057060);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80057264);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80057398);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800573D8);

INCLUDE_ASM("asm/us/nonmatchings/game", func_800573FC);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005740C);

INCLUDE_ASM("asm/us/nonmatchings/game", func_80057418);

INCLUDE_ASM("asm/us/nonmatchings/game", func_8005765C);
