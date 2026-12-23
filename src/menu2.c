#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "text.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_80018B58);
#else
/* PSY-Q's (as in video.c): what is shown of VRAM, */
typedef struct {
    /* 0x00 */ Rect shown;
    /* 0x08 */ Rect screen; /* where on it */
    /* 0x10 */ u8 interlaced, rgb24, pad[2];
} DispEnv; /* size = 0x14 */
SIZE(DispEnv, 0x14);
/* and where is drawn */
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
typedef struct {
    DrawEnv draw[2];
    DispEnv disp[2];
} ScreenEnvs;
/* What the menus know (text.h's TextState is a part of it). There are two: the title's, whose pages are `menu`, and the
 * one in a level, whose pages are `page`. */
typedef struct {
    /* 0x000 */ u8 leave;   /* the menu is over: LEAVE_ */
    /* 0x001 */ u8 unk1;
    /* 0x002 */ u8 controls; /* the type the page shows, | CONTROLS_SHOWN */
    /* 0x003 */ u8 item;    /* of the menu in a level */
    /* 0x004 */ u8 line;    /* of a page: the option, the first saved game in the list */
    /* 0x005 */ u8 unk5;
    /* 0x006 */ u8 firstItem; /* on the page of items */
    /* 0x007 */ u8 unk7;
    /* 0x008 */ u8 back[4]; /* func_800151BC */
    /* 0x00C */ u8 unkC[2];
    /* 0x00E */ u8 level;   /* (to test, or a saved game's) */
    /* 0x00F */ u8 unkF;
    /* 0x010 */ u8 soundChange; /* of the volume: CHANGE_ */
    /* 0x011 */ u8 unk11[2];
    /* 0x013 */ u8 speechChange, musicChange;
    /* 0x015 */ u8 option;  /* of the title's options */
    /* 0x016 */ u8 wait;    /* frames */
    /* 0x017 */ u8 movie;   /* (to test) */
    /* 0x018 */ u8 cardDone; /* with the page of saved games: 1: back, 2: one is loaded */
    /* 0x019 */ u8 cardAsks; /* ASKS_ */
    /* 0x01A */ u8 cursor;  /* of the saved games: from `line` on */
    /* 0x01B */ s8 slide;   /* how far the mark still is from its line */
    /* 0x01C */ u8 unk1C;
    /* 0x01D */ u8 no;      /* 1: the answer is no */
    /* 0x01E */ u8 blend;
    /* 0x01F */ u8 dark;    /* frames until the picture is on again */
    /* 0x020 */ u8 big;     /* twice the lines */
    /* 0x021 */ u8 unk21[3];
    /* 0x024 */ u16 menu;   /* the title's: MENU_ */
    /* 0x026 */ u16 unk26;
    /* 0x028 */ u16 testLine;
    /* 0x02A */ u16 column, row; /* on the pages of weapons and items */
    /* 0x02E */ u16 clut;
    /* 0x030 */ u16 held;   /* frames that select and start are */
    /* 0x032 */ u16 weapon;
    /* 0x034 */ u8 unk34[0xE];
    /* 0x042 */ s16 minutes, hours;
    /* 0x046 */ s16 testSound;
    /* 0x048 */ s16 count;  /* the characters of the last line measured */
    /* 0x04A */ s16 unk4A;
    /* 0x04C */ s16 bottom; /* how far down there is text */
    /* 0x04E */ u16 speechSample;
    /* 0x050 */ s32 page;   /* of the menu in a level: LINE_WEAPONS ... LINE_QUIT, or none */
    /* 0x054 */ u32 right;  /* no text further than this, if */
    /* 0x058 */ s32 clip;
    /* 0x05C */ s32 clipped;
    /* 0x060 */ s32 credits; /* how far they are, << 16 */
    /* 0x064 */ s32 flags;  /* 1: the title's */
    /* 0x068 */ s32 unk68;
    /* 0x06C */ ScreenEnvs saved; /* while the credits have their own */
} Menu; /* size = 0x14C */
AT(Menu, level, 0xE);
AT(Menu, slide, 0x1B);
AT(Menu, menu, 0x24);
AT(Menu, held, 0x30);
AT(Menu, minutes, 0x42);
AT(Menu, page, 0x50);
AT(Menu, saved, 0x6C);
SIZE(Menu, 0x14C);
#define MENU ((Menu*)&D_800B3BCC)
#define PAGE_NONE (-1)
enum { LEAVE_GO_ON = 1, LEAVE_QUIT, LEAVE_LOADED };
enum { ASKS_OVERWRITE = 1, ASKS_FORMAT = 3, SAYS_FORMAT_ERROR = 6, SAYS_SAVE_ERROR }; /* the page that saves, */
#define SAYS_LOAD_FAILED 3 /* and the one that loads */
/* The memory card (memcard.c) */
#define SAVES 15
typedef struct {
    /* 0x00 */ u8 name[20];
    /* 0x14 */ s32 unk14[5];
} CardFile; /* size = 0x28 */
typedef struct {
    /* 0x000 */ u8 unk0[0x28];
    /* 0x028 */ s32 state;   /* CARD_ */
    /* 0x02C */ s32 fileCount;
    /* 0x030 */ u8 free;     /* blocks */
    /* 0x034 */ s32 result;
    /* 0x038 */ CardFile files[SAVES];
    /* the game's among them, sorted; 0: a new one */
    /* 0x290 */ u16 count;
    /* 0x292 */ u8 level[16];
    /* 0x2A2 */ u8 index[16]; /* in files */
    /* 0x2B2 */ u8 hours[16], minutes[16];
} Card;
AT(Card, files, 0x38);
AT(Card, count, 0x290);
AT(Card, minutes, 0x2C2);
#define CARD_OK 1
#define CARD_NONE 0x40
extern Card D_800B3F74;
/* The menus' texts, */
extern u8* D_80078018[];
enum {
    TEXT_RATING = 14,
    TEXT_RATINGS = 30,
    TEXT_ON = 106,
    TEXT_OFF,
    TEXT_REALLY_QUIT = 114,
    TEXT_FORMAT_ERROR = 130,
    TEXT_OVERWRITE,
    TEXT_EXIT = 144,
    TEXT_SAVE_ERROR,
    TEXT_CREDITS = 153,
    TEXT_SELECT = 169,
    TEXT_CANCEL = 171,
    TEXT_LEVELS = 174, /* their names */
    TEXT_FORMAT = 185
};
/* in two sizes, */
#define FONT_BIG 60
#define FONT_SMALL 243
/* and in their places */
typedef struct {
    /* 0x0 */ u16 text;
    /* 0x2 */ u8 font, unk3;
    /* 0x4 */ u16 color;
    /* 0x6 */ u16 x; /* | 0x8000: centered around it */
    /* 0x8 */ u16 y;
} TextLine; /* size = 0xA */
SIZE(TextLine, 0xA);
extern TextLine D_800783F8[];
enum {
    LINE_WEAPONS = 10, /* the menu in a level, */
    LINE_ITEMS,
    LINE_SAVE,
    LINE_LOAD,
    LINE_OPTIONS,
    LINE_CONTINUE,
    LINE_QUIT,
    LINE_SOUND = 18, /* the options, */
    LINE_MUSIC,
    LINE_SPEECH,
    LINE_STEREO,
    LINE_SUBTITLES,
    LINE_VIBRATION,
    LINE_CONTROLS,
    LINE_CREDITS,
    LINE_TEST, /* a page for tests */
    LINE_TEST_LEVEL,
    LINE_TEST_SOUND,
    LINE_TEST_MOVIE,
    LINE_TEST_IMMORTAL,
    LINE_CONTROLS_TITLE = 34,
    LINE_CREDITS_TITLE
};
s32 func_80015524(s32 glyph, s32 x, s32 y, s32 width, s32 height, s32 color, s32 partX, s32 partY);
void func_80015738(s32 glyph, s32 x, s32 y, s32 color, s32 width, s32 height);
void func_800153BC(s32 x, s32 y, s32 width, s32 height, s32 color, s32 blend);
s32 func_8001597C(s32 font, s32 x, s32 y, u8* text, s32 color);
s32 func_80015B10(s32 font, u8* text);
void func_80015BE8(s32 n);
s32 func_80015E18(s32 font, s32 x, s32 y, u8* text, s32 color, s32 unused);
s32 func_800170EC(s32 x, s32 font, u8* text);
void func_8001D108(s32 x, s32 y, s32 width, s32 height, s32 piece, s32 color); /* a frame */
#define FRAME_HALF 0x4000
void func_80016F4C(s32 x, s32 y, s32 font, s32 no, u8* question, u8* more); /* yes or no? */
void func_80018284(u8* levels, u8* hours, u8* minutes, s32 first, s32 cursor, s32 count, s32 x, s32 y);
void func_800184A8(s32 x, s32 unused, s32 up, s32 down);
void func_80018530(s32 x, s32 y);
void func_800187BC(s32 text, s32 x, s32 y);
void func_80018854(s32 x, s32 y);
void func_8001D6D4(u8* text);
extern u8 D_8007E380[]; /* " " */
/* the page that saves */
void func_80018B58(s32 unused) {
    Card* card = &D_800B3F74;
    s32 text = 0;
    s32 error = 0;
    s32 full = 0;
    s32 first, cursor;
    if (MENU->wait != 0) {
        MENU->wait--;
    }
    first = MENU->line;
    cursor = MENU->cursor;
    if (MENU->page != LINE_SAVE) {
        first = 0;
        cursor = -1;
    }
    if (card->free == 0) { /* no new one, then */
        full = 1;
        if (first == 0) {
            first = 1;
        }
    }
    switch (MENU->cardAsks) {
    case ASKS_OVERWRITE:
        text = TEXT_OVERWRITE;
        break;
    case ASKS_FORMAT:
        text = TEXT_FORMAT;
        break;
    case SAYS_FORMAT_ERROR:
        func_8001D6D4(D_80078018[TEXT_FORMAT_ERROR]);
        error = 1;
        break;
    case SAYS_SAVE_ERROR:
        func_8001D6D4(D_80078018[TEXT_SAVE_ERROR]);
        error = 1;
        break;
    }
    if (text != 0) {
        func_80016F4C(46, 100, FONT_SMALL, MENU->no, D_80078018[text], text == TEXT_FORMAT ? D_8007E380 : NULL);
    }
    if (!error) {
        func_80018284(card->level, card->hours, card->minutes, first, cursor, card->count, 94, 0);
    }
    if (card->state == CARD_OK) {
        s32 more = MENU->line >= 2; /* 1: before them, 2: after them */
        if (card->count >= 10 && MENU->line + full + 8 < card->count) {
            more |= 2;
        }
        if (MENU->page == LINE_SAVE) {
            func_800184A8(94, 0, more & 1, more & 2);
        }
    }
    func_80018530(94, 0);
    func_800187BC(194, 94, 0);
    func_80018854(94, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_80018DA8);
#else
/* a text of a page, as far as there is place, see-through */
void func_80018DA8(s32 text, s32 x, s32 y, s32 color) {
    MENU->clip = 1;
    MENU->blend = 2;
    func_8001597C(FONT_SMALL, x, y, D_80078018[text], color);
    MENU->blend = 0;
    MENU->clip = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_80018E04);
#else
#define ITEMS 34
extern u8 D_800B7D0C[]; /* the flags of the game that is played (a bit each); */
#define FIRST_ITEM 51   /* from this one on: the items one has */
s32 func_80018E04(u32 item) {
    return D_800B7D0C[(item + FIRST_ITEM) >> 3] >> ((item + FIRST_ITEM) & 7) & 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_80018E2C);
#else
#define WEAPONS 13
typedef struct {
    /* 0x00 */ s32 unk0[4];
    /* 0x10 */ s32 ammo[15];
} Arms; /* size = 0x4C */
SIZE(Arms, 0x4C);
extern Arms D_800B8630[4];
extern s32 D_800B8894; /* whose one is */
s32 func_80018E2C(s32 weapon) {
    return D_800B8630[D_800B8894].ammo[weapon];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_80018E64);
#else
/* how many items one has */
s32 func_80018E64(void) {
    s32 n = 0;
    u32 i;
    for (i = 0; i < ITEMS; i++) {
        if (func_80018E04(i)) {
            n++;
        }
    }
    return n;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_80018EB4);
#else
void func_80015D8C(s32 x0, s32 y0, s32 x1, s32 y1, s32 color);
/* what is chosen: two lines around it */
static inline void mark(s32 x, s32 y, s32 width, s32 height) {
    s32 right = x + width;
    s32 bottom = y + height;
    func_80015D8C(x, y, right, y, 2);
    func_80015D8C(x - 1, y - 1, right + 1, y - 1, 2);
    func_80015D8C(right, y, right, bottom, 2);
    func_80015D8C(right + 1, y - 1, right + 1, bottom + 1, 2);
    func_80015D8C(x, y, x, bottom, 2);
    func_80015D8C(x - 1, y - 1, x - 1, bottom + 1, 2);
    func_80015D8C(x, bottom, right, bottom, 2);
    func_80015D8C(x - 1, bottom + 1, right + 1, bottom + 1, 2);
}
typedef struct {
    u16 picture, text;
} Item;
extern Item D_80077D7C[ITEMS];
/* the page of the items one has: their pictures, four in a row, and what the chosen one is */
void func_80018EB4(void) {
    s32 chosen = -1;
    s32 n = 0;
    s32 x = 119;
    s32 y = 24;
    u32 i;
    for (i = MENU->firstItem; i < ITEMS; i++) {
        if (func_80018E04(i)) {
            if (MENU->row * 4 + MENU->column == n) {
                chosen = i;
            }
            func_80015738(D_80077D7C[i].picture, x, y, 20, 0, 0);
            x += 46;
            if (x >= 258) {
                x = 119;
                y += 29;
                if (y >= 112) {
                    break;
                }
            }
            n++;
        }
    }
    if (MENU->page == LINE_ITEMS) {
        mark(MENU->column * 46 + 119, MENU->row * 29 + 24, 24, 24);
        MENU->clipped = 0;
        MENU->bottom = 0;
        if (chosen != -1) {
            func_80018DA8(D_80077D7C[chosen].text, 106, 162, 28);
            if (MENU->right < 311) { /* it is still being written: where */
                MENU->blend = 2;
                func_800153BC(MENU->right - 16, 152, 16, MENU->bottom - 152, 28, 1);
                MENU->blend = 0;
            }
        }
        if (!MENU->clipped) {
            MENU->right = 320;
        }
    }
    func_8001D108(96, 16, 205, 127, FRAME_HALF, 14);
    func_8001D108(96, 145, 205, 87, FRAME_HALF, 13);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_800191DC);
#else
void func_800154FC(s32 glyph, u16* width, u16* height);
s32 sprintf(char* to, const char* format, ...);
typedef struct {
    /* 0x0 */ u16 picture;
    /* 0x2 */ u16 unk2, unk4;
    /* 0x6 */ u16 name, text;
} Weapon; /* size = 0xA */
SIZE(Weapon, 0xA);
extern Weapon D_80077CF8[WEAPONS];
#define WEAPON_NONE 0xFFFF
extern char D_8007E384[]; /* "%03d" */
/* the page of weapons, three in a row, with their ammunition */
void func_800191DC(void) {
    s32 count = 0;
    s32 name = 0;
    s32 text = 0;
    s32 n = 0;
    s32 x = 119;
    s32 y = 24;
    s32 i;
    MENU->weapon = WEAPON_NONE;
    for (i = 1; i < WEAPONS; i++) {
        if (i == 8 || i == 12 ? 0 : func_80018E2C(i)) {
            u16 dx, dy;
            char ammo[8];
            count++;
            func_800154FC(D_80077CF8[i].picture, &dx, &dy);
            dx = (50 - dx) >> 1;
            dy = (20 - dy) >> 1;
            if (i != 1 && i != 9) {
                sprintf(ammo, D_8007E384, func_80018E2C(i));
                func_8001597C(FONT_SMALL, x + 2, y + 18, (u8*)ammo, 20);
            }
            func_80015738(D_80077CF8[i].picture, x + dx, y + dy, 20, 0, 0);
            x += 60;
            if (x >= 240) {
                x = 119;
                y += 29;
                if (y >= 112) {
                    break;
                }
            }
            if (MENU->row * 3 + MENU->column == n) {
                name = D_80077CF8[i].name;
                text = D_80077CF8[i].text;
                MENU->weapon = i;
            }
            n++;
        }
    }
    if (MENU->page == LINE_WEAPONS) {
        mark(MENU->column * 60 + 119, MENU->row * 29 + 24, 50, 20);
        if (MENU->row * 3 + MENU->column < count) {
            MENU->clipped = 0;
            MENU->bottom = 0;
            func_80018DA8(name, 109, 162, 28);
            func_80018DA8(text, 109, 172, 28);
            if (MENU->right < 314) {
                func_800153BC(MENU->right - 16, 152, 16, MENU->bottom - 152, 28, 1);
            }
            if (!MENU->clipped) {
                MENU->right = 320;
            }
        }
    }
    func_8001D108(96, 16, 205, 127, FRAME_HALF, 15);
    func_8001D108(96, 145, 205, 87, FRAME_HALF, 13);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_800195F4);
#else
extern u8 D_80078578[]; /* the menu in a level: lines, */
extern u16 D_80078580;  /* so many */
void func_80017234(s32 title);
void func_80018608(s32 title);
void func_8001A5EC(s32 text, s32 x, s32 y);
void func_8001A550(s32 text, s32 x, s32 y);
void func_8001B2F4(s32 x, s32 y);
/* the menu in a level: its lines, and the page of the chosen one */
void func_800195F4(void) {
    s32 chosen = D_80078578[MENU->item];
    s32 select = TEXT_SELECT;
    s32 x = 272;
    s32 y = 224;
    s32 i;
    if (chosen == LINE_LOAD && MENU->cardAsks == SAYS_LOAD_FAILED) {
        select = TEXT_EXIT;
    }
    if (chosen == LINE_SAVE && (MENU->cardAsks == SAYS_FORMAT_ERROR || MENU->cardAsks == SAYS_SAVE_ERROR)) {
        select = TEXT_EXIT;
    }
    if (chosen == LINE_SAVE || chosen == LINE_LOAD) {
        x = 274;
        y = 214;
    }
    if (MENU->page != LINE_ITEMS) {
        func_8001A5EC(select, x, y);
    }
    func_8001A550(TEXT_EXIT, 108, y);
    MENU->blend = 0;
    switch (chosen) {
    case LINE_ITEMS:
        func_80018EB4();
        break;
    case LINE_WEAPONS:
        func_800191DC();
        break;
    case LINE_OPTIONS:
        func_80017234(0);
        break;
    case LINE_SAVE:
        func_80018B58(0);
        break;
    case LINE_LOAD:
        func_80018608(0);
        break;
    case LINE_QUIT:
        if (MENU->page == LINE_QUIT) {
            func_80016F4C(46, 100, FONT_SMALL, MENU->no, D_80078018[TEXT_REALLY_QUIT], NULL);
        }
        break;
    }
    for (i = 0; i < D_80078580; i++) {
        s32 n = D_80078578[i];
        TextLine* line = &D_800783F8[n];
        u8* text = D_80078018[line->text];
        s32 color = line->color;
        s32 slide;
        if (MENU->page != PAGE_NONE) {
            color = 26;
        }
        if (D_800B3F74.state == CARD_NONE && (n == LINE_SAVE || n == LINE_LOAD)) {
            color = 26;
        }
        if (n == chosen && (MENU->slide == 0 || MENU->page != PAGE_NONE)) {
            color = 17;
        }
        MENU->blend = 2;
        func_80015E18(line->font, func_800170EC(line->x, line->font, text), line->y, text, color, line->unk3);
        slide = MENU->page == PAGE_NONE ? MENU->slide : 0;
        if (n == chosen) {
            func_80015524(7, line->x - 33, line->y + slide - 16, 66, 18, 11, 0, 0);
        }
        MENU->blend = 0;
    }
    func_8001D108(10, 17, 78, 160, FRAME_HALF, 13);
    func_8001B2F4(94, 8);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_800199C4);
#else
enum { SOUND_BACK, SOUND_MOVE, SOUND_CHOOSE, SOUND_TEST, SOUND_NONE = 255 };
typedef struct {
    /* 0x00 */ u8 speech, music, sound; /* on */
    /* 0x04 */ u16 speechVolume, musicVolume, soundVolume; /* 0..255 */
    /* 0x0A */ u8 vibration;
    /* 0x0B */ u8 controls; /* the type */
    /* 0x0C */ u8 subtitles;
    /* 0x0D */ u8 stereo; /* 1: a voice for each side (music.c), but the menu says "Mono" then, and "Stereo" for 0 */
    /* 0x10 */ s32 unk10[2];
} Options; /* size = 0x18 */
AT(Options, speechVolume, 4);
AT(Options, vibration, 0xA);
SIZE(Options, 0x18);
extern Options D_80077B34;
void func_80015214(s32 sound, s32 volume);
void func_80046244(s32 weapon);
/* the weapon that is marked is taken */
void func_800199C4(void) {
    s32 chosen = MENU->row * 3 + MENU->column;
    s32 n = 0;
    s32 i;
    for (i = 1; i < WEAPONS; i++) {
        s32 ammo = func_80018E2C(i);
        if (chosen == n) {
            if (ammo != 0) {
                func_80046244(i);
                func_80015214(SOUND_CHOOSE, D_80077B34.soundVolume);
                break;
            }
        } else if (ammo != 0) {
            n++;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_80019A74);
#else
#define BUTTON_TRIANGLE 0x10
#define BUTTON_CROSS 0x40
#define BUTTON_SELECT 0x100
#define BUTTON_START 0x800
#define BUTTON_UP 0x1000
#define BUTTON_RIGHT 0x2000
#define BUTTON_DOWN 0x4000
#define BUTTON_LEFT 0x8000
extern s32 D_80086368, D_80086408; /* a menu's buttons, new and down */
extern s32 D_80077B64;             /* those that count again and again while they are down */
extern u8 D_80077B6A;              /* all menus are to be left */
#define LEAVE_AFTER 120            /* frames that select and start are down */
enum {
    MENU_TITLE,
    MENU_LOAD,
    MENU_OPTIONS,
    MENU_TEST = 4,
    MENU_LEVEL,
    MENU_CONTROLS = 7,
    MENU_CREDITS,
    MENU_END, /* the credits when the game is over, then */
    MENU_RATING = 13
};
extern u8 D_80078560[]; /* the options' lines, */
extern u8 D_80078568;   /* so many */
void func_800151BC(s32 menu);
void func_8001758C(void);
void func_800175B4(s32 unused, s32 inLevel);
void func_80017840(s32 unused);
void func_80017FB0(s32 title);
void func_8001AC88(s32 option, s32 title);
/* the menu in a level: what the buttons do */
void func_80019A74(void) {
    s32 leave = 0;
    s32 sound = SOUND_NONE;
    s32 new;
    s32 lines;
    if ((D_80086408 & (BUTTON_START | BUTTON_SELECT)) == (BUTTON_START | BUTTON_SELECT) || D_80077B6A) {
        MENU->held++;
        if (MENU->held > LEAVE_AFTER || D_80077B6A) {
            leave = LEAVE_QUIT;
        }
    } else {
        MENU->held = 0;
    }
    new = D_80086368 & (BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN | BUTTON_START | BUTTON_CROSS | BUTTON_TRIANGLE);
    if (new & (BUTTON_LEFT | BUTTON_RIGHT)) {
        new &= ~(BUTTON_UP | BUTTON_DOWN);
    }
    if (MENU->right < 320) {
        MENU->right += 8;
    }
    lines = D_80078580;
    func_800195F4();
    D_80077B64 = BUTTON_UP | BUTTON_DOWN;
    switch (MENU->page) {
    case LINE_LOAD:
        func_80017FB0(0);
        if (MENU->cardDone) {
            MENU->page = PAGE_NONE;
            if (MENU->cardDone == 2) {
                MENU->leave = LEAVE_LOADED;
            } else {
                sound = SOUND_BACK;
            }
        }
        break;
    case LINE_SAVE:
        func_80017840(0);
        if (MENU->cardDone) {
            MENU->page = PAGE_NONE;
            sound = SOUND_BACK;
        }
        break;
    case LINE_WEAPONS:
        D_80077B64 = 0;
        if (new & BUTTON_TRIANGLE) {
            MENU->page = PAGE_NONE;
            sound = SOUND_BACK;
        }
        if (new & BUTTON_CROSS) {
            func_800199C4();
        }
        if (new & BUTTON_RIGHT) {
            MENU->column++;
            sound = SOUND_MOVE;
            if (MENU->column == 3) {
                MENU->column = 0;
            }
        } else if (new & BUTTON_LEFT) {
            if (MENU->column == 0) {
                MENU->column = 3;
            }
            MENU->column--;
            sound = SOUND_MOVE;
        } else if (new & BUTTON_DOWN) {
            if (MENU->row < 3) {
                MENU->row++;
            }
            sound = SOUND_MOVE;
        } else if (new & BUTTON_UP) {
            if (MENU->row != 0) {
                MENU->row--;
            }
            sound = SOUND_MOVE;
        }
        if (sound == SOUND_MOVE) {
            MENU->clip = 0;
            MENU->clipped = 0;
            MENU->right = 109;
        }
        break;
    case LINE_ITEMS:
        D_80077B64 = 0;
        if (new & BUTTON_TRIANGLE) {
            MENU->page = PAGE_NONE;
            sound = SOUND_BACK;
        }
        if (new & BUTTON_RIGHT) {
            MENU->column++;
            sound = SOUND_MOVE;
            if (MENU->column == 4) {
                MENU->column = 0;
            }
        } else if (new & BUTTON_LEFT) {
            if (MENU->column == 0) {
                MENU->column = 4;
            }
            MENU->column--;
            sound = SOUND_MOVE;
        } else if (new & BUTTON_DOWN) {
            MENU->row++;
            if (MENU->row == 4) {
                MENU->row = 3;
                if (MENU->firstItem + 16 < func_80018E64()) {
                    MENU->firstItem += 4;
                    sound = SOUND_MOVE;
                }
            } else {
                sound = SOUND_MOVE;
            }
        } else if (new & BUTTON_UP) {
            if (MENU->row != 0) {
                MENU->row--;
                sound = SOUND_MOVE;
            } else if (MENU->firstItem != 0) {
                MENU->firstItem -= 4;
                sound = SOUND_MOVE;
            }
        }
        if (sound == SOUND_MOVE) {
            MENU->clip = 0;
            MENU->clipped = 0;
            MENU->right = 106;
        }
        break;
    case LINE_OPTIONS:
        if (new & BUTTON_TRIANGLE) {
            MENU->page = PAGE_NONE;
            sound = SOUND_BACK;
        }
        func_8001AC88(D_80078560[MENU->line], 0);
        break;
    case LINE_QUIT:
        if (new & (BUTTON_LEFT | BUTTON_RIGHT)) {
            MENU->no ^= 1;
            sound = SOUND_MOVE;
        }
        if (new & BUTTON_CROSS) {
            if (MENU->no == 0) {
                sound = SOUND_BACK;
                leave = LEAVE_QUIT;
            } else {
                new |= BUTTON_TRIANGLE;
            }
        }
        if (new & BUTTON_TRIANGLE) {
            MENU->page = PAGE_NONE;
            sound = SOUND_BACK;
        }
        break;
    default:
        MENU->column = 0;
        MENU->row = 0;
        if (MENU->slide == 0) {
            if (new & BUTTON_UP) {
                if (MENU->item != 0) {
                    MENU->item--;
                    MENU->slide = 18;
                } else {
                    MENU->item = lines - 1;
                }
                func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
            }
            if (new & BUTTON_DOWN) {
                MENU->item++;
                if (MENU->item == lines) {
                    MENU->item = 0;
                } else {
                    MENU->slide = -18;
                }
                func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
            }
        }
        if (MENU->slide != 0) {
            MENU->slide += MENU->slide < 0 ? 2 : -2;
        } else if (new & BUTTON_CROSS) {
            switch (D_80078578[MENU->item]) {
            case LINE_WEAPONS:
                MENU->page = LINE_WEAPONS;
                MENU->unk5 = 0;
                MENU->weapon = WEAPON_NONE;
                MENU->clip = 0;
                MENU->clipped = 0;
                MENU->right = 109;
                sound = SOUND_CHOOSE;
                break;
            case LINE_ITEMS:
                MENU->page = LINE_ITEMS;
                MENU->firstItem = 0;
                MENU->column = 0;
                MENU->row = 0;
                MENU->clip = 0;
                MENU->clipped = 0;
                MENU->right = 106;
                sound = SOUND_CHOOSE;
                break;
            case LINE_OPTIONS:
                func_800151BC(MENU_LEVEL);
                MENU->page = LINE_OPTIONS;
                MENU->line = 0;
                sound = SOUND_CHOOSE;
                break;
            case LINE_SAVE:
                if (D_800B3F74.state == CARD_NONE ||
                    (D_800B3F74.state == CARD_OK && D_800B3F74.free == 0 && D_800B3F74.count < 2)) {
                    break;
                }
                func_8001758C();
                MENU->page = LINE_SAVE;
                sound = SOUND_CHOOSE;
                break;
            case LINE_LOAD:
                func_800175B4(0, 1);
                sound = SOUND_CHOOSE;
                break;
            case LINE_CONTINUE:
                leave = LEAVE_GO_ON;
                break;
            case LINE_QUIT:
                MENU->page = LINE_QUIT;
                MENU->no = 1;
                break;
            }
        } else if (new & (BUTTON_START | BUTTON_TRIANGLE)) {
            leave = LEAVE_GO_ON;
        }
        break;
    }
    if (leave) {
        if (MENU->flags & 1) {
            MENU->menu = MENU_TITLE;
        } else if (MENU->leave == 0) {
            MENU->leave = leave == LEAVE_QUIT ? LEAVE_QUIT : LEAVE_GO_ON;
        }
    }
    if (sound != SOUND_NONE) {
        func_80015214(sound, D_80077B34.soundVolume);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A164);
#else
void func_800151E4(void);
/* a page of the title's menu: a saved game is loaded */
void func_8001A164(void) {
    if (D_800B3F74.state == CARD_NONE && MENU->unkF == 0x10) {
        MENU->unkF |= 0x20;
    }
    if (D_800B3F74.state == CARD_OK && MENU->unkF & 0x20) {
        MENU->unkF = (MENU->unkF | 1) & ~0x20;
    }
    func_80017FB0(1);
    if (D_800B3F74.count >= 2) {
        func_8001A5EC(MENU->cardAsks == SAYS_LOAD_FAILED ? TEXT_EXIT : TEXT_SELECT, 236, 214);
    }
    func_8001A550(TEXT_EXIT, 68, 214);
    MENU->page = LINE_LOAD;
    func_80018608(1);
    func_8001B2F4(56, 8);
    if (MENU->cardAsks == 0) {
        if ((D_80086408 & (BUTTON_START | BUTTON_SELECT)) == (BUTTON_START | BUTTON_SELECT)) {
            MENU->held++;
            if (MENU->held > LEAVE_AFTER) {
                MENU->cardDone = 1;
            }
        } else {
            MENU->held = 0;
        }
    }
    if (MENU->cardDone) {
        func_800151E4();
        if (MENU->cardDone == 2) {
            MENU->leave = LEAVE_LOADED;
        } else {
            func_80015214(SOUND_BACK, D_80077B34.soundVolume);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A300);
#else
#define TEXT_SAVE_TITLE 12 /* "PM00:00:                       " */
#define TEXT_SAVE_NAME 13  /* "BASLUS-00884PM000000" */
typedef struct {
    u8 text[32];
} SaveTitle;
typedef struct {
    u8 digits[4];
} SaveTime;
extern char D_8007E3EC[]; /* "%02d%02d" */
/* what a saved game is called: the time and the level's name; these go into its file's name too */
void func_8001A300(u8* title) {
    u8 time[8];
    u8* level;
    u8* to;
    sprintf((char*)time, D_8007E3EC, MENU->hours, MENU->minutes);
    level = D_80078018[TEXT_LEVELS + MENU->level];
    *(SaveTitle*)title = *(SaveTitle*)D_80078018[TEXT_SAVE_TITLE];
    title[2] = time[0];
    title[3] = time[1];
    title[5] = time[2];
    title[6] = time[3];
    for (to = title + 8; *level != 0; to++, level++) {
        *to = *level;
    }
    *(SaveTime*)&D_80078018[TEXT_SAVE_NAME][16] = *(SaveTime*)time;
    D_80078018[TEXT_SAVE_NAME][15] = 'A' + MENU->level;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A470);
#else
extern u16 D_800788EC[]; /* from ' ' on */
/* text in Shift-JIS, as the console has it */
void func_8001A470(u8* text, u16* to, u32 n) {
    u32 i;
    for (i = 0; i < n; i++) {
        s32 c = text[i];
        if (c != 0) {
            c -= ' ';
        }
        to[i] = D_800788EC[c];
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A4C0);
#else
/* the name of a new saved game's file: with a letter that none of the others has */
void func_8001A4C0(void) {
    Card* card = &D_800B3F74;
    s32 letter = 'A';
    s32 taken;
    do {
        u32 i;
        taken = 0;
        for (i = 1; i < card->count; i++) {
            if (card->files[card->index[i]].name[14] == letter) {
                letter++;
                taken = 1;
                break;
            }
        }
    } while (taken);
    D_80078018[TEXT_SAVE_NAME][14] = letter;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A550);
#else
/* what the triangle does (0, 0: in the corner at the left) */
void func_8001A550(s32 text, s32 x, s32 y) {
    if (x == 0 && y == 0) {
        x = 24;
        y = 216 << MENU->big;
    }
    x = func_80015E18(FONT_BIG, x, y, D_80078018[text], 4, 0);
    func_80015738(396, x + 4, y - (17 << MENU->big), 20, 0, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A5EC);
#else
/* func_80015B10 leaves 32 in t2, if there is some text (text.h) */
static inline s32 text_width(s32 font, u8* text) {
    s32 width = func_80015B10(font, text);
    if (width != 0) {
        LEFT(32);
    }
    return width;
}
/* and the cross: its picture is at x, the text ends there */
void func_8001A5EC(s32 text, s32 x, s32 y) {
    s32 width;
    if (x == 0 && y == 0) {
        x = 264;
        y = 216;
    }
    width = text_width(FONT_BIG, D_80078018[text]) + 5;
    func_80015738(399, x, y - 17, 20, 0, 0);
    func_80015E18(FONT_BIG, x - width, y, D_80078018[text], 7, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A698);
#else
typedef struct {
    /* 0x00 */ u8 next[3], words;
    /* 0x04 */ u8 r0, g0, b0, code;
    /* 0x08 */ s16 x0, y0;
    /* 0x0C */ u8 u0, v0;
    /* 0x0E */ u16 clut;
    /* 0x10 */ u8 r1, g1, b1, pad1;
    /* 0x14 */ s16 x1, y1;
    /* 0x18 */ u8 u1, v1;
    /* 0x1A */ u16 tpage;
    /* 0x1C */ u8 r2, g2, b2, pad2;
    /* 0x20 */ s16 x2, y2;
    /* 0x24 */ u8 u2, v2;
    /* 0x26 */ u16 pad3;
    /* 0x28 */ u8 r3, g3, b3, pad4;
    /* 0x2C */ s16 x3, y3;
    /* 0x30 */ u8 u3, v3;
    /* 0x32 */ u16 pad5;
} PolyGT4; /* size = 0x34 */
SIZE(PolyGT4, 0x34);
#define GLYPH_PLAIN 398
/* a part of a bar, 10 high, from one color to another */
void func_8001A698(s32 x, s32 y, s32 width, s32 r, s32 g, s32 b, s32 toR, s32 toG, s32 toB) {
    PolyGT4* p = (PolyGT4*)D_80088A08;
    Glyph* glyph = &D_800B2F3C[GLYPH_PLAIN];
    D_80088A08 += sizeof(PolyGT4);
    p->words = 12;
    p->code = 0x3C;
    p->r0 = p->r2 = r;
    p->g0 = p->g2 = g;
    p->b0 = p->b2 = b;
    p->r1 = p->r3 = toR;
    p->g1 = p->g3 = toG;
    p->b1 = p->b3 = toB;
    p->clut = glyph->clut;
    p->u0 = p->u2 = glyph->u;
    p->u1 = p->u3 = glyph->u + 1;
    p->v0 = p->v1 = glyph->v;
    p->v2 = p->v3 = glyph->v + 1;
    p->x0 = p->x2 = x;
    p->x1 = p->x3 = x + width;
    p->y0 = p->y1 = y;
    p->y2 = p->y3 = y + 10;
    p->tpage = (glyph->foot >> 7 & 0x100) >> 4 | (glyph->foot >> 8 & 15);
    LEFT(b);
    AddPrim(D_80088A14, p);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A7AC);
#else
void func_8001527C(s32 x, s32 y, s32 w, s32 h, s32 color, s32 seeThrough);
#define VOLUME_OFF 0x8000
/* a volume (0 to 100): a bar from green to yellow, and from there to red; dark if it is off */
void func_8001A7AC(s32 x, s32 y, s32 volume) {
    u32 percent = volume & 0x7F;
    s32 dark = volume & VOLUME_OFF ? 2 : 0;
    s32 at = 0;
    u32 red = 0;
    u32 less = 0;
    u32 i;
    for (i = 0; i < 100; i += 4) {
        func_8001527C(x + i, y, 1, 10, 21, 0);
    }
    if (percent >= 50) {
        s32 full = 128 >> dark;
        func_8001A698(x, y, 50, 0, full, 0, full, full, 0);
        percent -= 50;
        at = 50;
        red = 128;
    }
    if (percent != 0) {
        u32 more = percent * 0x28F5C >> 16; /* * 128 / 50 */
        if (red != 0) {
            less = more;
        }
        func_8001A698(x + at, y, percent, red >> dark, 128 >> dark, 0, (red + more) >> dark, (128 - less) >> dark, 0);
    }
    func_8001527C(x, y, 100, 10, 25, 0);
    LEFT(25 * 4);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A91C);
#else
typedef struct {
    /* 0x0 */ u16 x0, y0, x1, y1;
    /* 0x8 */ u16 color;
} MenuLine; /* size = 0xA */
void func_80015C90(MenuLine* line, s32 dx, s32 dy, s32 shorter);
/* what a button does with each of the types */
typedef struct {
    /* 0x0 */ u16 x, y;
    /* 0x4 */ u16 text[3]; /* | 0x8000: it ends at x */
} ButtonText; /* size = 0xA */
#define BUTTON_LINES 22
#define BUTTON_TEXTS 11
extern MenuLine D_80077E04[BUTTON_LINES]; /* from the texts to the buttons */
#define LINE_NOT_1 0x8000 /* (at x0) not with type 1 */
extern ButtonText D_80077EE0[BUTTON_TEXTS];
#define CONTROLS_SHOWN 0x80
#define GLYPH_CONTROLLER 9
/* the picture of the controller, with what its buttons do */
void func_8001A91C(void) {
    u8 number[8];
    MenuLine* line;
    s32 i;
    for (i = 0; i < BUTTON_TEXTS; i++) {
        ButtonText* b = &D_80077EE0[i];
        s32 type = MENU->controls & ~CONTROLS_SHOWN;
        s32 x = b->x;
        s32 y = b->y;
        if (b->text[0] & 0x8000) {
            x -= text_width(FONT_SMALL, D_80078018[b->text[type] & 0x7FFF]);
        }
        func_8001597C(FONT_SMALL, x, y, D_80078018[b->text[type] & 0x7FFF], 20);
    }
    for (line = D_80077E04; line < &D_80077E04[BUTTON_LINES]; line++) {
        if ((MENU->controls & ~CONTROLS_SHOWN) == 1 && line->x0 & LINE_NOT_1) {
            continue;
        }
        func_80015C90(line, 0, 0, 0);
        func_80015C90(line, 1, 0, 1);
        func_80015C90(line, 0, 1, 0);
    }
    func_80015738(GLYPH_CONTROLLER, 160 - (D_800B2F3C[GLYPH_CONTROLLER].width >> 1), 100, 20, 0, 0);
    func_80015738(11, 50, 68, 20, 0, 0);
    func_80015738(12, 254, 68, 20, 0, 0);
    number[0] = '1' + (MENU->controls & ~CONTROLS_SHOWN);
    number[1] = 0;
    func_8001597C(FONT_BIG, 160 - text_width(FONT_BIG, number) / 2, 82, number, 20);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001AB78);
#else
#define CHANGE_GOES_ON 1 /* a button is down */
#define CHANGE_OVER 2
extern u16 D_80077F50[]; /* what is said to try how loud that is */
#define SPEECH_SAMPLES 45
void func_8004C490(s32 id);
/* when a volume was changed: how loud that is */
void func_8001AB78(void) {
    if (MENU->soundChange & CHANGE_OVER) {
        MENU->soundChange = 0;
        func_80015214(SOUND_TEST, D_80077B34.soundVolume);
    }
    if (MENU->musicChange & CHANGE_OVER) {
        MENU->musicChange = 0;
        if (!(MENU->flags & 1)) {
            func_80015214(SOUND_TEST, D_80077B34.musicVolume);
        }
    }
    if (MENU->speechChange & CHANGE_OVER) {
        if (MENU->flags & 1) {
            func_8004C490(D_80077F50[MENU->speechSample]);
            MENU->speechSample++;
            if (MENU->speechSample >= SPEECH_SAMPLES) {
                MENU->speechSample = 0;
            }
        } else {
            func_80015214(SOUND_TEST, D_80077B34.speechVolume);
        }
        MENU->speechChange = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001AC88);
#else
extern s32 D_80077754;  /* how many motors the controller has */
extern s32 D_8009AE88;  /* the music (-1: none) */
extern s32 D_80077AEC;  /* the speech's volume, as the stream has it */
void func_80010000(s32 a);
void func_80010BEC(s32 vibration);
void func_80013218(s32 voice);
void func_80030B38(s32 start);
void func_8001525C(void);
/* a volume goes up or down while a button is held: CHANGE_GOES_ON if it does */
s32 func_8001E764(s32 less, s32 more, u16* volume, u8* on, s32 speech);
static inline void toggle_vibration(void) {
    if (D_80077754 != 0) {
        D_80077B34.vibration ^= 1;
        func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
        if (D_80077B34.vibration) {
            func_80010BEC(7);
        } else {
            func_80010000(1);
        }
    } else {
        D_80077B34.vibration = 0;
    }
}
static inline void toggle_stereo(void) {
    D_80077B34.stereo ^= 1;
    func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
    func_80013218(0);
    func_80013218(1);
}
static inline void toggle_subtitles(void) {
    D_80077B34.subtitles ^= 1;
    func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
    if (!D_80077B34.subtitles) { /* (one of both there is always) */
        D_80077B34.speech = 1;
    }
}
/* the page of options: what the buttons do; `option` is the marked one */
void func_8001AC88(s32 option, s32 title) {
    s32 new = D_80086368 & (BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN | BUTTON_CROSS);
    s32 less = D_80086408 & BUTTON_LEFT;
    s32 more = D_80086408 & BUTTON_RIGHT;
    s32 sideways = D_80086368 & (BUTTON_LEFT | BUTTON_RIGHT);
    s32 silent = title && D_8009AE88 == -1;
    if (MENU->slide != 0) {
        MENU->slide += MENU->slide < 0 ? 2 : -2;
        new &= ~BUTTON_CROSS;
    }
    if (new & BUTTON_UP && MENU->slide == 0) {
        func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
        if (MENU->line == 0) {
            MENU->line = D_80078568;
        } else {
            MENU->slide = 18;
        }
        MENU->line--;
    } else if (new & BUTTON_DOWN && MENU->slide == 0) {
        func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
        MENU->line++;
        if (MENU->line >= D_80078568) {
            MENU->line = 0;
        } else {
            MENU->slide = -18;
        }
    } else if (new & BUTTON_CROSS) {
        switch (option) {
        case LINE_VIBRATION:
            toggle_vibration();
            break;
        case LINE_STEREO:
            toggle_stereo();
            break;
        case LINE_SUBTITLES:
            toggle_subtitles();
            break;
        case LINE_SPEECH:
            D_80077B34.speech ^= 1;
            if (D_80077B34.speech) {
                MENU->speechChange |= CHANGE_OVER;
            } else {
                D_80077B34.subtitles = 1;
            }
            if (D_80077B34.speechVolume == 0) {
                D_80077B34.speech = 0;
            }
            break;
        case LINE_MUSIC:
            D_80077B34.music ^= 1;
            if (D_80077B34.music) {
                MENU->musicChange |= CHANGE_OVER;
            }
            if (D_80077B34.musicVolume == 0) {
                D_80077B34.music = 0;
            }
            func_80030B38(silent);
            break;
        case LINE_SOUND:
            D_80077B34.sound ^= 1;
            if (D_80077B34.sound) {
                MENU->soundChange |= CHANGE_OVER;
            }
            if (D_80077B34.soundVolume == 0) {
                D_80077B34.sound = 0;
            }
            break;
        case LINE_CONTROLS:
        case LINE_CREDITS:
            func_800151BC(MENU->menu);
            MENU->menu = option == LINE_CONTROLS ? MENU_CONTROLS : MENU_CREDITS;
            MENU->held = 0;
            func_8001525C();
            func_80015214(SOUND_CHOOSE, D_80077B34.soundVolume);
            break;
        }
    }
    if (less || more) {
        switch (option) {
        case LINE_SOUND:
            MENU->soundChange = func_8001E764(less, more, &D_80077B34.soundVolume, &D_80077B34.sound, 0);
            break;
        case LINE_MUSIC: {
            s32 on = D_80077B34.music;
            MENU->musicChange = func_8001E764(less, more, &D_80077B34.musicVolume, &D_80077B34.music, 0);
            if (MENU->musicChange != on) {
                func_80030B38(silent);
            }
            break;
        }
        case LINE_SPEECH:
            MENU->speechChange = func_8001E764(less, more, &D_80077B34.speechVolume, &D_80077B34.speech, 1);
            D_80077AEC = (D_80077B34.speechVolume * 0x3FFF >> 8) + 1;
            break;
        }
    } else {
        if (MENU->soundChange & CHANGE_GOES_ON) {
            MENU->soundChange = CHANGE_OVER;
        }
        if (MENU->musicChange & CHANGE_GOES_ON) {
            MENU->musicChange = CHANGE_OVER;
        }
        if (MENU->speechChange & CHANGE_GOES_ON) {
            MENU->speechChange = CHANGE_OVER;
        }
    }
    func_8001AB78();
    if (sideways) {
        switch (option) {
        case LINE_STEREO:
            toggle_stereo();
            break;
        case LINE_SUBTITLES:
            toggle_subtitles();
            break;
        case LINE_VIBRATION:
            toggle_vibration();
            break;
        }
    }
    if (D_80077754 == 0) {
        D_80077B34.vibration = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001B2F4);
#else
/* the game's name, in two pictures one below the other */
void func_8001B2F4(s32 x, s32 y) {
    y <<= MENU->big;
    func_80015524(0, x, y, 0, 120, 20, 0, 0);
    func_80015524(1, x, y + (120 << MENU->big), 0, 120, 20, 0, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001B390);
#else
/* a page of the title's menu: the options */
void func_8001B390(void) {
    s32 back = 0;
    if ((D_80086408 & (BUTTON_START | BUTTON_SELECT)) == (BUTTON_START | BUTTON_SELECT) || D_80077B6A) {
        MENU->held++;
        if (MENU->held > LEAVE_AFTER || D_80077B6A) {
            back = 1;
        }
    } else {
        MENU->held = 0;
    }
    MENU->page = LINE_OPTIONS;
    MENU->line = MENU->option;
    func_80017234(1);
    if (D_80086368 & BUTTON_TRIANGLE) {
        back = 1;
        func_8001525C();
    }
    func_8001AC88(D_80078560[MENU->option], 1);
    MENU->option = MENU->line;
    if (back) {
        func_800151E4();
        func_80015214(SOUND_BACK, D_80077B34.soundVolume);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001B4A4);
#else
/* the page of the controls' types: one is chosen */
void func_8001B4A4(void) {
    s32 type = MENU->controls & ~CONTROLS_SHOWN;
    s32 new, back;
    if (MENU->controls == 0) {
        MENU->controls = D_80077B34.controls | CONTROLS_SHOWN;
        type = MENU->controls & ~CONTROLS_SHOWN;
    }
    new = D_80086368;
    back = new & BUTTON_TRIANGLE;
    func_80015BE8(LINE_CONTROLS_TITLE);
    func_8001A550(TEXT_CANCEL, 24, 216);
    func_8001A5EC(TEXT_SELECT, 276, 216);
    func_8001A91C();
    func_8001D108(16, 16, 288, 208, FRAME_HALF, 13);
    func_8001B2F4(56, 8);
    if (new & BUTTON_LEFT) {
        type = type != 0 ? type - 1 : 2;
        func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
    }
    if (new & BUTTON_RIGHT) {
        type = type < 2 ? type + 1 : 0;
        func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
    }
    if (new & BUTTON_CROSS) {
        func_800151E4();
        D_80077B34.controls = type;
        func_80015214(SOUND_CHOOSE, D_80077B34.soundVolume);
    }
    if ((D_80086408 & (BUTTON_START | BUTTON_SELECT)) == (BUTTON_START | BUTTON_SELECT)) {
        MENU->held++;
        if (MENU->held > LEAVE_AFTER) {
            D_80077B6A = 1;
            back = 1;
        }
    } else {
        MENU->held = 0;
    }
    if (back) {
        func_800151E4();
        if (!D_80077B6A) {
            func_80015214(SOUND_BACK, D_80077B34.soundVolume);
        }
    }
    MENU->controls = type | CONTROLS_SHOWN;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001B69C);
#else
/* The credits' text: first where each line begins, from the start of it all. Codes in a line: \y yellow, \b blue,
 * \m0 centered, \m1 in two columns (the second one begins after a 1), then the text. */
u8* func_8001B69C(s32 line, u16* credits) {
    return (u8*)credits + credits[line];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001B6B0);
#else
extern u16 D_801FD800[]; /* the credits (or what else is read from the card or VRAM) */
/* a line of the credits: its text to `text`, its color (as light as that) to color 0; how it stands */
s32 func_8001B6B0(u8** text, s32* line, s32 mode, s32 light) {
    u8* p = func_8001B69C(*line, D_801FD800);
    D_80077B90[0][0] = light;
    D_80077B90[0][1] = light;
    D_80077B90[0][2] = light;
    if (p[0] == '\\') {
        switch (p[1]) {
        case 'y':
            D_80077B90[0][2] = 0;
            p += 2;
            break;
        case 'b':
            D_80077B90[0][0] = 0;
            D_80077B90[0][1] = 0;
            if (D_80077B90[10][2] < (light & 0xFF)) {
                D_80077B90[0][2] = D_80077B90[10][2];
            }
            p += 2;
            break;
        case 'm':
            mode = p[2] - '0';
            p += 3;
            break;
        }
    }
    *text = p;
    return mode;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001B794);
#else
extern DispEnv D_80088898[2];
extern DrawEnv D_800888C0[2];
extern s32 D_80077928; /* which one is drawn into */
extern s32 D_800B2F14; /* the credits: which lines of the picture come first (0, 1) */
extern Rect D_80077FAC; /* where their text is in VRAM */
void func_80015330(s32 color); /* a few pixels in the corner, at once */
void func_80061934(s32 mode);  /* DrawSync */
s32 func_8006189C(s32 on);     /* SetDispMask */
void func_80061DD8(DrawEnv* env); /* PutDrawEnv */
void func_80061E98(DispEnv* env); /* PutDispEnv */
void func_80063C90(Rect* from, void* to); /* StoreImage */
void func_80063F70(DrawEnv* env, s32 x, s32 y, s32 w, s32 h); /* SetDefDrawEnv */
void func_80064024(DispEnv* env, s32 x, s32 y, s32 w, s32 h); /* SetDefDispEnv */
s32 VSync(s32 mode);
/* the credits begin: a picture of 480 lines, interlaced; and their text comes from VRAM */
void func_8001B794(void) {
    Rect corner;
    MENU->dark = 4;
    MENU->big = 1;
    func_8006189C(0);
    func_80063F70(&D_800888C0[0], 0, 0, 320, 480);
    func_80063F70(&D_800888C0[1], 0, 0, 320, 480);
    func_80064024(&D_80088898[0], 0, 0, 320, 480);
    func_80064024(&D_80088898[1], 0, 0, 320, 480);
    D_80088898[0].interlaced = 1;
    D_80088898[1].interlaced = 1;
    D_800888C0[0].drawShown = 0;
    D_800888C0[1].drawShown = 0;
    D_800888C0[0].clears = 1;
    D_800888C0[1].clears = 1;
    func_80061E98(&D_80088898[D_80077928]);
    func_80061DD8(&D_800888C0[D_80077928]);
    func_8006189C(0);
    VSync(1);
    func_80015330(21);
    func_80015330(20);
    VSync(1);
    corner.x = 0;
    corner.y = 0;
    corner.w = 4;
    corner.h = 4;
    func_80063C90(&corner, D_801FD800); /* (only every other line is drawn into: is it the first one?) */
    if (*(u8*)D_801FD800 == 0) {
        VSync(1);
        D_800B2F14 = 0;
    }
    func_80061934(0);
    func_80063C90(&D_80077FAC, D_801FD800);
    func_80061934(0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001B950);
#else
/* to the credits, from another menu */
void func_8001B950(void) {
    D_800B2F14 = 1;
    MENU->saved.draw[0] = D_800888C0[0];
    MENU->saved.draw[1] = D_800888C0[1];
    MENU->saved.disp[0] = D_80088898[0];
    MENU->saved.disp[1] = D_80088898[1];
    func_8001B794();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001BA88);
#else
extern u8 D_80077FB4[90]; /* the credits' brightness: from the edge of the picture on */
#define CREDITS_LINES 359
#define CREDITS_HEIGHT 180 /* so high is the part of the picture that shows them */
/* the credits, as far as they are; 1: they are over */
s32 func_8001BA88(void) {
    s32 over = 0;
    s32 shown = 0;
    s32 y = 0; /* from the start of them all */
    s32 top = (MENU->credits >> 16) + D_800B2F14;
    s32 end = top + (CREDITS_HEIGHT << MENU->big);
    TextLine* title = &D_800783F8[LINE_CREDITS_TITLE];
    u8* text;
    s32 line;
    if (MENU->dark >= 2) {
        MENU->dark--;
    }
    text = D_80078018[TEXT_CREDITS];
    func_8001597C(title->font, func_800170EC(160, FONT_BIG, text), title->y << MENU->big, text, 30);
    func_8001A550(TEXT_EXIT, 0, 0);
    MENU->blend = 2;
    for (line = 0; line < CREDITS_LINES; line++) {
        if (top < y && y < end) {
            s32 at = y - top + (58 << MENU->big);
            s32 light = (y - top) >> MENU->big; /* (darker at both edges) */
            s32 mode, width;
            if (light >= 90) {
                light = 179 - light;
                if (light >= 90) {
                    light = 0;
                }
            }
            if (light < 0) {
                light = 0;
            }
            mode = func_8001B6B0(&text, &line, 0, D_80077FB4[light]);
            width = text_width(FONT_BIG, text);
            if (mode == 0) {
                func_8001597C(FONT_BIG, 160 - (width >> 1), at, text, 0);
            } else if (mode == 1) {
                func_8001597C(FONT_BIG, 136 - width, at, text, 0);
                text += MENU->count + 1;
                func_8001597C(FONT_BIG, 160, at, text, 0);
            }
            shown++;
        }
        y += 18 << MENU->big;
    }
    MENU->blend = 0;
    MENU->credits += 1 << 16;
    if (shown == 0 && MENU->credits >> 16 > CREDITS_HEIGHT << MENU->big) {
        MENU->credits = 0;
        func_8001B794();
        over = 1;
    }
    func_8001B2F4(56, 8);
    return over;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001BD58);
#else
/* the page of the credits; at the game's end the rating comes after them */
void func_8001BD58(void) {
    s32 over = func_8001BA88();
    s32 back = D_80086368 & BUTTON_TRIANGLE;
    if (over && MENU->menu == MENU_END) {
        back = 1;
    }
    if ((D_80086408 & (BUTTON_START | BUTTON_SELECT)) == (BUTTON_START | BUTTON_SELECT) || D_80077B6A) {
        MENU->held++;
        if (MENU->held > LEAVE_AFTER) {
            back = 1;
            D_80077B6A = 1;
        }
    } else {
        MENU->held = 0;
    }
    if (back) {
        MENU->dark = 3;
        MENU->big = 0;
        func_8006189C(0);
        VSync(1);
        D_800888C0[0] = MENU->saved.draw[0];
        D_800888C0[1] = MENU->saved.draw[1];
        D_80088898[0] = MENU->saved.disp[0];
        D_80088898[1] = MENU->saved.disp[1];
        if (MENU->menu == MENU_END) {
            MENU->menu = MENU_RATING;
        } else {
            func_800151E4();
        }
        if (!D_80077B6A) {
            func_80015214(SOUND_BACK, D_80077B34.soundVolume);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001BF7C);
#else
/* a number's last digit, the two before it, and the rest (no more than that) */
void func_8001BF7C(u32 n, u32 most, u32* rest, u32* two, u32* last) {
    u32 one = n % 10;
    u32 tens = (n - one) / 10;
    u32 digits = tens % 100;
    *last = one;
    *two = digits;
    *rest = (tens - digits) / 100;
    if (*rest > most) {
        *rest = most;
    }
    if (*two > 99) {
        *two = 99;
    }
    if (*last > 99) {
        *last = 99;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001C04C);
#else
#define LEVELS 11
/* what was counted while the game was played */
typedef struct {
    /* 0x00 */ s32 unk0[12];
    /* 0x30 */ u32 time[LEVELS];
    /* 0x5C */ s32 unk5C[LEVELS];
} Statistics;
AT(Statistics, unk5C, 0x5C);
extern Statistics D_800B88A0;
extern char D_8007E418[]; /* "%s: %s" */
extern char D_8007E420[]; /* "%d" */
extern char D_8007E424[]; /* "%03d:%02d:%02d" */
extern char D_8007E434[]; /* "%04d:%02d:%02d" */
s32 func_8004E774(void);  /* how good that was */
/* the page of the rating, when the game is over: two numbers for each level, and the second ones' sum */
void func_8001C04C(void) {
    char line[64];
    u32 rest, two, last;
    u32 sum = 0;
    s32 y = 60;
    s32 i;
    sprintf(line, D_8007E418, D_80078018[TEXT_RATING], D_80078018[TEXT_RATINGS + func_8004E774()]);
    func_8001597C(FONT_BIG, func_800170EC(160, FONT_BIG, (u8*)line), 42, (u8*)line, 30);
    for (i = 0; i < LEVELS; i++) {
        func_8001597C(FONT_SMALL, 28, y, D_80078018[TEXT_LEVELS + i], 20);
        last = D_800B88A0.time[i];
        sum += last;
        func_8001BF7C(last, 999, &rest, &two, &last);
        sprintf(line, D_8007E420, D_800B88A0.unk5C[i]);
        func_8001597C(FONT_SMALL, 208, y, (u8*)line, 20);
        sprintf(line, D_8007E424, rest, two, last);
        func_8001597C(FONT_SMALL, 223, y, (u8*)line, 20);
        y += 13;
    }
    func_8001BF7C(sum, 9999, &rest, &two, &last);
    sprintf(line, D_8007E434, rest, two, last);
    func_8001597C(FONT_SMALL, 217, y, (u8*)line, 28);
    func_8001A550(TEXT_EXIT, 0, 0);
    func_8001D108(16, 16, 288, 208, FRAME_HALF, 13);
    func_8001B2F4(56, 8);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001C284);
#else
void func_8001C284(void) {
    func_8001C04C();
    if (D_80086368 & BUTTON_TRIANGLE) {
        MENU->leave = LEAVE_GO_ON;
        func_80015214(SOUND_BACK, D_80077B34.soundVolume);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001C2D4);
#else
extern u8 D_80078584[]; /* the lines of the page for tests, */
extern u8 D_80078588;   /* so many */
extern u16 D_80099110;  /* how many sounds are loaded */
extern s32 D_800B6AE4;  /* the player cannot die */
#define LAST_MOVIE 11
void func_80014750(void);
void func_80015F5C(s32 movie);
void func_8001DD08(s32 what);
void func_8001F228(s32 what);
/* the title's page for tests: a level's name, sounds, movies, a player who cannot die */
void func_8001C2D4(void) {
    s32 more = D_80086368 & BUTTON_RIGHT;
    s32 less = D_80086368 & BUTTON_LEFT;
    s32 line, i, y;
    char number[64];
    func_80015BE8(LINE_TEST);
    func_8001A550(TEXT_EXIT, 0, 0);
    if (D_80086368 & BUTTON_TRIANGLE) {
        func_8001525C();
        func_80015214(SOUND_BACK, D_80077B34.soundVolume);
        MENU->menu = MENU_TITLE;
        if (D_80086368 & BUTTON_TRIANGLE) {
            func_80014750();
            func_8001525C();
            MENU->menu = MENU_TITLE;
        }
    }
    if (D_80086368 & BUTTON_UP) {
        if (MENU->testLine == 0) {
            MENU->testLine = D_80078588;
        }
        MENU->testLine--;
        func_8001525C();
        func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
    }
    if (D_80086368 & BUTTON_DOWN) {
        MENU->testLine++;
        if (MENU->testLine == D_80078588) {
            MENU->testLine = 0;
        }
        func_8001525C();
        func_80015214(SOUND_MOVE, D_80077B34.soundVolume);
    }
    line = D_80078584[MENU->testLine];
    if (line == LINE_TEST_LEVEL) {
        if (more && MENU->level < LEVELS - 1) {
            MENU->level++;
        }
        if (less && MENU->level != 0) {
            MENU->level--;
        }
    }
    if (line == LINE_TEST_SOUND) {
        if (more && MENU->testSound < D_80099110) {
            MENU->testSound++;
        }
        if (less && MENU->testSound != 0) {
            MENU->testSound--;
        }
        if (D_80086368 & BUTTON_CROSS) {
            func_8001525C();
            func_80015214(MENU->testSound, D_80077B34.soundVolume);
        }
    }
    if (line == LINE_TEST_IMMORTAL && (less || more)) {
        D_800B6AE4 ^= 1;
    }
    if (line == LINE_TEST_MOVIE) {
        if (more && MENU->movie < LAST_MOVIE) {
            MENU->movie++;
        }
        if (less && MENU->movie != 0) {
            MENU->movie--;
        }
        if (D_80086368 & BUTTON_CROSS) {
            func_8001F228(0);
            func_80015F5C(MENU->movie);
            func_8001F228(1);
            func_80014750();
            func_8001DD08(0);
            VSync(0);
            func_8006189C(1);
        }
    }
    for (i = 0; i < D_80078588; i++) {
        TextLine* t = &D_800783F8[D_80078584[i]];
        func_8001597C(t->font, t->x, t->y, D_80078018[t->text], D_80078584[i] == line ? 17 : t->color);
    }
    y = D_800783F8[D_80078584[0]].y;
    func_8001597C(FONT_BIG, 96, y, D_80078018[TEXT_LEVELS + MENU->level], 7);
    y += 18;
    for (i = 1; i < D_80078588; i++) {
        switch (D_80078584[i]) {
        case LINE_TEST_SOUND:
            sprintf(number, D_8007E384, MENU->testSound);
            func_8001597C(FONT_BIG, 96, y, (u8*)number, 7);
            break;
        case LINE_TEST_MOVIE:
            sprintf(number, D_8007E384, MENU->movie);
            func_8001597C(FONT_BIG, 96, y, (u8*)number, 7);
            break;
        case LINE_TEST_IMMORTAL:
            if (D_800B6AE4) {
                func_8001597C(FONT_BIG, 116, y, D_80078018[TEXT_ON], 7);
            } else {
                func_8001597C(FONT_BIG, 116, y, D_80078018[TEXT_OFF], 25);
            }
            break;
        default: /* (there is none; a variable that nothing sets says here if it is on) */
            func_8001597C(FONT_BIG, 96, y, D_80078018[TEXT_OFF], 25);
            break;
        }
        y += 18;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001C808);
#else
/* color 1 goes up and down between dark and light green */
void func_8001C808(void) {
    u8* color = D_80077B90[1];
    if (!(color[3] & 1)) {
        if (color[1] > 32) {
            color[1] -= 16;
            return;
        }
    } else if (color[1] < 128) {
        color[1] += 16;
        return;
    }
    color[3] ^= 1;
}
#endif
