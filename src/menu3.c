#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "text.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001C868);
#else
#include "task.h"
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
#define DEPTHS 1038
extern u32 D_80086824[2][DEPTHS]; /* the two frames' lists, */
extern u8* D_80088A1C[3];         /* packets, */
extern DispEnv D_80088898[2];     /* and places in VRAM */
extern DrawEnv D_800888C0[2];
extern s32 D_80077928;            /* which one is drawn into */
s32 VSync(s32 mode);
void SetGeomOffset(s32 x, s32 y);
void func_80061934(s32 mode);     /* DrawSync */
s32 func_8006189C(s32 on);        /* SetDispMask */
void func_80061B48(Rect* rect, void* data);      /* LoadImage */
void func_80061BA8(Rect* rect, s32 x, s32 y);    /* MoveImage */
void func_80061C60(u32* list, s32 n);            /* ClearOTagR */
void func_80061D68(u32* list);                   /* DrawOTag */
void func_80061DD8(DrawEnv* env);                /* PutDrawEnv */
void func_80061E98(DispEnv* env);                /* PutDispEnv */
s32 func_80063F0C(void* colors, s32 x, s32 y);   /* LoadClut */

extern u8* D_80078018[]; /* the texts */
#define TEXT_LEVEL_NAMES 1 /* (of files) */
#define TEXT_FAILED 16
#define TEXT_KILLED 22 /* who has been, and what: eight */
#define TEXT_QUIT 110
#define TEXT_CONTINUE 111
#define TEXT_RESTART 142
#define TEXT_SELECT 169
#define TEXT_LEVELS 174
#define TEXT_LOAD_GAME 195
/* a menu's buttons (D_80086368: new, D_80086408: down) */
#define BUTTON_X 0x40
#define BUTTON_UP 0x1000
#define BUTTON_RIGHT 0x2000
#define BUTTON_DOWN 0x4000
#define BUTTON_LEFT 0x8000
extern s32 D_80086368, D_80086408;
/* a button that is held counts again and again: */
extern s32 D_80077B64; /* these do */
extern s32 D_80077B60; /* the one that is held, -1: none */
extern u8 D_80077B68;  /* the frames until then */
extern u8 D_80077B69;  /* it has once */
extern u8 D_80077B6A;  /* start and select were held: all pages go back to the title */
extern u8 D_80077B35;  /* music on (options) */
extern u8 D_80077B54;  /* the title: 0, it still looks for a memory card */
extern s32 D_80077B58; /* the menus' pictures are in VRAM */
extern s32 D_80077B20; /* frames the level's name is shown yet, */
extern s32 D_80077B24; /* a message */
extern u8* D_800B3D18; /* it */
extern struct { u16 color[256]; } D_800B3D1C; /* the title's picture's colors */
extern s32 D_800B3F24[8]; /* the last buttons (stream.c) */
/* how a menu ends (over) */
enum { OVER_DONE = 1, OVER_QUIT, OVER_LOADED };
void func_80015F5C(s32 movie);
void func_80017120(void);
void func_8001B950(void);
void func_8001DD08(s32 what);
void func_8001E848(void);
void func_8001F228(s32 what); /* the memory card (memcard.c) */
void func_80030B38(s32 menu);
/* the menus begin, with that page */
void func_8001C868(s32 page) {
    TextState* m = &D_800B3BCC;
    func_8001E848();
    D_80077B20 = 0;
    D_80077B24 = 0;
    D_800B3D18 = NULL;
    m->unk4E = 0;
    m->item = 0;
    m->unk1C = 0;
    m->blend = 0;
    m->unk1 = 0;
    m->deaf = 0;
    m->unk1A = 0;
    m->unk4 = 0;
    m->unk17 = 0;
    m->frames = 0;
    m->seconds = 0;
    m->unk10 = 0;
    m->idle = 0;
    m->held = 0;
    m->unk14 = 0;
    m->unk13 = 0;
    m->page = page;
    m->unk26 = page;
    m->unk28 = 0;
    m->unk15 = 0;
    m->unk46 = 0;
    m->scroll = 0;
    m->unkC = 0;
    m->over = 0;
    m->right = 320;
    m->unk2 = 0;
    D_80077B6A = 0;
    m->backdrop = 0;
    m->clip = 0;
    m->clipped = 0;
    D_80077B64 = BUTTON_UP | BUTTON_DOWN;
    func_8008470C(D_800B3F24, 0, sizeof(D_800B3F24));
    m->dark = 0;
    m->big = 0;
    m->flags &= ~1;
    if (page == PAGE_LEVEL) {
        func_80017120();
    } else if (page == PAGE_THE_END) {
        func_8001B950();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001C9A0);
#else
void func_800131C8(void);
/* a movie between two pages, and the title's picture again */
static inline void playMovie(s32 movie) {
    func_8001F228(0);
    func_80015F5C(movie);
    func_8001F228(1);
    D_800B3BCC.clut = func_80063F0C(&D_800B3D1C, 320, 511);
    func_80061934(0);
    func_8001DD08(0);
    func_80030B38(1);
}
/* the title's line "Movies" */
void func_8001C9A0(void) {
    func_800131C8();
    playMovie(11);
    D_800B3BCC.deaf = 30;
    D_800B3BCC.page = PAGE_TITLE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CA1C);
#else
void func_80014750(void);
void func_80016760(void);
void func_80016830(void);
void func_80019A74(void);
void func_8001A164(void);
void func_8001B390(void);
void func_8001B4A4(void);
void func_8001BD58(void);
void func_8001C284(void);
void func_8001C2D4(void);
void func_8001D758(void);
/* a frame of the page, and what the next one finds if it is another */
void func_8001CA1C(void) {
    TextState* m = &D_800B3BCC;
    u32 page = m->page;
    if (m->deaf != 0) {
        m->deaf--;
    }
    switch (page) {
    case PAGE_TITLE:
        func_80016830();
        break;
    case PAGE_SAVES:
    case PAGE_LOAD:
        func_8001A164();
        break;
    case PAGE_OPTIONS:
        func_8001B390();
        break;
    case PAGE_DEBUG:
        func_8001C2D4();
        break;
    case PAGE_MOVIE:
        func_8001C9A0();
        break;
    case PAGE_LEVEL:
        func_80019A74();
        break;
    case PAGE_CARD:
        func_80016760();
        break;
    case PAGE_CONTROLS:
        func_8001B4A4();
        break;
    case PAGE_CREDITS:
    case PAGE_THE_END:
        func_8001BD58();
        break;
    case PAGE_LOAD_FAILED:
        func_8001D758();
        break;
    case PAGE_RATING:
        func_8001C284();
        break;
    }
    if (m->over == 0 && page != m->page) {
        m->idle = 0;
        m->held = 0;
        switch (m->page) {
        case PAGE_TITLE:
            m->unk15 = 0;
            m->unk1B = 0;
            break;
        case PAGE_LEVEL:
            m->unk15 = 0;
            break;
        case PAGE_DEBUG:
            func_80014750();
            break;
        case PAGE_CREDITS:
            func_8001B950();
            break;
        }
        m->scroll = 0;
        m->unk2 = 0;
    }
    if (++m->frames >= 60) {
        m->frames = 0;
        m->seconds++;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CC08);
#else
void func_8001164C(s32 width, s32 height, s32 clears, s32 unused);
/* the screen for the menus: 0, 0 is its corner */
void func_8001CC08(void) {
    func_8001164C(320, 240, 1, 1);
    D_800888C0[0].r = D_800888C0[1].r = 0;
    D_800888C0[0].g = D_800888C0[1].g = 0;
    D_800888C0[0].b = D_800888C0[1].b = 0;
    D_800888C0[0].x -= 160;
    D_800888C0[0].y -= 120;
    D_800888C0[1].x -= 160;
    D_800888C0[1].y -= 120;
    SetGeomOffset(160, 120);
    func_80061934(0);
    D_800B3BCC.clut = func_80063F0C(&D_800B3D1C, 320, 511);
    func_80061934(0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CCB8);
#else
/* the frame that is ready is shown, and drawing of the next one starts */
void func_8001CCB8(void) {
    D_80077928 = (D_80077928 + 1) % 2;
    func_80061E98(&D_80088898[D_80077928]);
    func_80061DD8(&D_800888C0[D_80077928]);
    if (D_800B3BCC.dark < 2) {
        func_8006189C(1);
    } else {
        D_800B3BCC.dark--;
    }
    func_8001DD08(2);
    func_80061D68(&D_80088A14[DEPTHS - 1]);
    D_80088A14 = ADDR24(D_80086824[D_80077928]);
    D_80088A08 = ADDR24(D_80088A1C[D_80077928]);
    func_80061C60(D_80088A14, DEPTHS);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CDEC);
#else
void func_8001CDEC(void) {
    func_80061934(0);
    VSync(0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CE14);
#else
s32 sprintf(char* to, const char* format, ...);
void* memcpy(void* to, const void* from, u32 n);
s32 func_800119B8(char* name, void* to, s32* size, s32 wait); /* reads a file */
extern u8 D_800BBCE4[];     /* files go here */
extern char D_8007E480[];   /* "c:\\zanzibar\\data\\vram\\front\\%s.VRM" */
extern Rect D_80077FAC;     /* 384, 432, 60 * 70 */
/* one of the pictures of such a file: 256 * 256 of 16 colors */
typedef struct {
    /* 0x0 */ u16 x, pad;
    /* 0x4 */ u16 y, pad2;
    /* 0x8 */ u16 pixels[256][64];
} FrontPicture; /* size = 0x8008 */
SIZE(FrontPicture, 0x8008);
typedef struct { u16 color[256]; } Colors;
/* the menus' pictures: where they are (glyphs), the title's colors, and all of them to VRAM */
void func_8001CE14(char* name) {
    char path[264];
    Rect rect;
    s32 size;
    s32* p;
    s32 n, i;
    rect.x = 448;
    rect.y = 256;
    rect.w = 64;
    rect.h = 256;
    size = 0;
    sprintf(path, D_8007E480, name);
    func_800119B8(path, D_800BBCE4, &size, 1);
    p = (s32*)D_800BBCE4;
    size = *p++;
    memcpy(D_800B2F3C, p, size);
    p += size >> 2;
    n = *p++;
    *(Colors*)&D_800B3D1C = *(Colors*)p;
    p += n * (sizeof(Colors) / 4);
    n = *p++;
    func_80061934(0);
    for (i = 0; i < n; i++) {
        FrontPicture* picture = (FrontPicture*)p;
        rect.x = picture->x;
        rect.y = picture->y;
        func_80061B48(&rect, picture->pixels);
        func_80061934(0);
        p = (s32*)(picture + 1);
    }
    func_80061B48(&D_80077FAC, p + 2);
    func_80061934(0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CFEC);
#else
extern char D_8007E4A4[]; /* "FRONT" */
void func_8001CFEC(void) {
    func_8001CE14(D_8007E4A4);
    D_80077B58 = 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D018);
#else
void func_8001D04C(s32 x, s32 y, s32 wider, s32 higher, s32 piece, u8* color, s32 partX, s32 partY);
void func_8001D018(s32 x, s32 y, s32 wider, s32 piece, u8* color) {
    func_8001D04C(x, y, wider, 0, piece, color, 0, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D04C);
#else
s32 func_80015524(s32 glyph, s32 x, s32 y, s32 width, s32 height, s32 color, s32 partX, s32 partY);
#define PIECE_SOLID 0x8000 /* not see-through */
#define PIECE_HALF 0x4000  /* half and half; if neither: added */
/* a piece of a menu's frame: so much larger than the picture, in that color */
void func_8001D04C(s32 x, s32 y, s32 wider, s32 higher, s32 piece, u8* color, s32 partX, s32 partY) {
    Glyph* g;
    if (!(piece & PIECE_SOLID)) {
        D_800B3BCC.blend = (piece & PIECE_HALF) ? 1 : 2;
    }
    D_80077B90[0][0] = color[0];
    D_80077B90[0][1] = color[1];
    D_80077B90[0][2] = color[2];
    g = &D_800B2F3C[piece & 0xFFF];
    LEFT(x);
    func_80015524(piece & 0xFFF, x, y, wider + g->width, higher + g->height, 0, partX, partY);
    D_800B3BCC.blend = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D108);
#else
#define CORNER 24 /* the size of a frame's corner, */
#define SIDE 32   /* and of the pieces between */
/* a frame with what is in it, from nine pieces; a low one has no sides */
void func_8001D108(s32 x, s32 y, s32 width, s32 height, s32 piece, s32 color) {
    u8* c = D_80077B90[color];
    s32 right = x + width - CORNER;
    s32 bottom = y + height - CORNER;
    s32 wider, higher;
    func_8001D018(x, y, 0, piece | 25, c);
    func_8001D018(right, y, 0, piece | 26, c);
    func_8001D018(x, bottom, 0, piece | 19, c);
    func_8001D018(right, bottom, 0, piece | 20, c);
    wider = right - x - SIDE;
    func_8001D04C(x + CORNER, y, wider, 0, piece | 24, c, 4, 0);
    func_8001D04C(x + CORNER, bottom, wider, 0, piece | 18, c, 4, 0);
    if ((u32)height > 2 * CORNER) {
        higher = bottom - y - SIDE;
        func_8001D04C(x, y + CORNER, 0, higher, piece | 21, c, 0, 4);
        func_8001D04C(right, y + CORNER, 0, higher, piece | 23, c, 0, 4);
        if (right != x && bottom != y) {
            func_8001D04C(x + CORNER, y + CORNER, wider, higher, piece | 22, c, 4, 4);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D304);
#else
#define FONT 60
#define FONT_SMALL 243
#define PICTURE_X 0x18F /* the button */
s32 func_80015B10(s32 font, u8* text);
void func_8001E414(s32 x, s32 y, s32 wider, s32 higher, s32 piece, u8* color, s32 partX, s32 partY);
void func_8001E5AC(s32 x, s32 y, s32 wider, s32 piece, u8* color);
void func_8001E60C(s32 font, u8* text, s32 x, s32 y, s32 color);
/* a line around x */
static inline void centered(s32 text, s32 x, s32 y, s32 color) {
    s32 width = func_80015B10(FONT, D_80078018[text]);
    func_8001E60C(PIECE_SOLID | FONT, D_80078018[text], x - width / 2, y, color);
}
/* over the level when it is over: which line is chosen, and why it is (what D_800B6AD8 was) */
void func_8001D304(s32 chosen, s32 x, s32 y, s32 why) {
    s32 width = func_80015B10(FONT_SMALL, D_80078018[TEXT_SELECT]);
    func_8001E5AC(264, 199, 0, PIECE_SOLID | PICTURE_X, D_80077B90[20]);
    func_8001E60C(PIECE_SOLID | FONT, D_80078018[TEXT_SELECT], 264 - (width + 5), 216, 7);
    func_8001E414(259 - (width + 5), 197, width + 25, 16, PIECE_HALF | 22, D_80077B90[20], 4, 4);
    centered(TEXT_LOAD_GAME, x, y, chosen == 0 ? 17 : 20);
    centered(TEXT_RESTART, x, y + 18, chosen == 1 ? 17 : 20);
    centered(TEXT_QUIT, x, y + 36, chosen == 2 ? 17 : 20);
    func_8001D108(x - 220, y - 146, 120, 72, PIECE_HALF, 13);
    if (why >= 6 && why < 14) {
        centered(TEXT_KILLED + why - 6, x, y + 76, 28);
        func_8001D108(x - 260, y - 74, 200, 48, PIECE_HALF, 15);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D578);
#else
/* A game could not be loaded. (func_8001E414 and func_8001E60C are for a level, where 0, 0 is the screen's middle, and not
 * its corner as in the menus.) */
void func_8001D578(s32 noButton, s32 x) {
    if (!noButton) {
        s32 width = func_80015B10(FONT_SMALL, D_80078018[TEXT_CONTINUE]);
        func_8001E5AC(424, 319, 0, PIECE_SOLID | PICTURE_X, D_80077B90[20]);
        func_8001E60C(PIECE_SOLID | FONT, D_80078018[TEXT_CONTINUE], 424 - (width + 5), 336, 7);
        func_8001E414(382, 317, 56, 16, PIECE_HALF | 22, D_80077B90[20], 4, 4);
    }
    centered(TEXT_LOAD_GAME, x + 160, 220, 20);
    centered(TEXT_FAILED, x + 160, 238, 20);
    func_8001D108(x - 60, 67, 120, 72, PIECE_HALF, 13);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D6D4);
#else
void func_8001D6D4(u8* text) {
    func_8001E60C(PIECE_SOLID | FONT, text, 330 - func_80015B10(FONT, text) / 2, 217, 28);
    D_800B3BCC.blend = 0;
    func_8001D108(95, 64, 150, 52, PIECE_SOLID, 15);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D758);
#else
void func_8001D758(void) {
    func_8001D578(0, 160);
    if (D_80086368 & BUTTON_X) {
        D_800B3BCC.over = OVER_DONE;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D79C);
#else
extern s32 D_800B6AD8; /* what becomes of the level (main.c) */
extern s32 D_8007774C; /* who has the input: INPUT_, pad.c */
#define INPUT_MENU 2
void func_80015214(s32 sound, s32 volume); /* a sound of the menus */
void func_80023B30(void);
s32 func_80030C44(void);
void func_8002EF0C(void); /* the level's sounds: silent, */
void func_8002EF70(void); /* and as they were */
/* The level is over (and goes on behind it): what is to come now; 0: a saved game (it is loaded), 1: the level again,
 * 2: the title */
s32 func_8001D79C(void) {
    s32 why = D_800B6AD8;
    s32 input, line, done;
    func_8001F228(1);
    line = 0;
    done = 0;
    input = D_8007774C;
    D_8007A0F4 = 0;
    do {
        D_8007774C = INPUT_MENU;
        D_80077B64 = 0;
        func_80023B30();
        func_8001D304(line, 160, 100, why);
        if (D_80086368 & BUTTON_UP) {
            if (line-- == 0) {
                line = 2;
            }
            func_80015214(1, D_80077B3C);
        } else if (D_80086368 & BUTTON_DOWN) {
            if (++line >= 3) {
                line = 0;
            }
            func_80015214(1, D_80077B3C);
        }
        if (D_80086368 & BUTTON_X) {
            func_80015214(0, D_80077B3C);
            if (line == 0) {
                s32 loaded;
                func_8002EF0C();
                loaded = func_80030C44();
                func_8002EF70();
                if (loaded != 1) {
                    continue;
                }
            }
            done = 1;
        }
    } while (!done);
    func_8001F228(0);
    D_8007A0F4 = 1;
    D_8007774C = input;
    return line;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D910);
#else
extern s16 D_80088A34; /* half of the picture's height (video.c) */
void func_800102A4(void);
void func_80012778(void);
void func_800129B8(s32 a);
void func_800136C8(void);
void func_80014678(void);
void func_800151BC(s32 page);
void func_8001525C(void);
void func_800175B4(s32 unused, s32 a);
/* The menus, from that page on until they are over. The title: the level to start with, + 16 if a saved game was loaded;
 * others: 0: to the title, 1: a game was loaded, 2: the level goes on */
s32 func_8001D910(s32 page) {
    TextState* m = &D_800B3BCC;
    s32 height = D_80088A34;
    s32 input, sound;
    func_800129B8(0);
    func_8001F228(1);
    input = D_8007774C;
    sound = D_8007A0F4;
    D_8007774C = INPUT_MENU;
    D_8007A0F4 = 0;
    func_8001CC08();
    func_8001C868(page);
    if (page == PAGE_TITLE) {
        func_8001525C();
        if (D_80077B54 != 0) {
            func_8001DD08(0);
            if (D_80077B58 == 0) {
                func_8001CFEC();
            }
        }
        m->level = 0;
        m->unk1B = 0;
        m->flags |= 1;
    }
    if (page == PAGE_TITLE || page == PAGE_14) {
        m->flags |= 1;
        if (D_80077B35 != 0 && D_80077B54 != 0) {
            func_80030B38(1);
        }
    } else {
        func_80014750();
        m->level = D_800B6AD4 & 15;
    }
    if (page == PAGE_LOAD) {
        func_800151BC(PAGE_LEAVE);
        func_800175B4(1, 1);
    }
    if (page == PAGE_THE_END || page == PAGE_RATING) {
        func_80014750();
        if (D_80077B35 != 0) {
            func_80030B38(1);
        }
    }
    while (m->over == 0) {
        func_800102A4();
        func_8001CCB8();
        func_800136C8();
        func_800129B8(0);
        func_80012778();
        func_8001CA1C();
        if (m->over == 0) {
            func_8001F228(2);
        }
        func_8001CDEC();
        if (D_80086408 != 0) {
            m->idle = 0;
        }
        if (m->idle > 30 * 60) {
            m->idle = 0;
            func_80014678();
            playMovie(2);
        }
        if (m->page == PAGE_LEAVE && m->over == 0) {
            m->over = OVER_DONE;
        }
    }
    if (page == PAGE_TITLE) {
        func_80014678();
    } else if (page != PAGE_THE_END && page != PAGE_RATING) {
        func_80014750();
    }
    func_80061934(0);
    func_8001164C(320, 256, 1, 1);
    D_8007A0F4 = sound;
    D_80088A34 = height;
    func_800129B8(1);
    D_8007774C = input;
    VSync(0);
    func_8001F228(0);
    if (page == PAGE_TITLE) {
        return m->over == OVER_LOADED ? m->level + 16 : m->level;
    }
    switch (m->over) {
    case OVER_DONE:
        func_8002EF70();
        return 2;
    case OVER_QUIT:
        func_80014678();
        return 0;
    case OVER_LOADED:
        func_80014678();
        return 1;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001DD08);
#else
extern s32 D_80077ADC;   /* the level whose pictures are in VRAM (load.c) */
extern char* D_80077B1C; /* "c:\\zanzibar\\data\\vram\\title\\TITLE.VRM" */
/* the title's picture: 0: from the disc, 1: it is to be behind the next frame, 2: (each frame) it gets there */
void func_8001DD08(s32 what) {
    Rect rect;
    s32 size;
    rect.x = 704;
    rect.y = 0;
    rect.w = 320;
    rect.h = 240;
    switch (what & 3) {
    case 0:
        size = 0;
        func_800119B8(D_80077B1C, D_800BBCE4, &size, 1);
        func_80061B48(&rect, D_800BBCE4);
        func_80061934(0);
        D_80077ADC = -1;
        break;
    case 1:
        D_800B3BCC.backdrop = 1;
        break;
    case 2:
        if (D_800B3BCC.backdrop != 0) {
            func_80061BA8(&rect, 0, D_800888C0[D_80077928].y);
            D_800B3BCC.backdrop = 0;
            func_80061934(0);
        }
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001DE0C);
#else
/* The bar over a level's picture while it loads (load.c counts: D_80077B4C is the part of the whole that the file is, that
 * is read now, D_80077B50 what was before). It grows by copies of 2 * 7 pixels of 24 bits each. */
extern s32 D_80077B4C, D_80077B50;
extern Rect D_800B3F1C; /* where they are */
extern u32 D_800B3F64;  /* so long it is, in VRAM's 16 bits */
void func_8001DE0C(u32 part) {
    u32 length = (part + D_80077B50) / 2 * 3;
    if (D_800B3F64 < length) {
        u32 at;
        for (at = D_800B3F64; at < length; at += 3) {
            func_80061BA8(&D_800B3F1C, at + 321, 448);
            func_80061934(0);
        }
        D_800B3F64 = length;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001DE9C);
#else
extern s32 D_800B2F30;
extern s32 D_800B2F34; /* the file's size, */
extern s32 D_800B2F38; /* and what of it was there the last time */
/* a file is going to be read, */
void func_8001DE9C(s32 size, s32 a) {
    D_800B2F30 = a;
    D_800B2F34 = size;
    D_800B2F38 = 0;
    D_800B3F64 = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001DEC0);
#else
/* and so much is still missing */
void func_8001DEC0(s32 left) {
    if (D_80077B4C != 0) {
        s32 done = D_800B2F34 - left;
        if (done != D_800B2F38) {
            func_8001DE0C((u32)(done * D_80077B4C) / (u32)D_800B2F34);
        }
        D_800B2F38 = done;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001DF38);
#else
s32 toupper(s32 c);
void func_80010000(s32 a);
extern u8 D_80077B28[]; /* how many pictures each level has */
extern char D_8007E4AC[]; /* "C:\\ZANZIBAR\\DATA\\LOADSCREENS\\%s%d.RGB" */
extern u8 D_80078010[7]; /* how bright the bar's lines are */
/* one of the pictures of the level that is going to be loaded, 24 bits a pixel */
void func_8001DF38(void) {
    char path[64];
    Rect rect;
    s32 size;
    u32 count, which, i;
    s32 random;
    struct { u8 r0, g0, b0, r1, g1, b1; }* bar;
    func_80010000(1);
    func_8006189C(0);
    random = rand();
    count = D_800B6AD4 & 15;
    if (count > 10) {
        count = 10;
    }
    count = D_80077B28[count];
    which = 0;
    switch (count) {
    case 2:
        which = random & 1;
        break;
    case 3:
        which = random & 3;
        if (which == 3) {
            which = 0;
        }
        break;
    case 4:
        which = random & 3;
        break;
    case 5:
        which = random & 7;
        if (which >= 5) {
            which = 4;
        }
        break;
    }
    which++;
    if (which > count || which == 0) {
        which = 1;
    }
    sprintf(path, D_8007E4AC, D_80078018[TEXT_LEVEL_NAMES + (D_800B6AD4 & 15)], which);
    for (i = 0; path[i] != 0; i++) {
        path[i] = toupper((u8)path[i]);
    }
    /* what is in the way */
    rect.x = 320;
    rect.y = 256;
    rect.w = 192;
    rect.h = 256;
    func_80061BA8(&rect, 0, 0);
    func_80061934(0);
    D_80088898[0].rgb24 = 1;
    D_800888C0[1].clip.w *= 2;
    func_80061E98(&D_80088898[0]);
    func_80061DD8(&D_800888C0[1]);
    size = 0;
    func_800119B8(path, D_800BBCE4, &size, 1);
    rect.x = 0;
    rect.y = 256;
    rect.w = 480;
    rect.h = 256;
    func_80061B48(&rect, D_800BBCE4);
    func_80061934(0);
    /* a piece of the bar */
    bar = (void*)D_800BBCE4;
    func_8008470C(bar, 0, 7 * sizeof(*bar));
    for (i = 0; i < 7; i++) {
        bar[i].b0 = bar[i].b1 = D_80078010[i];
    }
    D_800B3F1C.x = 480;
    D_800B3F1C.y = 256;
    D_800B3F1C.w = 3;
    D_800B3F1C.h = 7;
    func_80061B48(&D_800B3F1C, D_800BBCE4);
    func_80061934(0);
    VSync(0);
    func_8006189C(1);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E208);
#else
/* the level is there: 16 bits a pixel again, and what was in the way back to its place */
void func_8001E208(void) {
    Rect rect;
    func_8006189C(0);
    D_80088898[0].rgb24 = 0;
    func_80061E98(&D_80088898[0]);
    D_800888C0[1].clip.w >>= 1;
    func_80061DD8(&D_800888C0[1]);
    rect.x = 0;
    rect.y = 0;
    rect.w = 192;
    rect.h = 256;
    func_80061BA8(&rect, 320, 256);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E284);
#else
extern u8 D_8007858C[]; /* characters to glyphs (text.c) */
/* What follows draws like text.c and func_8001D04C, but 0, 0 is the middle of the screen, as in a level: a character at
 * x, y (its foot), how wide it is; always see-through */
s32 func_8001E284(s32 font, s32 x, s32 y, s32 c, u8* color) {
    PolyFT4* p = (PolyFT4*)D_80088A08;
    Glyph* g;
    s32 u, v, tpage;
    D_80088A08 += sizeof(PolyFT4);
    x -= 160;
    y -= 120;
    if (c == ' ' || c == 160) {
        return 3;
    }
    g = &D_800B2F3C[D_8007858C[c] + (font & 0xFFF)];
    u = g->u;
    v = g->v;
    p->r0 = color[0];
    p->g0 = color[1];
    p->b0 = color[2];
    p->tag = 9 << 24;
    p->code = 0x2E;
    p->clut = g->clut;
    y += g->foot & 0xFF;
    p->x0 = p->x2 = x;
    p->x1 = p->x3 = x + g->width;
    p->y0 = p->y1 = y - g->height;
    p->y2 = p->y3 = y;
    p->u0 = p->u2 = u;
    p->u1 = p->u3 = u + g->width;
    p->v0 = p->v1 = v;
    p->v2 = p->v3 = v + g->height;
    tpage = (g->foot >> 7 & 0x100) >> 4 | (g->foot >> 8 & 15);
    if (!(font & PIECE_HALF)) {
        tpage |= 0x20;
    }
    p->tpage = tpage;
    LEFT(y);
    AddPrim(D_80088A14, p);
    return g->width;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E414);
#else
/* a picture, so much larger than it is, or only a part of it (partX, partY; 0: all) */
void func_8001E414(s32 x, s32 y, s32 wider, s32 higher, s32 piece, u8* color, s32 partX, s32 partY) {
    PolyFT4* p = (PolyFT4*)D_80088A08;
    Glyph* g;
    s32 u, v, width, height, tpage;
    if ((u32)(D_80088A2C - D_80088A08) < sizeof(PolyFT4)) {
        return;
    }
    D_80088A08 += sizeof(PolyFT4);
    x -= 160;
    y -= 120;
    g = &D_800B2F3C[piece & 0xFFF];
    u = g->u;
    v = g->v;
    width = g->width;
    height = g->height;
    p->r0 = color[0];
    p->g0 = color[1];
    p->b0 = color[2];
    p->tag = 9 << 24;
    p->code = 0x2C;
    p->clut = g->clut;
    p->x0 = p->x2 = x;
    p->x1 = p->x3 = x + width + wider;
    p->y0 = p->y1 = y;
    p->y2 = p->y3 = y + height + higher;
    if (partX != 0) {
        width = partX;
    }
    if (partY != 0) {
        height = partY;
    }
    p->u0 = p->u2 = u;
    p->u1 = p->u3 = u + width;
    p->v0 = p->v1 = v;
    p->v2 = p->v3 = v + height;
    tpage = (g->foot >> 7 & 0x100) >> 4 | (g->foot >> 8 & 15);
    if (piece & PIECE_HALF) {
        p->code = 0x2E;
    } else {
        tpage |= 0x20;
        if (!(piece & PIECE_SOLID)) {
            p->code = 0x2E;
        }
    }
    p->tpage = tpage;
    LEFT(y);
    AddPrim(D_80088A14, p);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E5AC);
#else
void func_8001E5AC(s32 x, s32 y, s32 wider, s32 piece, u8* color) {
    if ((u32)(D_80088A2C - D_80088A08) >= sizeof(PolyFT4)) {
        func_8001E414(x, y, wider, 0, piece, color, 0, 0);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E60C);
#else
u32 strlen(const char* s);
/* lines of text */
void func_8001E60C(s32 font, u8* text, s32 x, s32 y, s32 color) {
    u8 rgb[4];
    u32 room;
    s32 at, height;
    if (text == NULL) {
        return;
    }
    room = D_80088A2C - D_80088A08;
    if (room < strlen((char*)text) * sizeof(PolyFT4)) {
        return;
    }
    height = 11;
    if ((font & 0xFFF) == FONT) {
        height = 19;
    }
    rgb[0] = D_80077B90[color][0];
    rgb[1] = D_80077B90[color][1];
    rgb[2] = D_80077B90[color][2];
    for (at = x; *text != 0; text++) {
        if (*text == 13 || *text == 10) {
            y += height;
            at = x;
        } else {
            at += func_8001E284(font, at, y, *text, rgb) + 1;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E764);
#else
extern u8 D_80077B40; /* subtitles (options) */
/* Left and right turn a volume (0 to 255) down and up, and it off and on; speech that goes off turns the subtitles on.
 * 1: it has changed */
s32 func_8001E764(s32 left, s32 right, u16* volume, u8* on, s32 speech) {
    s32 changed = 0;
    speech = (u8)speech;
    if (left && *volume != 0) {
        *on = 1;
        if (*volume == 1) {
            *volume = 0;
        } else {
            *volume -= 2;
        }
        if (*volume == 0) {
            *on = 0;
        }
        if (*volume != 0) {
            changed = 1;
        }
        if (speech && *on == 0) {
            D_80077B40 = 1;
        }
    }
    if (right) {
        changed = 1;
        if (*volume < 255 || *on == 0) {
            *volume += 2;
            if (*volume > 255) {
                *volume = 255;
            }
            *on = 1;
        }
    }
    return changed;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E848);
#else
/* the level's time for the menus: minutes of ten seconds, a hundred of them are an hour (no level is there before the
 * first one) */
void func_8001E848(void) {
    TextState* m = &D_800B3BCC;
    u32 t = ((Level*)OR_RAM(D_8009A9A0))->time >> 12;
    m->ones = t % 10;
    t = (t - m->ones) / 10;
    m->minutes = t % 100;
    m->hours = (t - m->minutes) / 100;
    if (m->hours >= 100) {
        m->hours = 99;
    }
    if (m->minutes >= 100) {
        m->minutes = 99;
    }
    if (m->ones >= 100) {
        m->ones = 99;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E940);
#else
/* a button that is held: after half a second it is a new one every second frame */
void func_8001E940(s32 button) {
    if (!(D_80077B64 & button) || (D_80077B60 != button && D_80077B60 != -1)) {
        return;
    }
    if (D_80086408 & button) {
        if (D_80077B69 != 0 && D_80077B68 != 0 && --D_80077B68 == 0) {
            D_80086368 |= button;
        }
        if (D_80086368 & button) {
            D_80077B60 = button;
            D_80077B68 = 2;
            if (D_80077B69 == 0) {
                D_80077B68 = 30;
                D_80077B69++;
            }
        }
    } else {
        D_80077B68 = 0;
        D_80077B69 = 0;
        D_80077B60 = -1;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EA2C);
#else
void func_8001EA2C(void) {
    func_8001E940(BUTTON_DOWN);
    func_8001E940(BUTTON_UP);
    func_8001E940(BUTTON_LEFT);
    func_8001E940(BUTTON_RIGHT);
    if (D_80077B60 != -1 && !(D_80077B64 & D_80077B60)) {
        D_80077B68 = 0;
        D_80077B69 = 0;
        D_80077B60 = -1;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EA9C);
#else
#define COLOR_MESSAGE 18
#define COLOR_LEVEL 29
/* a level begins: its name is shown for some seconds */
void func_8001EA9C(void) {
    D_80077B20 = 150;
    D_80077B24 = 0;
    D_800B3BCC.item = 0;
    D_80077B90[COLOR_LEVEL][0] = 128;
    D_80077B90[COLOR_LEVEL][1] = 128;
    D_80077B90[COLOR_LEVEL][2] = 128;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EAD4);
#else
/* a color on its way to black */
void func_8001EAD4(u8* color) {
    color[0] = color[0] >= 8 ? color[0] - 8 : 0;
    color[1] = color[1] >= 8 ? color[1] - 8 : 0;
    color[2] = color[2] >= 8 ? color[2] - 8 : 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EB38);
#else
s32 func_800170EC(s32 x, s32 font, u8* text); /* where it starts, to be centered */
void func_8001EB38(void) {
    if (D_80077B20 != 0) {
        s32 x = func_800170EC(160, FONT, D_80078018[TEXT_LEVELS + D_800B6AD4]);
        func_8001E60C(PIECE_SOLID | FONT, D_80078018[TEXT_LEVELS + D_800B6AD4], x, 80, COLOR_LEVEL);
        if (--D_80077B20 < 16) {
            func_8001EAD4(D_80077B90[COLOR_LEVEL]);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EBF0);
#else
/* and the message */
void func_8001EBF0(void) {
    if (D_80077B24 != 0) {
        func_8001E60C(PIECE_SOLID | FONT_SMALL, D_800B3D18, 14, 30, COLOR_MESSAGE);
        if (--D_80077B24 < 16) {
            func_8001EAD4(D_80077B90[COLOR_MESSAGE]);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EC64);
#else
void func_8001EC64(s32 text) {
    D_80077B90[COLOR_MESSAGE][0] = 128;
    D_80077B90[COLOR_MESSAGE][1] = 128;
    D_80077B90[COLOR_MESSAGE][2] = 0;
    D_80077B24 = 90;
    D_800B3D18 = D_80078018[text];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001ECA8);
#else
/* the message for something that was picked up, or that is missing (28 to 35: a key) */
void func_8001ECA8(s32 item) {
    s32 text = 0;
    if (item >= 10 && item < 24) {
        text = item + 31;
    }
    if (item >= 28 && item < 36) {
        text = item + 27;
    }
    if (item >= 150 && item < 183) {
        text = item >= 155 ? item - 88 : item - 87;
    }
    if (text != 0) {
        D_800B3BCC.item = item;
        func_8001EC64(text);
    }
}
#endif
