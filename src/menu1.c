#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "music.h"
#include "text.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80015F5C);
#else
/* The menus. The title's and the ones in a level are pages, one at a time, each drawn and worked by a function of its own
 * (func_8001CA1C calls it each frame). What they share: */
typedef struct {
    /* 0x00 */ u8 ends;      /* the menu is left; 1: go on, 2: to the title, 3: with a level that was loaded */
    /* 0x01 */ u8 titleSeen; /* the logo's movie, too */
    /* 0x02 */ u8 unk2;
    /* 0x03 */ u8 choice;    /* the line chosen of a level's menu (D_80078578) */
    /* 0x04 */ u8 first;     /* the first that is shown of a list; of the options: the one chosen */
    /* 0x05 */ u8 unk5[3];
    /* 0x08 */ u8 back[4];   /* the pages one came through, the last one first */
    /* 0x0C */ u8 titleChoice;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 level;     /* to save, or loaded */
    /* 0x0F */ u8 seek;      /* SEEK_ */
    /* 0x10 */ u8 unk10[2];
    /* 0x12 */ u8 timeIsNew; /* no saved game has it */
    /* 0x13 */ u8 unk13[3];
    /* 0x16 */ u8 wait;      /* frames until the card is asked again */
    /* 0x17 */ u8 unk17;
    /* 0x18 */ u8 leaves;    /* the list of saved games; 1: back, 2: one is loaded */
    /* 0x19 */ u8 box;       /* BOX_ */
    /* 0x1A */ u8 cursor;    /* the line chosen in a list, from `first` on */
    /* 0x1B */ s8 slide;     /* so far the bar is still from the line chosen */
    /* 0x1C */ u8 scrolls;   /* frames until a list goes on */
    /* 0x1D */ u8 no;        /* the answer */
    /* 0x1E */ u8 blend;     /* how all is drawn (func_80015524); 0: not see-through */
    /* 0x1F */ u8 unk1F[3];
    /* 0x22 */ u16 deaf;     /* so many frames without buttons */
    /* 0x24 */ u16 page;     /* PAGE_ */
    /* 0x26 */ u16 unk26, unk28;
    /* 0x2A */ u16 unk2A[2];
    /* 0x2E */ u16 clut;     /* of the picture with 256 colors */
    /* 0x30 */ u16 unk30[6];
    /* 0x3C */ u16 frames;   /* 0..59 */
    /* 0x3E */ u16 unk3E[2];
    /* 0x42 */ s16 minutes, hours; /* the level's time */
    /* 0x46 */ s16 unk46[5];
    /* 0x50 */ s32 panel;    /* which line of a level's menu has the buttons (LINE_); -1: the lines */
    /* 0x54 */ s32 unk54[5];
    /* 0x68 */ s32 idle;     /* frames without a button */
} Menu; /* size = 0x6C */
AT(Menu, back, 0x8);
AT(Menu, box, 0x19);
AT(Menu, deaf, 0x22);
AT(Menu, clut, 0x2E);
AT(Menu, minutes, 0x42);
AT(Menu, panel, 0x50);
SIZE(Menu, 0x6C);
#define menu (*(Menu*)&D_800B3BCC)
enum { PAGE_TITLE, PAGE_LOAD, PAGE_OPTIONS, PAGE_LEVELS = 4, PAGE_CARD = 6 };
#define BUTTON_SELECT 0x100
#define BUTTON_START 0x800
#define BUTTON_UP 0x1000
#define BUTTON_RIGHT 0x2000
#define BUTTON_DOWN 0x4000
#define BUTTON_LEFT 0x8000
#define BUTTON_L1 4
#define BUTTON_TRIANGLE 0x10
#define BUTTON_CROSS 0x40
extern s32 D_80086368, D_80086408; /* the buttons, new and down */
extern s32 D_8008640C;             /* those that do not count until they are let go */
/* the texts and lines (text.c) */
typedef struct {
    /* 0x0 */ u16 text;
    /* 0x2 */ u8 font, unk3;
    /* 0x4 */ u16 color;
    /* 0x6 */ u16 x;
    /* 0x8 */ u16 y;
} TextLine; /* size = 0xA */
SIZE(TextLine, 0xA);
extern TextLine D_800783F8[];
extern u8* D_80078018[];
s32 func_80015524(s32 glyph, s32 x, s32 y, s32 width, s32 height, s32 color, s32 partX, s32 partY);
void func_80015738(s32 glyph, s32 x, s32 y, s32 color, s32 width, s32 height);
s32 func_8001597C(s32 font, s32 x, s32 y, u8* text, s32 color);
s32 func_80015B10(s32 font, u8* text);
void func_80015BE8(s32 line);
s32 func_80015E18(s32 font, s32 x, s32 y, u8* text, s32 color, s32 unused);
void func_8001527C(s32 x, s32 y, s32 w, s32 h, s32 color, s32 seeThrough);
void func_8001A5EC(s32 text, s32 x, s32 y); /* what a button does, and its picture: Cross, */
void func_8001A550(s32 text, s32 x, s32 y); /* Triangle */
void func_8001B2F4(s32 x, s32 y);           /* the picture behind the pages */
void func_8001D108(s32 x, s32 y, s32 width, s32 height, s32 piece, s32 color); /* a frame */
/* what is shown of VRAM, and where is drawn (video.c) */
typedef struct {
    /* 0x00 */ Rect shown, screen;
    /* 0x10 */ u8 interlaced, rgb24, pad[2];
} DispEnv; /* size = 0x14 */
SIZE(DispEnv, 0x14);
typedef struct {
    /* 0x00 */ Rect clip;
    /* 0x08 */ s16 x, y;
    /* 0x0C */ Rect window;
    /* 0x14 */ u16 tpage;
    /* 0x16 */ u8 dither, drawShown;
    /* 0x18 */ u8 clears, r, g, b;
    /* 0x1C */ u32 packet[16];
} DrawEnv; /* size = 0x5C */
SIZE(DrawEnv, 0x5C);
extern DispEnv D_80088898[2];
extern DrawEnv D_800888C0[2];
extern DispEnv D_800B3CF0[2]; /* kept while a movie plays */
extern DrawEnv D_800B3C38[2];
/* what the movie player gets */
typedef struct {
    /* 0x0 */ u16 unk0[7];
    /* 0xE */ u16 unkE;
} MovieDef; /* size = 0x10 */
typedef struct {
    /* 0x00 */ s32 unk0, unk4;
    /* 0x08 */ s32 movie;
    /* 0x0C */ s32 unkC, unk10;
    /* 0x14 */ StreamEntry* files;
    /* 0x18 */ s32 unk18[2];
    /* 0x20 */ MovieDef* defs;
    /* 0x24 */ s32 unk24[2];
    /* 0x2C */ s32 unk2C;
} MovieCall;
AT(MovieCall, files, 0x14);
AT(MovieCall, unk2C, 0x2C);
extern MovieDef D_8007868C[];
extern u32 D_80160000[50000]; /* it is loaded here */
extern char D_8007E2F8[];     /* fmv\obj\FMV.CPE */
extern s32 D_80077ADC;        /* the level whose pictures are in VRAM */
extern s32 D_80077B58;        /* the menus' are */
void func_80016308(void);
void func_80016388(void);
s32 func_800119B8(char* name, void* to, s32* size, s32 wait);
s32 func_80015EE4(u32* program, u32** what);
void func_80083F00(s32 program); /* calls it (it may use all registers) */
void func_8006189C(s32 on);      /* SetDispMask */
void func_8001CFEC(void);        /* loads the menus' pictures */
void func_80014678(void);        /* the music ends */
s32 VSync(s32 mode);
/* A movie plays (-1: none, only what is read from the disc ends). The player is a program of its own that takes the
 * level's place; what it is to play is in the scratchpad, or where the program itself says. */
void func_80015F5C(s32 movie) {
    MovieCall* call = SCRATCH(0);
    s32 size = 0;
    s32 program;
    s32 i;
    D_80077ADC = -1;
    D_80077B58 = 0;
    for (i = 0; i < 2; i++) {
        D_800B3C38[i] = D_800888C0[i];
    }
    for (i = 0; i < 2; i++) {
        D_800B3CF0[i] = D_80088898[i];
    }
    func_80014678();
    if (movie == -1) {
        return;
    }
    VSync(0);
    func_8006189C(0);
    for (i = 0; i < 50000; i++) {
        D_80160000[i] = 0;
    }
    func_800119B8(D_8007E2F8, D_80160000, &size, 1);
    program = func_80015EE4(D_80160000, (u32**)&call);
    func_80016308();
    call->movie = movie;
    if (movie == 2) {
        call->unk0 = 3;
        call->unkC = 0;
        call->unk10 = 3;
    } else {
        call->unk0 = 1;
    }
    call->unk2C = 224;
    call->files = g_MovieTable;
    call->unk24[1] = 0;
    call->defs = D_8007868C;
    func_80083F00(program);
    func_80016388();
    for (i = 0; i < 2; i++) {
        D_800888C0[i] = D_800B3C38[i];
    }
    for (i = 0; i < 2; i++) {
        D_80088898[i] = D_800B3CF0[i];
    }
    func_8001CFEC();
    D_8008640C = 0xFFFF;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_800162D8);
#else
extern s8 D_80077C7C[]; /* which one; -1: none */
/* the movie before a level */
void func_800162D8(s32 level) {
    func_80015F5C(D_80077C7C[level]);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016308);
#else
typedef struct {
    u8 leftToLeft, leftToRight, rightToRight, rightToLeft;
} CdVolume; /* (CdlATV) */
s32 CdMix(CdVolume* volume);
void func_800129B8(s32 off);
void func_80012940(void);
void func_80060ADC(void); /* PadStopCom */
void EnterCriticalSection(void);
void ExitCriticalSection(void);
void func_8006104C(void); /* StopCallback */
void DsSyncCallback(void* f); /* (it is DsReadyCallback) */
void func_80060FE8(void* f);  /* VSyncCallback */
void func_800672B8(void); /* DsClose */
void SpuQuit(void);
/* The libraries let go of all the movie player will use, */
void func_80016308(void) {
    CdVolume volume;
    volume.leftToLeft = 0;
    volume.leftToRight = 0;
    volume.rightToRight = 0;
    volume.rightToLeft = 0;
    CdMix(&volume);
    func_800129B8(1);
    func_80012940();
    func_80060ADC();
    EnterCriticalSection();
    func_8006104C();
    DsSyncCallback(NULL);
    func_80060FE8(NULL);
    func_800672B8();
    SpuQuit();
    ExitCriticalSection();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016388);
#else
void func_80060F58(void); /* ResetCallback */
void func_8001ED34(void);
void func_80010204(void);
void func_800616CC(s32 mode);  /* ResetGraph */
void func_80061840(s32 level); /* SetGraphDebug */
void InitGeom(void);
void func_80067F14(void); /* SpuInit */
void func_80067174(void); /* DsInit */
void func_8001109C(void);
void func_8001164C(s32 width, s32 height, s32 clears, s32 unused);
void func_800141A4(void);
/* and take it back */
void func_80016388(void) {
    func_80060F58();
    func_8001ED34();
    func_80010204();
    EnterCriticalSection();
    func_800616CC(3);
    func_80061840(0);
    InitGeom();
    func_80067F14();
    func_80067174();
    func_80014A54(0);
    func_8001109C();
    func_8001164C(320, 256, 1, 1);
    ExitCriticalSection();
    func_800141A4();
    D_800888C0[0].r = 0;
    D_800888C0[0].g = 0;
    D_800888C0[0].b = 0;
    D_800888C0[1].r = 0;
    D_800888C0[1].g = 0;
    D_800888C0[1].b = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016438);
#else
/* the copyright, at the title's foot */
void func_80016438(void) {
    menu.blend = 2;
    func_80015BE8(6);
    func_80015BE8(7);
    func_80015BE8(8);
    menu.blend = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016480);
#else
/* the title's lines (the first ones of D_800783F8), and the page each leads to */
typedef struct {
    u8 page, line;
} TitleLine;
extern TitleLine D_8007856C[4];
extern u16 D_80078574; /* how many */
s32 func_800170EC(s32 x, s32 font, u8* text);
/* the title's menu, with a bar around the line chosen */
void func_80016480(void) {
    u32 count = D_80078574;
    s32 y = 0;
    u32 i;
    for (i = 0; i < count; i++) {
        TextLine* line = &D_800783F8[i];
        u8* text = D_80078018[line->text];
        s32 color = line->color;
        if (i == menu.titleChoice && menu.slide == 0) {
            color = 17;
        }
        func_80015E18(line->font, func_800170EC(160, 60, text), line->y, text, color, line->unk3);
    }
    if (menu.unk2 < 3) {
        y = D_800783F8[menu.titleChoice].y - 22;
    }
    if (y != 0) {
        menu.blend = 2;
        func_80015524(7, 94, y + menu.slide + 6, 132, 18, 10, 0, 0);
        menu.blend = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016638);
#else
/* the memory card (memcard.c) */
typedef struct {
    /* 0x00 */ char name[20]; /* [15]: 'A' and the level, then its time */
    /* 0x14 */ s32 unk14[5];
} CardFile; /* size = 0x28 */
SIZE(CardFile, 0x28);
typedef struct {
    /* 0x000 */ u8 unk0[0x28];
    /* 0x028 */ s32 state;   /* CARD_ */
    /* 0x02C */ s32 fileCount;
    /* 0x030 */ u8 free;     /* blocks */
    /* 0x034 */ s32 result;
    /* 0x038 */ CardFile files[15];
    /* the game's among them, sorted; 0: a new one */
    /* 0x290 */ u16 count;
    /* 0x292 */ u8 level[16]; /* (255: a new one) */
    /* 0x2A2 */ u8 index[16]; /* in files */
    /* 0x2B2 */ u8 hours[16], minutes[16];
    /* 0x2D4 */ s32 unk2D4[2];
} Card;
AT(Card, files, 0x38);
AT(Card, count, 0x290);
SIZE(Card, 0x2DC);
#define CARD_OK 1 /* (and nothing else: it is there, and does nothing) */
#define CARD_NOT_FORMATTED 4
#define CARD_BAD 0x20
#define CARD_NONE 0x40
#define CARD_LOADS 0x80
#define CARD_LOADED 0x100
#define CARD_SAVES 0x200
#define CARD_SAVED 0x400
#define CARD_WRONG_FILE 0x800
extern Card D_800B3F74;
void func_8001DD08(s32 what); /* the title's picture: 0: from the disc to VRAM, 1: as background, 2: drawn */
#define TEXT_NO_CARD_1 187 /* "Save games require a Memory card with at / least one free block" */
#define TEXT_UNFORMATTED_1 190
/* what the title says before anything else, if there is no room on the card */
void func_80016638(void) {
    s32 i;
    if (D_800B3F74.state & CARD_NOT_FORMATTED) {
        func_8001597C(60, 40, 100, D_80078018[TEXT_UNFORMATTED_1], 28);
    } else {
        for (i = 0; i < 3; i++) {
            func_8001597C(60, 40, 100 + i * 18, D_80078018[TEXT_NO_CARD_1 + i], 28);
        }
    }
    func_8001A5EC(111, 260, 168);
    func_8001D108(30, 76, 260, 100, 0x4000, 15);
    func_80016438();
    for (i = 0; i < 2; i++) {
        func_8001527C(0, 0, 320, 240, 21, 1);
    }
    func_8001DD08(1);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016760);
#else
extern u8 D_80077B54; /* the title: 0: the card is not known yet, 1: that is over, 2: the music plays */
void func_800151E4(void);
/* PAGE_CARD */
void func_80016760(void) {
    menu.idle = 0;
    func_80016638();
    if (D_80086368 & (BUTTON_START | BUTTON_CROSS)) {
        D_80077B54 = 1;
        func_800151E4();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_800167A8);
#else
extern u8 D_80077B5C;  /* it has been seen */
extern u16 D_800B3D1C[256]; /* the picture's colors */
void func_8001F228(s32 what);
s32 func_80063F0C(u16* clut, s32 x, s32 y); /* LoadClut2 */
void func_80061934(s32 mode);               /* DrawSync */
/* the logo's movie, once */
void func_800167A8(s32 again) {
    if (D_80077B5C != 0 && !again) {
        return;
    }
    D_80077B5C = 1;
    VSync(0);
    func_8001F228(0);
    func_80015F5C(2);
    func_8001F228(1);
    menu.clut = func_80063F0C(D_800B3D1C, 320, 511);
    func_80061934(0);
    VSync(0);
    func_8001DD08(0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016830);
#else
extern u8 D_80077B6A;
extern u32 D_80077B8C; /* the secret buttons have been found (stream.c) */
void func_800150E4(u32 buttons);
void func_800151BC(s32 page);
void func_80015214(s32 sound, s32 volume); /* a sound: 0: back, 1: moved, 2: chosen */
void func_800175B4(s32 unused, s32 seek);
void func_80030B38(s32 title); /* music, if it is on */
/* PAGE_TITLE */
void func_80016830(void) {
    s32 buttons = D_80086368;
    s32 count;
    D_80077B6A = 0;
    menu.idle++;
    if (buttons != 0) {
        menu.idle = 0;
        if (D_8007856C[menu.titleChoice].page == PAGE_OPTIONS) {
            func_800150E4(buttons);
        }
    }
    buttons &= BUTTON_START | BUTTON_CROSS;
    count = D_80078574;
    if (menu.deaf != 0) {
        buttons = 0;
    }
    if (D_80077B54 == 0) {
        s32 state;
        if (!menu.titleSeen) {
            menu.titleSeen = 1;
            func_800167A8(0);
            D_8007868C[0].unkE = 1;
            D_8007868C[2].unkE = 1;
            D_8007868C[3].unkE = 1;
        }
        menu.idle = 0;
        state = D_800B3F74.state;
        if (state & CARD_BAD) {
            D_80077B54 = 1;
        }
        if (state == CARD_OK && D_800B3F74.free != 0) {
            D_80077B54 = 1;
        }
        if (!(state & (CARD_NONE | CARD_NOT_FORMATTED))) {
            if (!(state & CARD_OK)) {
                return;
            }
            if (D_800B3F74.free != 0 || D_800B3F74.count != 1) {
                D_80077B54 = 1;
                return;
            }
        }
        func_800151BC(PAGE_TITLE);
        menu.page = PAGE_CARD;
        return;
    }
    if (D_80077B54 == 1) {
        func_80030B38(1);
        D_80077B54 = 2;
    }
    func_80016480();
    if (menu.slide == 0) {
        if (D_80086368 & BUTTON_UP) {
            if (menu.titleChoice != 0) {
                menu.titleChoice--;
                menu.slide = 18;
            } else {
                menu.titleChoice = count - 1;
            }
            func_80015214(1, D_80077B3C);
        }
        if (D_80086368 & BUTTON_DOWN) {
            if (++menu.titleChoice == count) {
                menu.titleChoice = 0;
            } else {
                menu.slide = -18;
            }
            func_80015214(1, D_80077B3C);
        }
    }
    if (menu.slide < 0) {
        menu.slide += 2;
    } else if (menu.slide > 0) {
        menu.slide -= 2;
    } else if (buttons != 0) {
        s32 page = D_8007856C[menu.titleChoice].page;
        menu.unk28 = 0;
        menu.page = page;
        menu.unk26 = page;
        switch (page) {
        case PAGE_TITLE: /* (a new game) */
            menu.ends = 1;
            break;
        case PAGE_LOAD:
            func_800151BC(PAGE_TITLE);
            func_800175B4(1, 0);
            break;
        case PAGE_OPTIONS:
            func_800151BC(PAGE_TITLE);
            break;
        }
        func_80015214(2, D_80077B3C);
    }
    if (menu.ends == 0 && D_80077B8C != 0 && (D_80086408 & BUTTON_SELECT) && (D_80086368 & BUTTON_TRIANGLE) &&
        (D_80086408 & BUTTON_L1)) {
        menu.unk26 = PAGE_LEVELS;
        menu.page = PAGE_LEVELS;
        menu.unk28 = 0;
        menu.unk2 = 0;
    }
    func_80016438();
    func_8001DD08(1);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016C04);
#else
/* A box's edge is made of pieces of 6 x 6 pixels, four kinds for each side in turn: */
extern u16 D_80077C88[2][2]; /* the corners: left, right: upper, lower; */
extern u16 D_80077C90[2][4]; /* the upper edge, the lower one, */
extern u16 D_80077CA0[2][4]; /* the left one, the right one */
extern s32 D_800B3BBC, D_800B3BC4; /* the next one's kind, up and down, across, */
extern s32 D_800B3BC0;             /* and the one's after it: so much further */
/* the upper edge, or the lower one (inside of y) */
void func_80016C04(s32 x, u32 y, u32 width, s32 lower, s32 color) {
    s32 side = 0;
    u32 at;
    if (lower) {
        side = 1;
        if (y >= 6) {
            y -= 6;
        }
    }
    for (at = 6; at < width - 6; at += 6) {
        func_80015738(D_80077C90[side][D_800B3BC4], x + at, y, color, 0, 0);
        D_800B3BC4 = (D_800B3BC4 + D_800B3BC0) & 3;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016CF0);
#else
/* the left one, or the right one (inside of x), with its corners */
void func_80016CF0(u32 x, s32 y, u32 height, s32 right, s32 color) {
    s32 side = 0;
    u32 at, next;
    if (right) {
        side = 1;
        if (x >= 6) {
            x -= 6;
        }
    }
    for (at = 0; at < height; at = next) {
        s32 piece = D_80077CA0[side][D_800B3BBC];
        next = at + 6;
        if (at == 0) {
            piece = D_80077C88[side][0];
        }
        if (next >= height) {
            piece = D_80077C88[side][1];
        }
        func_80015738(piece, x, y + at, color, 0, 0);
        D_800B3BBC = (D_800B3BBC + D_800B3BC0) & 3;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016E14);
#else
void func_80016E14(s32 unused, s32 x, s32 y, s32 width, s32 height, s32 color) {
    D_800B3BC0 = 19;
    D_800B3BC4 = 0;
    D_800B3BBC = 0;
    func_80016C04(x, y, width, 0, color);
    func_80016C04(x, y + height, width, 1, color);
    func_80016CF0(x, y, height, 0, color);
    func_80016CF0(x + width, y, height, 1, color);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016EE0);
#else
/* what lies over the answer chosen, brighter and darker */
void func_80016EE0(s32 x, s32 y, s32 width, s32 height) {
    menu.blend = 2;
    func_80015524(2, x, y, width, height, (menu.frames >> 2 & 7) + 31, 0, 0);
    menu.blend = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80016F4C);
#else
/* the pictures the box of a question is made of */
typedef struct {
    u16 glyph, x, y;
    u16 width; /* 0: the picture's */
} BoxPiece;
extern BoxPiece D_80077CB0[9];
#define TEXT_YES 118
#define TEXT_NO 119
/* a question of one or two lines, yes or no */
void func_80016F4C(s32 x, s32 y, s32 font, s32 no, u8* text, u8* second) {
    s32 line = second != NULL ? y + 22 : y + 28;
    s32 yesColor, noColor, at;
    u32 i;
    if (!no) {
        yesColor = 17;
        noColor = 20;
        at = 105;
    } else {
        yesColor = 20;
        noColor = 17;
        at = 170;
    }
    func_8001597C(font, x + 18, line, text, 20);
    func_8001597C(font, x + 18, line + 12, second, 20);
    func_8001597C(font, x + 115, y + 60, D_80078018[TEXT_YES], yesColor);
    func_8001597C(font, x + 186, y + 60, D_80078018[TEXT_NO], noColor);
    func_80016EE0(x + at - 2, y + 44, 48, 23);
    for (i = 0; i < 9; i++) {
        BoxPiece* p = &D_80077CB0[i];
        func_80015524(p->glyph, x + p->x, y + p->y, p->width, 0, 2, p->width != 0 ? 4 : 0, 0);
    }
    menu.blend = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_800170EC);
#else
/* where a text starts, to be centered around x */
s32 func_800170EC(s32 x, s32 font, u8* text) {
    return x - ((u32)func_80015B10(font, text) >> 1);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80017120);
#else
#define LINE_WEAPON 10 /* the lines of a level's menu (D_800783F8) */
#define LINE_SAVE 12
#define LINE_LOAD 13
#define LINE_OPTIONS 14
void func_8002EF0C(void); /* (silence) */
void func_80017120(void) {
    func_8002EF0C();
    menu.choice = 0;
    menu.panel = -1;
    menu.unk30[0] = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80017154);
#else
void func_8001A7AC(s32 x, s32 y, s32 percent); /* | 0x8000: off */
/* a volume (0..256) as a bar in a box */
void func_80017154(s32 x, s32 y, u32 volume, s32 on) {
    func_8001A7AC(x, y - 12, volume * 99 >> 8 | (on ? 0 : 0x8000));
    LEFT(25 * 4); /* (func_8001527C: a color's place) */
    func_80016E14(1, x - 4, y - 16, 107, 18, 20);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_800171D8);
#else
#define TEXT_ON 106
#define TEXT_OFF 107
void func_800171D8(s32 x, s32 y, s32 on) {
    func_8001597C(60, x, y, D_80078018[on ? TEXT_ON : TEXT_OFF], on ? 20 : 25);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80017234);
#else
/* the options */
typedef struct {
    /* 0x00 */ u8 speechOn, musicOn, soundOn, unk3;
    /* 0x04 */ u16 speech, music, sound; /* how loud: 0..256 */
    /* 0x0A */ u8 vibration;
    /* 0x0B */ u8 controls;  /* which button does what (pad.c) */
    /* 0x0C */ u8 subtitles;
    /* 0x0D */ u8 mono;
    /* 0x10 */ s32 pieceAfter, piece; /* (saved with them: the music, D_800A2E94, D_8009AE88) */
} Options; /* size = 0x18 */
AT(Options, pieceAfter, 0x10);
SIZE(Options, 0x18);
extern Options D_80077B34;
extern u8 D_80078560[]; /* their lines, */
extern u8 D_80078568;   /* and how many */
enum { LINE_SOUND = 18, LINE_MUSIC, LINE_SPEECH, LINE_STEREO, LINE_SUBTITLES, LINE_VIBRATION };
#define TEXT_CANCEL 144
#define TEXT_SELECT 169
#define TEXT_STEREO 20 /* and mono */
/* the page of options, in a level's menu or in the title's */
void func_80017234(s32 title) {
    s32 left, top;
    u32 i;
    switch (title) {
    case 0:
        left = 100;
        top = 60;
        break;
    case 1:
        left = 60;
        top = 56;
        break;
    }
    for (i = 0; i < D_80078568; i++) {
        s32 option = D_80078560[i];
        TextLine* line = &D_800783F8[option];
        s32 y = top + i * 18;
        s32 color = line->color;
        s32 value = left + 60;
        if (menu.panel == LINE_OPTIONS && i == menu.first && menu.slide == 0) {
            color = 17;
        }
        func_8001597C(line->font, left, y, D_80078018[line->text], color);
        if (menu.panel == LINE_OPTIONS && i == menu.first) {
            menu.blend = 2;
            func_80015524(7, left - 4, y + (menu.slide - 16), 61, 18, 11, 0, 0);
            menu.blend = 0;
        }
        switch (option) {
        case LINE_SOUND:
            func_80017154(left + 96, y, D_80077B34.sound, D_80077B34.soundOn);
            func_800171D8(value, y, D_80077B34.soundOn);
            break;
        case LINE_MUSIC:
            func_80017154(left + 96, y, D_80077B34.music, D_80077B34.musicOn);
            func_800171D8(value, y, D_80077B34.musicOn);
            break;
        case LINE_SPEECH:
            func_80017154(left + 96, y, D_80077B34.speech, D_80077B34.speechOn);
            func_800171D8(value, y, D_80077B34.speechOn);
            break;
        case LINE_SUBTITLES:
            func_800171D8(value, y, D_80077B34.subtitles);
            break;
        case LINE_VIBRATION:
            func_800171D8(value, y, D_80077B34.vibration);
            break;
        case LINE_STEREO:
            func_8001597C(60, value, y, D_80078018[TEXT_STEREO + D_80077B34.mono], 20);
            break;
        }
    }
    switch (title) {
    case 0:
        func_8001D108(90, 14, 216, 222, 0x4000, 13);
        break;
    case 1:
        func_8001A550(TEXT_CANCEL, 24, 216);
        func_8001A5EC(TEXT_SELECT, 276, 216);
        func_8001D108(16, 16, 288, 208, 0x4000, 13);
        func_8001B2F4(56, 8);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_8001758C);
#else
enum {
    BOX_NONE,        /* the list has the buttons */
    BOX_ASKS,        /* to save over this one? to load it? */
    BOX_WAITS,       /* until it is saved, or loaded */
    BOX_FORMAT,      /* to format the card? (loading: the file is none of the game's) */
    BOX_SAVES,       /* the old one is deleted */
    BOX_FORMATTED,
    BOX_FORMAT_ERROR,
    BOX_SAVE_ERROR
};
/* a list of saved games from its start */
void func_8001758C(void) {
    menu.leaves = 0;
    menu.cursor = 0;
    menu.slide = 0;
    menu.first = 0;
    menu.box = BOX_NONE;
    menu.no = 0;
    menu.timeIsNew = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_800175B4);
#else
#define SEEK_LEVEL 1 /* the list goes down to the level's last saved game, */
#define SEEK_10 0x10
/* to load one */
void func_800175B4(s32 unused, s32 seek) {
    func_8001758C();
    menu.first = 1;
    menu.panel = LINE_LOAD;
    menu.seek = seek ? SEEK_10 | SEEK_LEVEL : 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80017604);
#else
void func_8001A300(char* name); /* the level and its time as the card shows it, and into the file's name, */
void func_8001A4C0(void);       /* one that no other file has */
void func_8001A470(char* text, u16* to, u32 size); /* to Shift-JIS */
void func_8001F970(char* file, u16* title);
#define TEXT_FILE 13 /* the file's name */
/* the game is saved */
void func_80017604(void) {
    char name[64];
    u16 title[32];
    func_8008470C(name, 0, sizeof(name));
    func_8008470C(title, 0, sizeof(title));
    func_8001A300(name);
    func_8001A4C0();
    func_8001A470(name, title, 32);
    func_80061934(0);
    D_80077B34.pieceAfter = D_800A2E94;
    D_80077B34.piece = D_8009AE88;
    func_8001F970((char*)D_80078018[TEXT_FILE], title);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_8001769C);
#else
void func_8001EF8C(char* name); /* deletes a file */
s32 func_8001EFD0(s32 chan);    /* formats */
/* saving starts; what: 0: a new file, 1: that one goes, 2: the card is formatted first */
void func_8001769C(s32 what, s32 file) {
    menu.wait = 3;
    D_800B3F74.state |= CARD_SAVES;
    switch (what) {
    case 1:
        func_8001EF8C(D_800B3F74.files[file].name);
        menu.box = BOX_SAVES;
        break;
    case 2:
        if (func_8001EFD0(0) != 0) {
            menu.box = BOX_FORMAT_ERROR;
        } else {
            menu.box = BOX_FORMATTED;
        }
        break;
    default:
        menu.box = BOX_SAVES;
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80017744);
#else
void func_8001E848(void); /* the level's time -> hours, minutes */
/* the level's time, a minute more as long as there is a saved game of the level with the same one */
void func_80017744(void) {
    u32 i;
    s32 again;
    if (menu.timeIsNew) {
        return;
    }
    func_8001E848();
    do {
        again = 0;
        for (i = 1; i < D_800B3F74.count; i++) {
            if (D_800B3F74.level[i] == menu.level && D_800B3F74.hours[i] == menu.hours &&
                D_800B3F74.minutes[i] == menu.minutes) {
                if (++menu.minutes >= 100) {
                    menu.hours++;
                    menu.minutes = 0;
                }
                again = 1;
            }
        }
    } while (again);
    menu.timeIsNew = 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80017840);
#else
#define NO_SOUND 255
#define LIST_LINES 9 /* so many are shown */
/* the page to save the game: the list of saved games, 0: a new one */
void func_80017840(void) {
    s32 top = 0; /* the list's first line: 1: there is no room for a new one */
    s32 sound = NO_SOUND;
    s32 chosen, file, buttons;
    if (D_800B3F74.free == 0 && D_800B3F74.state == CARD_OK) {
        top = 1;
        if (menu.first == 0) {
            menu.first = 1;
        }
    }
    if ((D_800B3F74.state & CARD_NOT_FORMATTED) && menu.box != BOX_FORMAT && menu.box != BOX_FORMAT_ERROR &&
        menu.box != BOX_SAVE_ERROR) {
        menu.box = BOX_FORMAT;
        menu.no = 1;
    }
    chosen = menu.first + menu.cursor;
    file = D_800B3F74.index[chosen];
    buttons = D_80086368;
    switch (menu.box) {
    case BOX_FORMAT_ERROR:
    case BOX_SAVE_ERROR:
        if (buttons & (BUTTON_TRIANGLE | BUTTON_CROSS)) {
            sound = 0;
            menu.box = BOX_NONE;
            menu.panel = -1;
        }
        break;
    case BOX_FORMATTED:
        if (D_800B3F74.state == CARD_OK) {
            func_80017604();
            menu.box = BOX_WAITS;
        }
        if (D_800B3F74.state == CARD_NONE || (D_800B3F74.state & CARD_BAD)) {
            menu.box = BOX_SAVE_ERROR;
        }
        break;
    case BOX_WAITS:
        if (D_800B3F74.state & CARD_SAVED) {
            menu.box = BOX_NONE;
            menu.panel = -1;
        } else if (D_800B3F74.state == CARD_NONE || (D_800B3F74.state & CARD_BAD)) {
            menu.box = BOX_SAVE_ERROR;
        }
        break;
    case BOX_SAVES:
        if (menu.wait == 0 && (D_800B3F74.state & CARD_SAVES)) {
            func_80017604();
            menu.box = BOX_WAITS;
        }
        if (D_800B3F74.state == CARD_NONE || (D_800B3F74.state & CARD_BAD)) {
            menu.box = BOX_NONE;
        }
        break;
    case BOX_FORMAT:
    case BOX_ASKS:
        if (buttons & (BUTTON_LEFT | BUTTON_RIGHT)) {
            menu.no ^= 1;
            sound = 1;
        }
        if ((buttons & BUTTON_TRIANGLE) || ((buttons & BUTTON_CROSS) && menu.no == 1)) {
            sound = 0;
            menu.box = BOX_NONE;
            menu.panel = -1;
        } else if (buttons & BUTTON_CROSS) {
            if (menu.box == BOX_FORMAT) {
                func_8001769C(2, 0);
            } else {
                sound = 2;
                func_8001769C(1, file);
            }
        }
        if (D_800B3F74.state == CARD_NONE || (D_800B3F74.state & CARD_BAD)) {
            menu.box = BOX_NONE;
        }
        break;
    case BOX_NONE:
        if (D_800B3F74.state != CARD_OK) {
            buttons &= ~(BUTTON_DOWN | BUTTON_UP | BUTTON_CROSS);
            menu.timeIsNew = 0;
        } else {
            func_80017744();
        }
        if (menu.scrolls != 0) {
            menu.scrolls--;
        } else if (menu.slide < 0) {
            menu.slide++;
        } else if (menu.slide > 0) {
            menu.slide--;
        } else {
            if (buttons & BUTTON_CROSS) {
                if (chosen == 0) {
                    func_8001769C(0, 0);
                } else {
                    sound = 2;
                    menu.box = BOX_ASKS;
                    menu.no = 1;
                }
            }
            if (buttons & BUTTON_UP) {
                if (menu.cursor != 0) {
                    sound = 1;
                    menu.cursor--;
                    menu.slide = 10;
                } else if (menu.first > top) {
                    sound = 1;
                    menu.first--;
                    menu.scrolls = 10;
                }
            } else if ((buttons & BUTTON_DOWN) && menu.cursor + menu.first + 1 < D_800B3F74.count) {
                sound = 1;
                if (menu.cursor < LIST_LINES - 1) {
                    menu.cursor++;
                    menu.slide = -10;
                } else {
                    menu.first++;
                    menu.scrolls = 10;
                }
            }
        }
        if (buttons & BUTTON_TRIANGLE) {
            menu.leaves = 1;
        }
        break;
    }
    if (sound != NO_SOUND) {
        func_80015214(sound, D_80077B3C);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80017CBC);
#else
extern Options D_800B2F18; /* the options, until it is known whether the file is good */
/* before a saved game is loaded: the music ends, what it was is kept, */
void func_80017CBC(void) {
    D_80077B34.piece = D_8009AE88;
    D_80077B34.pieceAfter = D_800A2E94;
    D_800B2F18 = D_80077B34;
    func_80014678();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80017D38);
#else
/* and it goes on, or the saved game's does */
void func_80017D38(void) {
    D_800A2E94 = D_80077B34.pieceAfter;
    D_8009AE88 = D_80077B34.piece;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80017D5C);
#else
/* The list of saved games to load, a step (0: nothing has moved). seek: down, as long as the one there is of an earlier
 * level, or of this one, at an earlier time and not the last of it */
s32 func_80017D5C(s32 buttons, s32* sound, s32 seek) {
    Card* const card = &D_800B3F74;
    s32 at = menu.cursor + menu.first;
    s32 next = at + 1;
    s32 level, moved;
    if (next >= card->count) {
        next = at;
    }
    level = D_800B6AD4 & 15;
    if (seek) {
        buttons = 0;
        if (card->level[at] < level ||
            (card->level[at] == level && card->level[next] == level &&
             (card->hours[at] < menu.hours || (card->hours[at] == menu.hours && card->minutes[at] < menu.minutes)))) {
            buttons = BUTTON_DOWN;
        }
        menu.scrolls = 0;
        menu.slide = 0;
    }
    if (menu.scrolls != 0) {
        menu.scrolls--;
    } else if (menu.slide < 0) {
        menu.slide++;
    } else if (menu.slide > 0) {
        menu.slide--;
    } else {
        if ((buttons & BUTTON_CROSS) && card->count >= 2) {
            menu.box = BOX_ASKS;
            menu.no = 1;
            *sound = 1;
        }
        if (buttons & BUTTON_UP) {
            if (menu.cursor != 0) {
                menu.cursor--;
                menu.slide = 10;
                *sound = 1;
            } else if (menu.first >= 2) {
                menu.first--;
                menu.scrolls = 10;
                *sound = 1;
            }
        } else if ((buttons & BUTTON_DOWN) && menu.cursor + menu.first + 1 < card->count) {
            if (menu.cursor < LIST_LINES - 1) {
                menu.cursor++;
                menu.slide = -10;
            } else {
                menu.first++;
                menu.scrolls = 10;
            }
            *sound = 1;
        }
    }
    moved = at != menu.cursor + menu.first;
    if (seek) {
        *sound = NO_SOUND;
    }
    return moved;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80017FB0);
#else
void func_8001F958(s32 file); /* loads it */
/* the page to load a saved game; sure: nobody is asked */
void func_80017FB0(s32 sure) {
    s32 buttons = D_80086368;
    s32 sound = NO_SOUND;
    s32 loads = 0;
    s32 file;
    if (menu.first == 0) {
        menu.first = 1;
    }
    switch (menu.box) {
    case BOX_NONE:
        if (D_800B3F74.state != CARD_OK) {
            buttons &= ~(BUTTON_DOWN | BUTTON_UP | BUTTON_CROSS);
        } else if (menu.seek & SEEK_LEVEL) {
            while (func_80017D5C(BUTTON_DOWN, &sound, 1)) {
            }
            menu.seek &= ~SEEK_LEVEL;
        }
        func_80017D5C(buttons, &sound, 0);
        if (buttons & BUTTON_TRIANGLE) {
            menu.leaves = 1;
        }
        break;
    case BOX_ASKS:
        if (sure) {
            loads = 1;
            buttons = 0;
        }
        if (buttons & (BUTTON_LEFT | BUTTON_RIGHT)) {
            sound = 1;
            menu.no ^= 1;
        }
        if ((buttons & BUTTON_TRIANGLE) || ((buttons & BUTTON_CROSS) && menu.no == 1)) {
            menu.box = BOX_NONE;
            sound = 0;
        } else if (buttons & BUTTON_CROSS) {
            loads = 1;
        }
        if (loads) {
            file = D_800B3F74.index[menu.first + menu.cursor];
            func_80061934(0);
            func_80017CBC();
            func_8001F958(file);
            menu.box = BOX_WAITS;
            sound = 2;
        }
        break;
    case BOX_WAITS:
        if (D_800B3F74.state & CARD_LOADED) {
            file = D_800B3F74.index[menu.first + menu.cursor];
            menu.leaves = 2;
            menu.level = D_800B3F74.files[file].name[15] - 'A';
            D_800B6AD4 = menu.level;
            func_80017D38();
        } else if (D_800B3F74.state & CARD_WRONG_FILE) {
            menu.box = BOX_FORMAT;
        } else if (D_800B3F74.state & (CARD_NONE | CARD_BAD | CARD_NOT_FORMATTED)) {
            menu.box = BOX_NONE;
        }
        break;
    case BOX_FORMAT:
        if (buttons & (BUTTON_TRIANGLE | BUTTON_CROSS)) {
            menu.box = BOX_NONE;
            D_80077B34 = D_800B2F18;
            D_800B3F74.state &= ~CARD_WRONG_FILE;
            func_80017D38();
        }
        break;
    }
    if (sound != NO_SOUND) {
        func_80015214(sound, D_80077B3C);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80018284);
#else
s32 sprintf(char* to, const char* format, ...);
extern char D_8007E350[]; /* "%02d:%02d" */
extern char D_8007E35C[]; /* "%d:%02d" */
#define TEXT_NEW_FILE 112
#define TEXT_LEVELS 174 /* their names */
/* The lines of a list of saved games, from `first` to its end or as many as fit. The bar is `cursor` lines down (-1:
 * there is none). */
void func_80018284(u8* levels, u8* hours, u8* minutes, u32 first, s32 cursor, u32 end, s32 x, s32 y) {
    char time[8];
    s32 line = y + 79;
    u32 i;
    if (end - first > LIST_LINES) {
        end = first + LIST_LINES;
    }
    if (D_800B3F74.state != CARD_OK) {
        return;
    }
    for (i = first; i < end; i++) {
        s32 text = levels[i];
        if (text == 255) {
            text = TEXT_NEW_FILE;
        } else {
            s32 indent;
            text += TEXT_LEVELS;
            if (hours[i] >= 10) {
                indent = 0;
                sprintf(time, D_8007E350, hours[i], minutes[i]);
            } else {
                indent = 6;
                sprintf(time, D_8007E35C, hours[i], minutes[i]);
            }
            func_8001597C(243, x + 169 + indent, line, (u8*)time, 20);
        }
        func_8001597C(243, x + 27, line, D_80078018[text], 20);
        line += 10;
    }
    if (cursor != -1 && (D_800B3F74.count >= 2 || menu.panel == LINE_SAVE)) {
        menu.blend = 2;
        func_80015524(8, x + 23, y + 69 + cursor * 10 + menu.slide, 143, 12, 7, 0, 0);
        menu.blend = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_800184A8);
#else
/* the arrows: there is more */
void func_800184A8(s32 x, s32 unused, s32 above, s32 below) {
    menu.blend = 1;
    if (above) {
        func_80015738(13, x + 8, 71, 5, 0, 0);
    }
    if (below) {
        func_80015738(10, x + 8, 145, 5, 0, 0);
    }
    menu.blend = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80018530);
#else
/* the list's frame */
void func_80018530(s32 x, s32 y) {
    menu.blend = 1;
    func_80015524(398, x + 22, 69, 2, 92, 7, 4, 4);
    func_80015524(398, x + 165, 69, 2, 92, 7, 4, 4);
    menu.blend = 0;
    func_8001D108(x, y + 64, 210, 102, 0x4000, 14);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80018608);
#else
void func_8001D578(s32 quiet, s32 x); /* "Load Game failed" (0: and "Continue") */
void func_800187BC(s32 text, s32 x, s32 y);
void func_80018854(s32 x, s32 y);
#define TEXT_SURE 173
#define TEXT_LOAD_GAME 195
/* the page to load a saved game, in a level's menu or in the title's */
void func_80018608(s32 title) {
    s32 x, first, cursor;
    switch (title) {
    case 0:
        x = 94;
        break;
    case 1:
        x = 55;
        break;
    }
    switch (menu.box) {
    case BOX_ASKS:
        if (title == 0) {
            func_80016F4C(46, 100, 243, menu.no, D_80078018[TEXT_SURE], NULL);
        }
        break;
    case BOX_FORMAT:
        func_8001D578(1, x + 105);
        break;
    }
    first = menu.first;
    cursor = menu.cursor;
    if (menu.panel != LINE_LOAD) {
        if (title == 0 || D_800B3F74.state != CARD_OK) {
            first = 1;
            cursor = -1;
        }
    } else if (D_800B3F74.state == CARD_OK) {
        s32 above = first >= 2;
        s32 below = D_800B3F74.count > LIST_LINES && first + LIST_LINES < D_800B3F74.count;
        func_800184A8(x, 0, above, below);
    }
    func_80018284(D_800B3F74.level, D_800B3F74.hours, D_800B3F74.minutes, first, cursor, D_800B3F74.count, x, 0);
    func_80018530(x, 0);
    func_800187BC(TEXT_LOAD_GAME, x, 0);
    func_80018854(x, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_800187BC);
#else
/* a list's title, in its frame */
void func_800187BC(s32 text, s32 x, s32 y) {
    func_80015E18(60, func_800170EC(x + 105, 60, D_80078018[text]), y + 44, D_80078018[text], 20, 0);
    func_8001D108(x, y + 14, 210, 48, 0x4000, 13);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu1", func_80018854);
#else
extern u8 D_80078578[];   /* the lines of a level's menu */
extern char D_8007E364[]; /* "%s %02d:%02d" */
extern char D_8007E374[]; /* "%s %d:%02d" */
enum {
    TEXT_CHECKING = 121,
    TEXT_NO_CARD = 134,
    TEXT_LOADS,
    TEXT_SAVES,
    TEXT_LOADED,
    TEXT_SAVED,
    TEXT_LOAD_ERROR,
    TEXT_ERROR,
    TEXT_NO_BLOCKS,
    TEXT_CURRENT_LEVEL = 113,
    TEXT_NO_GAMES = 186,
    TEXT_UNFORMATTED = 191
};
/* what is the matter with the card, under the list (which is left, if it is of no use), or else the level's time */
void func_80018854(s32 x, s32 y) {
    char line[64];
    s32 state = D_800B3F74.state;
    s32 useless = 0; /* 1: to load, 2: to save too */
    s32 text = 0;
    if (state & CARD_BAD) {
        text = TEXT_ERROR;
        useless = 1;
    } else if (state & CARD_NONE) {
        text = TEXT_NO_CARD;
        useless = 1;
    } else if (state & CARD_NOT_FORMATTED) {
        text = TEXT_UNFORMATTED;
        useless = 1;
    } else if (!(state & CARD_OK)) {
        text = TEXT_CHECKING;
    } else if (state & CARD_LOADS) {
        text = TEXT_LOADS;
    } else if (state & CARD_LOADED) {
        text = TEXT_LOADED;
    } else if (state & CARD_WRONG_FILE) {
        text = TEXT_LOAD_ERROR;
    } else if (state & CARD_SAVES) {
        text = TEXT_SAVES;
    } else if (state & CARD_SAVED) {
        text = TEXT_SAVED;
    } else if (state == CARD_OK && D_800B3F74.count == 1) { /* (none of the game's) */
        if (D_80078578[menu.choice] != LINE_SAVE) {
            text = TEXT_NO_GAMES;
            if (menu.panel == LINE_LOAD) {
                useless = 1;
            }
        } else if (D_800B3F74.free == 0) {
            text = TEXT_NO_BLOCKS;
            if (menu.panel == LINE_SAVE) {
                useless = 2;
            }
        }
    }
    if (useless) {
        menu.first = 0;
        menu.cursor = 0;
        if (menu.panel == LINE_LOAD || useless == 2) {
            menu.panel = -1;
            menu.box = BOX_NONE;
        }
    }
    if (text != 0) {
        func_80015E18(60, func_800170EC(x + 105, 60, D_80078018[text]), y + 194, D_80078018[text], 28, 0);
    } else if (menu.panel == LINE_SAVE && menu.box != BOX_FORMAT_ERROR && menu.box != BOX_SAVE_ERROR) {
        func_8001597C(243, x + 27, 185, D_80078018[TEXT_CURRENT_LEVEL], 28);
        sprintf(line, menu.hours >= 10 ? D_8007E364 : D_8007E374, D_80078018[TEXT_LEVELS + (D_800B6AD4 & 15)],
                menu.hours, menu.minutes);
        func_8001597C(243, x + 27, 195, (u8*)line, 28);
    }
    func_8001D108(x, y + 168, 210, 56, 0x4000, 15);
}
#endif
