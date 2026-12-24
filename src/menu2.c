#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "text.h"
#include "menu.h"
#include "card.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_80018B58);
#else
void func_800153BC(s32 x, s32 y, s32 width, s32 height, s32 color, s32 blend);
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
    if (menu.wait != 0) {
        menu.wait--;
    }
    first = menu.first;
    cursor = menu.cursor;
    if (menu.panel != LINE_SAVE) {
        first = 0;
        cursor = -1;
    }
    if (card->free == 0) { /* no new one, then */
        full = 1;
        if (first == 0) {
            first = 1;
        }
    }
    switch (menu.box) {
    case BOX_ASKS:
        text = TEXT_OVERWRITE;
        break;
    case BOX_FORMAT:
        text = TEXT_FORMAT;
        break;
    case BOX_FORMAT_ERROR:
        func_8001D6D4(D_80078018[TEXT_FORMAT_ERROR]);
        error = 1;
        break;
    case BOX_SAVE_ERROR:
        func_8001D6D4(D_80078018[TEXT_SAVE_ERROR]);
        error = 1;
        break;
    }
    if (text != 0) {
        func_80016F4C(46, 100, FONT_SMALL, menu.no, D_80078018[text], text == TEXT_FORMAT ? D_8007E380 : NULL);
    }
    if (!error) {
        func_80018284(card->level, card->hours, card->minutes, first, cursor, card->count, 94, 0);
    }
    if (card->state == CARD_OK) {
        s32 more = menu.first >= 2; /* 1: before them, 2: after them */
        if (card->count >= 10 && menu.first + full + 8 < card->count) {
            more |= 2;
        }
        if (menu.panel == LINE_SAVE) {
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
    menu.clip = 1;
    menu.blend = 2;
    func_8001597C(FONT_SMALL, x, y, D_80078018[text], color);
    menu.blend = 0;
    menu.clip = 0;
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
    for (i = menu.firstItem; i < ITEMS; i++) {
        if (func_80018E04(i)) {
            if (menu.row * 4 + menu.column == n) {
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
    if (menu.panel == LINE_ITEMS) {
        mark(menu.column * 46 + 119, menu.row * 29 + 24, 24, 24);
        menu.clipped = 0;
        menu.bottom = 0;
        if (chosen != -1) {
            func_80018DA8(D_80077D7C[chosen].text, 106, 162, 28);
            if (menu.right < 311) { /* it is still being written: where */
                menu.blend = 2;
                func_800153BC(menu.right - 16, 152, 16, menu.bottom - 152, 28, 1);
                menu.blend = 0;
            }
        }
        if (!menu.clipped) {
            menu.right = 320;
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
    menu.weapon = WEAPON_NONE;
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
            if (menu.row * 3 + menu.column == n) {
                name = D_80077CF8[i].name;
                text = D_80077CF8[i].text;
                menu.weapon = i;
            }
            n++;
        }
    }
    if (menu.panel == LINE_WEAPONS) {
        mark(menu.column * 60 + 119, menu.row * 29 + 24, 50, 20);
        if (menu.row * 3 + menu.column < count) {
            menu.clipped = 0;
            menu.bottom = 0;
            func_80018DA8(name, 109, 162, 28);
            func_80018DA8(text, 109, 172, 28);
            if (menu.right < 314) {
                func_800153BC(menu.right - 16, 152, 16, menu.bottom - 152, 28, 1);
            }
            if (!menu.clipped) {
                menu.right = 320;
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
    s32 chosen = D_80078578[menu.choice];
    s32 select = TEXT_SELECT;
    s32 x = 272;
    s32 y = 224;
    s32 i;
    if (chosen == LINE_LOAD && menu.box == BOX_FORMAT) {
        select = TEXT_EXIT;
    }
    if (chosen == LINE_SAVE && (menu.box == BOX_FORMAT_ERROR || menu.box == BOX_SAVE_ERROR)) {
        select = TEXT_EXIT;
    }
    if (chosen == LINE_SAVE || chosen == LINE_LOAD) {
        x = 274;
        y = 214;
    }
    if (menu.panel != LINE_ITEMS) {
        func_8001A5EC(select, x, y);
    }
    func_8001A550(TEXT_EXIT, 108, y);
    menu.blend = 0;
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
        if (menu.panel == LINE_QUIT) {
            func_80016F4C(46, 100, FONT_SMALL, menu.no, D_80078018[TEXT_REALLY_QUIT], NULL);
        }
        break;
    }
    for (i = 0; i < D_80078580; i++) {
        s32 n = D_80078578[i];
        TextLine* line = &D_800783F8[n];
        u8* text = D_80078018[line->text];
        s32 color = line->color;
        s32 slide;
        if (menu.panel != PANEL_NONE) {
            color = 26;
        }
        if (D_800B3F74.state == CARD_NONE && (n == LINE_SAVE || n == LINE_LOAD)) {
            color = 26;
        }
        if (n == chosen && (menu.slide == 0 || menu.panel != PANEL_NONE)) {
            color = 17;
        }
        menu.blend = 2;
        func_80015E18(line->font, func_800170EC(line->x, line->font, text), line->y, text, color, line->unk3);
        slide = menu.panel == PANEL_NONE ? menu.slide : 0;
        if (n == chosen) {
            func_80015524(7, line->x - 33, line->y + slide - 16, 66, 18, 11, 0, 0);
        }
        menu.blend = 0;
    }
    func_8001D108(10, 17, 78, 160, FRAME_HALF, 13);
    func_8001B2F4(94, 8);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_800199C4);
#else
void func_80015214(s32 sound, s32 volume);
void func_80046244(s32 weapon);
/* the weapon that is marked is taken */
void func_800199C4(void) {
    s32 chosen = menu.row * 3 + menu.column;
    s32 n = 0;
    s32 i;
    for (i = 1; i < WEAPONS; i++) {
        s32 ammo = func_80018E2C(i);
        if (chosen == n) {
            if (ammo != 0) {
                func_80046244(i);
                func_80015214(SOUND_CHOOSE, D_80077B34.sound);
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
#define LEAVE_AFTER 120            /* frames that select and start are down */
extern u8 D_80078560[]; /* the options' lines, */
extern u8 D_80078568;   /* so many */
void func_800151BC(s32 page);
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
        menu.held++;
        if (menu.held > LEAVE_AFTER || D_80077B6A) {
            leave = LEAVE_QUIT;
        }
    } else {
        menu.held = 0;
    }
    new = D_80086368 & (BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN | BUTTON_START | BUTTON_CROSS | BUTTON_TRIANGLE);
    if (new & (BUTTON_LEFT | BUTTON_RIGHT)) {
        new &= ~(BUTTON_UP | BUTTON_DOWN);
    }
    if (menu.right < 320) {
        menu.right += 8;
    }
    lines = D_80078580;
    func_800195F4();
    D_80077B64 = BUTTON_UP | BUTTON_DOWN;
    switch (menu.panel) {
    case LINE_LOAD:
        func_80017FB0(0);
        if (menu.cardDone) {
            menu.panel = PANEL_NONE;
            if (menu.cardDone == 2) {
                menu.leave = LEAVE_LOADED;
            } else {
                sound = SOUND_BACK;
            }
        }
        break;
    case LINE_SAVE:
        func_80017840(0);
        if (menu.cardDone) {
            menu.panel = PANEL_NONE;
            sound = SOUND_BACK;
        }
        break;
    case LINE_WEAPONS:
        D_80077B64 = 0;
        if (new & BUTTON_TRIANGLE) {
            menu.panel = PANEL_NONE;
            sound = SOUND_BACK;
        }
        if (new & BUTTON_CROSS) {
            func_800199C4();
        }
        if (new & BUTTON_RIGHT) {
            menu.column++;
            sound = SOUND_MOVE;
            if (menu.column == 3) {
                menu.column = 0;
            }
        } else if (new & BUTTON_LEFT) {
            if (menu.column == 0) {
                menu.column = 3;
            }
            menu.column--;
            sound = SOUND_MOVE;
        } else if (new & BUTTON_DOWN) {
            if (menu.row < 3) {
                menu.row++;
            }
            sound = SOUND_MOVE;
        } else if (new & BUTTON_UP) {
            if (menu.row != 0) {
                menu.row--;
            }
            sound = SOUND_MOVE;
        }
        if (sound == SOUND_MOVE) {
            menu.clip = 0;
            menu.clipped = 0;
            menu.right = 109;
        }
        break;
    case LINE_ITEMS:
        D_80077B64 = 0;
        if (new & BUTTON_TRIANGLE) {
            menu.panel = PANEL_NONE;
            sound = SOUND_BACK;
        }
        if (new & BUTTON_RIGHT) {
            menu.column++;
            sound = SOUND_MOVE;
            if (menu.column == 4) {
                menu.column = 0;
            }
        } else if (new & BUTTON_LEFT) {
            if (menu.column == 0) {
                menu.column = 4;
            }
            menu.column--;
            sound = SOUND_MOVE;
        } else if (new & BUTTON_DOWN) {
            menu.row++;
            if (menu.row == 4) {
                menu.row = 3;
                if (menu.firstItem + 16 < func_80018E64()) {
                    menu.firstItem += 4;
                    sound = SOUND_MOVE;
                }
            } else {
                sound = SOUND_MOVE;
            }
        } else if (new & BUTTON_UP) {
            if (menu.row != 0) {
                menu.row--;
                sound = SOUND_MOVE;
            } else if (menu.firstItem != 0) {
                menu.firstItem -= 4;
                sound = SOUND_MOVE;
            }
        }
        if (sound == SOUND_MOVE) {
            menu.clip = 0;
            menu.clipped = 0;
            menu.right = 106;
        }
        break;
    case LINE_OPTIONS:
        if (new & BUTTON_TRIANGLE) {
            menu.panel = PANEL_NONE;
            sound = SOUND_BACK;
        }
        func_8001AC88(D_80078560[menu.first], 0);
        break;
    case LINE_QUIT:
        if (new & (BUTTON_LEFT | BUTTON_RIGHT)) {
            menu.no ^= 1;
            sound = SOUND_MOVE;
        }
        if (new & BUTTON_CROSS) {
            if (menu.no == 0) {
                sound = SOUND_BACK;
                leave = LEAVE_QUIT;
            } else {
                new |= BUTTON_TRIANGLE;
            }
        }
        if (new & BUTTON_TRIANGLE) {
            menu.panel = PANEL_NONE;
            sound = SOUND_BACK;
        }
        break;
    default:
        menu.column = 0;
        menu.row = 0;
        if (menu.slide == 0) {
            if (new & BUTTON_UP) {
                if (menu.choice != 0) {
                    menu.choice--;
                    menu.slide = 18;
                } else {
                    menu.choice = lines - 1;
                }
                func_80015214(SOUND_MOVE, D_80077B34.sound);
            }
            if (new & BUTTON_DOWN) {
                menu.choice++;
                if (menu.choice == lines) {
                    menu.choice = 0;
                } else {
                    menu.slide = -18;
                }
                func_80015214(SOUND_MOVE, D_80077B34.sound);
            }
        }
        if (menu.slide != 0) {
            menu.slide += menu.slide < 0 ? 2 : -2;
        } else if (new & BUTTON_CROSS) {
            switch (D_80078578[menu.choice]) {
            case LINE_WEAPONS:
                menu.panel = LINE_WEAPONS;
                menu.unk5 = 0;
                menu.weapon = WEAPON_NONE;
                menu.clip = 0;
                menu.clipped = 0;
                menu.right = 109;
                sound = SOUND_CHOOSE;
                break;
            case LINE_ITEMS:
                menu.panel = LINE_ITEMS;
                menu.firstItem = 0;
                menu.column = 0;
                menu.row = 0;
                menu.clip = 0;
                menu.clipped = 0;
                menu.right = 106;
                sound = SOUND_CHOOSE;
                break;
            case LINE_OPTIONS:
                func_800151BC(PAGE_LEVEL);
                menu.panel = LINE_OPTIONS;
                menu.first = 0;
                sound = SOUND_CHOOSE;
                break;
            case LINE_SAVE:
                if (D_800B3F74.state == CARD_NONE ||
                    (D_800B3F74.state == CARD_OK && D_800B3F74.free == 0 && D_800B3F74.count < 2)) {
                    break;
                }
                func_8001758C();
                menu.panel = LINE_SAVE;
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
                menu.panel = LINE_QUIT;
                menu.no = 1;
                break;
            }
        } else if (new & (BUTTON_START | BUTTON_TRIANGLE)) {
            leave = LEAVE_GO_ON;
        }
        break;
    }
    if (leave) {
        if (menu.flags & 1) {
            menu.page = PAGE_TITLE;
        } else if (menu.leave == 0) {
            menu.leave = leave == LEAVE_QUIT ? LEAVE_QUIT : LEAVE_GO_ON;
        }
    }
    if (sound != SOUND_NONE) {
        func_80015214(sound, D_80077B34.sound);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A164);
#else
void func_800151E4(void);
/* a page of the title's menu: a saved game is loaded */
void func_8001A164(void) {
    if (D_800B3F74.state == CARD_NONE && menu.seek == SEEK_WAITS) {
        menu.seek |= SEEK_NEW_CARD;
    }
    if (D_800B3F74.state == CARD_OK && menu.seek & SEEK_NEW_CARD) {
        menu.seek = (menu.seek | SEEK_LEVEL) & ~SEEK_NEW_CARD;
    }
    func_80017FB0(1);
    if (D_800B3F74.count >= 2) {
        func_8001A5EC(menu.box == BOX_FORMAT ? TEXT_EXIT : TEXT_SELECT, 236, 214);
    }
    func_8001A550(TEXT_EXIT, 68, 214);
    menu.panel = LINE_LOAD;
    func_80018608(1);
    func_8001B2F4(56, 8);
    if (menu.box == 0) {
        if ((D_80086408 & (BUTTON_START | BUTTON_SELECT)) == (BUTTON_START | BUTTON_SELECT)) {
            menu.held++;
            if (menu.held > LEAVE_AFTER) {
                menu.cardDone = 1;
            }
        } else {
            menu.held = 0;
        }
    }
    if (menu.cardDone) {
        func_800151E4();
        if (menu.cardDone == 2) {
            menu.leave = LEAVE_LOADED;
        } else {
            func_80015214(SOUND_BACK, D_80077B34.sound);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A300);
#else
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
    sprintf((char*)time, D_8007E3EC, menu.hours, menu.minutes);
    level = D_80078018[TEXT_LEVELS + menu.level];
    *(SaveTitle*)title = *(SaveTitle*)D_80078018[TEXT_SAVE_TITLE];
    title[2] = time[0];
    title[3] = time[1];
    title[5] = time[2];
    title[6] = time[3];
    for (to = title + 8; *level != 0; to++, level++) {
        *to = *level;
    }
    *(SaveTime*)&D_80078018[TEXT_SAVE_NAME][16] = *(SaveTime*)time;
    D_80078018[TEXT_SAVE_NAME][15] = 'A' + menu.level;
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
        y = 216 << menu.big;
    }
    x = func_80015E18(FONT_BIG, x, y, D_80078018[text], 4, 0);
    func_80015738(396, x + 4, y - (17 << menu.big), 20, 0, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001A5EC);
#else
/* and the cross: its picture is at x, the text ends there */
void func_8001A5EC(s32 text, s32 x, s32 y) {
    s32 width;
    if (x == 0 && y == 0) {
        x = 264;
        y = 216;
    }
    width = func_80015B10(FONT_BIG, D_80078018[text]) + 5;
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
        s32 type = menu.state & ~CONTROLS_SHOWN;
        s32 x = b->x;
        s32 y = b->y;
        if (b->text[0] & 0x8000) {
            x -= func_80015B10(FONT_SMALL, D_80078018[b->text[type] & 0x7FFF]);
        }
        func_8001597C(FONT_SMALL, x, y, D_80078018[b->text[type] & 0x7FFF], 20);
    }
    for (line = D_80077E04; line < &D_80077E04[BUTTON_LINES]; line++) {
        if ((menu.state & ~CONTROLS_SHOWN) == 1 && line->x0 & LINE_NOT_1) {
            continue;
        }
        func_80015C90(line, 0, 0, 0);
        func_80015C90(line, 1, 0, 1);
        func_80015C90(line, 0, 1, 0);
    }
    func_80015738(GLYPH_CONTROLLER, 160 - (D_800B2F3C[GLYPH_CONTROLLER].width >> 1), 100, 20, 0, 0);
    func_80015738(11, 50, 68, 20, 0, 0);
    func_80015738(12, 254, 68, 20, 0, 0);
    number[0] = '1' + (menu.state & ~CONTROLS_SHOWN);
    number[1] = 0;
    func_8001597C(FONT_BIG, 160 - func_80015B10(FONT_BIG, number) / 2, 82, number, 20);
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
    if (menu.soundChange & CHANGE_OVER) {
        menu.soundChange = 0;
        func_80015214(SOUND_TEST, D_80077B34.sound);
    }
    if (menu.musicChange & CHANGE_OVER) {
        menu.musicChange = 0;
        if (!(menu.flags & 1)) {
            func_80015214(SOUND_TEST, D_80077B34.music);
        }
    }
    if (menu.speechChange & CHANGE_OVER) {
        if (menu.flags & 1) {
            func_8004C490(D_80077F50[menu.speechSample]);
            menu.speechSample++;
            if (menu.speechSample >= SPEECH_SAMPLES) {
                menu.speechSample = 0;
            }
        } else {
            func_80015214(SOUND_TEST, D_80077B34.speech);
        }
        menu.speechChange = 0;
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
        func_80015214(SOUND_MOVE, D_80077B34.sound);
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
    D_80077B34.mono ^= 1;
    func_80015214(SOUND_MOVE, D_80077B34.sound);
    func_80013218(0);
    func_80013218(1);
}
static inline void toggle_subtitles(void) {
    D_80077B34.subtitles ^= 1;
    func_80015214(SOUND_MOVE, D_80077B34.sound);
    if (!D_80077B34.subtitles) { /* (one of both there is always) */
        D_80077B34.speechOn = 1;
    }
}
/* the page of options: what the buttons do; `option` is the marked one */
void func_8001AC88(s32 option, s32 title) {
    s32 new = D_80086368 & (BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN | BUTTON_CROSS);
    s32 less = D_80086408 & BUTTON_LEFT;
    s32 more = D_80086408 & BUTTON_RIGHT;
    s32 sideways = D_80086368 & (BUTTON_LEFT | BUTTON_RIGHT);
    s32 silent = title && D_8009AE88 == -1;
    if (menu.slide != 0) {
        menu.slide += menu.slide < 0 ? 2 : -2;
        new &= ~BUTTON_CROSS;
    }
    if (new & BUTTON_UP && menu.slide == 0) {
        func_80015214(SOUND_MOVE, D_80077B34.sound);
        if (menu.first == 0) {
            menu.first = D_80078568;
        } else {
            menu.slide = 18;
        }
        menu.first--;
    } else if (new & BUTTON_DOWN && menu.slide == 0) {
        func_80015214(SOUND_MOVE, D_80077B34.sound);
        menu.first++;
        if (menu.first >= D_80078568) {
            menu.first = 0;
        } else {
            menu.slide = -18;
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
            D_80077B34.speechOn ^= 1;
            if (D_80077B34.speechOn) {
                menu.speechChange |= CHANGE_OVER;
            } else {
                D_80077B34.subtitles = 1;
            }
            if (D_80077B34.speech == 0) {
                D_80077B34.speechOn = 0;
            }
            break;
        case LINE_MUSIC:
            D_80077B34.musicOn ^= 1;
            if (D_80077B34.musicOn) {
                menu.musicChange |= CHANGE_OVER;
            }
            if (D_80077B34.music == 0) {
                D_80077B34.musicOn = 0;
            }
            func_80030B38(silent);
            break;
        case LINE_SOUND:
            D_80077B34.soundOn ^= 1;
            if (D_80077B34.soundOn) {
                menu.soundChange |= CHANGE_OVER;
            }
            if (D_80077B34.sound == 0) {
                D_80077B34.soundOn = 0;
            }
            break;
        case LINE_CONTROLS:
        case LINE_CREDITS:
            func_800151BC(menu.page);
            menu.page = option == LINE_CONTROLS ? PAGE_CONTROLS : PAGE_CREDITS;
            menu.held = 0;
            func_8001525C();
            func_80015214(SOUND_CHOOSE, D_80077B34.sound);
            break;
        }
    }
    if (less || more) {
        switch (option) {
        case LINE_SOUND:
            menu.soundChange = func_8001E764(less, more, &D_80077B34.sound, &D_80077B34.soundOn, 0);
            break;
        case LINE_MUSIC: {
            s32 on = D_80077B34.musicOn;
            menu.musicChange = func_8001E764(less, more, &D_80077B34.music, &D_80077B34.musicOn, 0);
            if (menu.musicChange != on) {
                func_80030B38(silent);
            }
            break;
        }
        case LINE_SPEECH:
            menu.speechChange = func_8001E764(less, more, &D_80077B34.speech, &D_80077B34.speechOn, 1);
            D_80077AEC = (D_80077B34.speech * 0x3FFF >> 8) + 1;
            break;
        }
    } else {
        if (menu.soundChange & CHANGE_GOES_ON) {
            menu.soundChange = CHANGE_OVER;
        }
        if (menu.musicChange & CHANGE_GOES_ON) {
            menu.musicChange = CHANGE_OVER;
        }
        if (menu.speechChange & CHANGE_GOES_ON) {
            menu.speechChange = CHANGE_OVER;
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
    y <<= menu.big;
    func_80015524(0, x, y, 0, 120, 20, 0, 0);
    func_80015524(1, x, y + (120 << menu.big), 0, 120, 20, 0, 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001B390);
#else
/* a page of the title's menu: the options */
void func_8001B390(void) {
    s32 back = 0;
    if ((D_80086408 & (BUTTON_START | BUTTON_SELECT)) == (BUTTON_START | BUTTON_SELECT) || D_80077B6A) {
        menu.held++;
        if (menu.held > LEAVE_AFTER || D_80077B6A) {
            back = 1;
        }
    } else {
        menu.held = 0;
    }
    menu.panel = LINE_OPTIONS;
    menu.first = menu.option;
    func_80017234(1);
    if (D_80086368 & BUTTON_TRIANGLE) {
        back = 1;
        func_8001525C();
    }
    func_8001AC88(D_80078560[menu.option], 1);
    menu.option = menu.first;
    if (back) {
        func_800151E4();
        func_80015214(SOUND_BACK, D_80077B34.sound);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001B4A4);
#else
/* the page of the controls' types: one is chosen */
void func_8001B4A4(void) {
    s32 type = menu.state & ~CONTROLS_SHOWN;
    s32 new, back;
    if (menu.state == 0) {
        menu.state = D_80077B34.controls | CONTROLS_SHOWN;
        type = menu.state & ~CONTROLS_SHOWN;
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
        func_80015214(SOUND_MOVE, D_80077B34.sound);
    }
    if (new & BUTTON_RIGHT) {
        type = type < 2 ? type + 1 : 0;
        func_80015214(SOUND_MOVE, D_80077B34.sound);
    }
    if (new & BUTTON_CROSS) {
        func_800151E4();
        D_80077B34.controls = type;
        func_80015214(SOUND_CHOOSE, D_80077B34.sound);
    }
    if ((D_80086408 & (BUTTON_START | BUTTON_SELECT)) == (BUTTON_START | BUTTON_SELECT)) {
        menu.held++;
        if (menu.held > LEAVE_AFTER) {
            D_80077B6A = 1;
            back = 1;
        }
    } else {
        menu.held = 0;
    }
    if (back) {
        func_800151E4();
        if (!D_80077B6A) {
            func_80015214(SOUND_BACK, D_80077B34.sound);
        }
    }
    menu.state = type | CONTROLS_SHOWN;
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
    menu.dark = 4;
    menu.big = 1;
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
    LEFT(160); /* (PutDispEnv and PutDrawEnv copy with the BIOS's memcpy: its table's address) */
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu2", func_8001B950);
#else
/* to the credits, from another menu */
void func_8001B950(void) {
    D_800B2F14 = 1;
    menu.saved.draw[0] = D_800888C0[0];
    menu.saved.draw[1] = D_800888C0[1];
    menu.saved.disp[0] = D_80088898[0];
    menu.saved.disp[1] = D_80088898[1];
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
    s32 top = (menu.credits >> 16) + D_800B2F14;
    s32 end = top + (CREDITS_HEIGHT << menu.big);
    TextLine* title = &D_800783F8[LINE_CREDITS_TITLE];
    u8* text;
    s32 line;
    if (menu.dark >= 2) {
        menu.dark--;
    }
    text = D_80078018[TEXT_CREDITS];
    func_8001597C(title->font, func_800170EC(160, FONT_BIG, text), title->y << menu.big, text, 30);
    func_8001A550(TEXT_EXIT, 0, 0);
    menu.blend = 2;
    for (line = 0; line < CREDITS_LINES; line++) {
        if (top < y && y < end) {
            s32 at = y - top + (58 << menu.big);
            s32 light = (y - top) >> menu.big; /* (darker at both edges) */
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
            width = func_80015B10(FONT_BIG, text);
            if (mode == 0) {
                func_8001597C(FONT_BIG, 160 - (width >> 1), at, text, 0);
            } else if (mode == 1) {
                func_8001597C(FONT_BIG, 136 - width, at, text, 0);
                text += menu.count + 1;
                func_8001597C(FONT_BIG, 160, at, text, 0);
            }
            shown++;
        }
        y += 18 << menu.big;
    }
    menu.blend = 0;
    menu.credits += 1 << 16;
    if (shown == 0 && menu.credits >> 16 > CREDITS_HEIGHT << menu.big) {
        menu.credits = 0;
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
    if (over && menu.page == PAGE_THE_END) {
        back = 1;
    }
    if ((D_80086408 & (BUTTON_START | BUTTON_SELECT)) == (BUTTON_START | BUTTON_SELECT) || D_80077B6A) {
        menu.held++;
        if (menu.held > LEAVE_AFTER) {
            back = 1;
            D_80077B6A = 1;
        }
    } else {
        menu.held = 0;
    }
    if (back) {
        menu.dark = 3;
        menu.big = 0;
        func_8006189C(0);
        VSync(1);
        D_800888C0[0] = menu.saved.draw[0];
        D_800888C0[1] = menu.saved.draw[1];
        D_80088898[0] = menu.saved.disp[0];
        D_80088898[1] = menu.saved.disp[1];
        if (menu.page == PAGE_THE_END) {
            menu.page = PAGE_RATING;
        } else {
            func_800151E4();
        }
        if (!D_80077B6A) {
            func_80015214(SOUND_BACK, D_80077B34.sound);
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
        menu.leave = LEAVE_GO_ON;
        func_80015214(SOUND_BACK, D_80077B34.sound);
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
        func_80015214(SOUND_BACK, D_80077B34.sound);
        menu.page = PAGE_TITLE;
        if (D_80086368 & BUTTON_TRIANGLE) {
            func_80014750();
            func_8001525C();
            menu.page = PAGE_TITLE;
        }
    }
    if (D_80086368 & BUTTON_UP) {
        if (menu.testLine == 0) {
            menu.testLine = D_80078588;
        }
        menu.testLine--;
        func_8001525C();
        func_80015214(SOUND_MOVE, D_80077B34.sound);
    }
    if (D_80086368 & BUTTON_DOWN) {
        menu.testLine++;
        if (menu.testLine == D_80078588) {
            menu.testLine = 0;
        }
        func_8001525C();
        func_80015214(SOUND_MOVE, D_80077B34.sound);
    }
    line = D_80078584[menu.testLine];
    if (line == LINE_TEST_LEVEL) {
        if (more && menu.level < LEVELS - 1) {
            menu.level++;
        }
        if (less && menu.level != 0) {
            menu.level--;
        }
    }
    if (line == LINE_TEST_SOUND) {
        if (more && menu.testSound < D_80099110) {
            menu.testSound++;
        }
        if (less && menu.testSound != 0) {
            menu.testSound--;
        }
        if (D_80086368 & BUTTON_CROSS) {
            func_8001525C();
            func_80015214(menu.testSound, D_80077B34.sound);
        }
    }
    if (line == LINE_TEST_IMMORTAL && (less || more)) {
        D_800B6AE4 ^= 1;
    }
    if (line == LINE_TEST_MOVIE) {
        if (more && menu.testMovie < LAST_MOVIE) {
            menu.testMovie++;
        }
        if (less && menu.testMovie != 0) {
            menu.testMovie--;
        }
        if (D_80086368 & BUTTON_CROSS) {
            func_8001F228(0);
            func_80015F5C(menu.testMovie);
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
    func_8001597C(FONT_BIG, 96, y, D_80078018[TEXT_LEVELS + menu.level], 7);
    y += 18;
    for (i = 1; i < D_80078588; i++) {
        switch (D_80078584[i]) {
        case LINE_TEST_SOUND:
            sprintf(number, D_8007E384, menu.testSound);
            func_8001597C(FONT_BIG, 96, y, (u8*)number, 7);
            break;
        case LINE_TEST_MOVIE:
            sprintf(number, D_8007E384, menu.testMovie);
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
/* color 1 goes up and down between orange and yellow */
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
