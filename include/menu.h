#ifndef MENU_H
#define MENU_H

#include "common.h"
#include "game.h"
#include "video.h"

/* What the menus share (menu1.c, menu2.c, menu3.c, text.c). There are two: the title's, whose pages are `page`, and the
 * one in a level (PAGE_LEVEL), whose parts are `panel`. */
typedef struct {
    /* 0x000 */ u8 leave;     /* the menus are over: LEAVE_ */
    /* 0x001 */ u8 titleSeen; /* the logo's movie, too */
    /* 0x002 */ u8 state;     /* a page's own, 0 when it comes (PAGE_CONTROLS: the type it shows, | CONTROLS_SHOWN) */
    /* 0x003 */ u8 choice;    /* the line chosen of a level's menu (D_80078578) */
    /* 0x004 */ u8 first;     /* the first that is shown of a list; of the options in a level: the one chosen */
    /* 0x005 */ u8 unk5;
    /* 0x006 */ u8 firstItem; /* on the page of items */
    /* 0x007 */ u8 unk7;
    /* 0x008 */ u8 back[4];   /* the pages one came through, the last one first (func_800151BC) */
    /* 0x00C */ u8 titleChoice;
    /* 0x00D */ u8 messageItem; /* what the last message was about (func_8001ECA8) */
    /* 0x00E */ u8 level;     /* to save, loaded, or to start with */
    /* 0x00F */ u8 seek;      /* SEEK_ */
    /* 0x010 */ u8 soundChange; /* of the volume: CHANGE_ */
    /* 0x011 */ u8 backdrop;  /* 1: the next frame has the title's picture behind it */
    /* 0x012 */ u8 timeIsNew; /* no saved game has it */
    /* 0x013 */ u8 speechChange, musicChange;
    /* 0x015 */ u8 option;    /* of the title's options */
    /* 0x016 */ u8 wait;      /* frames until the card is asked again */
    /* 0x017 */ u8 testMovie;
    /* 0x018 */ u8 cardDone;  /* with the list of saved games; 1: back, 2: one is loaded */
    /* 0x019 */ u8 box;       /* BOX_ */
    /* 0x01A */ u8 cursor;    /* the line chosen in a list, from `first` on */
    /* 0x01B */ s8 slide;     /* so far the bar is still from the line chosen */
    /* 0x01C */ u8 scrolls;   /* frames until a list goes on */
    /* 0x01D */ u8 no;        /* the answer */
    /* 0x01E */ u8 blend;     /* how all is drawn (func_80015524); 0: not see-through */
    /* 0x01F */ u8 dark;      /* more than 1: the screen is off for some frames */
    /* 0x020 */ u8 big;       /* twice as high */
    /* 0x021 */ u8 unk21;
    /* 0x022 */ u16 deaf;     /* so many frames the title does not look at X and start */
    /* 0x024 */ u16 page;     /* PAGE_ */
    /* 0x026 */ u16 unk26;
    /* 0x028 */ u16 testLine;
    /* 0x02A */ u16 column, row; /* on the pages of weapons and items */
    /* 0x02E */ u16 clut;     /* of the picture with 256 colors */
    /* 0x030 */ u16 held;     /* so many frames start and select are down */
    /* 0x032 */ u16 weapon;
    /* 0x034 */ u16 unk34[4];
    /* 0x03C */ u16 frames;   /* 0..59, */
    /* 0x03E */ s16 seconds;  /* since the menus began */
    /* 0x040 */ s16 ones, minutes, hours; /* the level's time (func_8001E848) */
    /* 0x046 */ s16 testSound;
    /* 0x048 */ s16 count;    /* the characters of the last line measured */
    /* 0x04A */ s16 unk4A;
    /* 0x04C */ s16 bottom;   /* how far down there is some */
    /* 0x04E */ u16 speechSample;
    /* 0x050 */ s32 panel;    /* which line of a level's menu has the buttons (LINE_), or PANEL_NONE: the lines */
    /* 0x054 */ u32 right;    /* no text further than this, if */
    /* 0x058 */ s32 clip;
    /* 0x05C */ s32 clipped;
    /* 0x060 */ s32 credits;  /* how far they are, << 16 */
    /* 0x064 */ s32 flags;    /* 1: no level is there */
    /* 0x068 */ u32 idle;     /* so many frames without a button on the title */
    /* 0x06C */ ScreenEnvs saved; /* while the credits, or a movie, have their own */
} Menu; /* size = 0x14C */
AT(Menu, back, 0x8);
AT(Menu, slide, 0x1B);
AT(Menu, deaf, 0x22);
AT(Menu, clut, 0x2E);
AT(Menu, minutes, 0x42);
AT(Menu, bottom, 0x4C);
AT(Menu, panel, 0x50);
AT(Menu, right, 0x54);
AT(Menu, idle, 0x68);
SIZE(Menu, 0x14C);
extern Menu D_800B3BCC;
#define menu D_800B3BCC
enum { LEAVE_GO_ON = 1, LEAVE_QUIT, LEAVE_LOADED };
#define PANEL_NONE (-1)
/* the list of saved games goes to the level's last one, */
#define SEEK_LEVEL 1
#define SEEK_WAITS 0x10    /* as soon as the card has been asked, */
#define SEEK_NEW_CARD 0x20 /* or again, when there was none and one is put in */
enum {
    PAGE_TITLE, PAGE_SAVES, PAGE_OPTIONS, PAGE_MOVIE, PAGE_TEST, PAGE_LEVEL, PAGE_CARD, PAGE_CONTROLS, PAGE_CREDITS,
    PAGE_THE_END,     /* the credits, and then: */
    PAGE_LOAD = 10,   /* PAGE_SAVES, when a level is over */
    PAGE_LEAVE,       /* (back from there) */
    PAGE_LOAD_FAILED,
    PAGE_RATING,
    PAGE_14           /* (never) */
};
/* a question or a message over the list of saved games */
enum {
    BOX_NONE,         /* the list has the buttons */
    BOX_ASKS,         /* to save over this one? to load it? */
    BOX_WAITS,        /* until it is saved, or loaded */
    BOX_FORMAT,       /* to format the card? (loading: the file is none of the game's) */
    BOX_SAVES,        /* the old one is deleted */
    BOX_FORMATTED,
    BOX_FORMAT_ERROR,
    BOX_SAVE_ERROR
};

extern s32 D_80086368, D_80086408; /* the buttons, new and down */
extern s32 D_80077B64;             /* those that count again and again while they are down */
extern u8 D_80077B6A;              /* start and select were held: all pages go back to the title */
#define BUTTON_L1 4
#define BUTTON_TRIANGLE 0x10
#define BUTTON_CROSS 0x40
#define BUTTON_SELECT 0x100
#define BUTTON_START 0x800
#define BUTTON_UP 0x1000
#define BUTTON_RIGHT 0x2000
#define BUTTON_DOWN 0x4000
#define BUTTON_LEFT 0x8000
enum { SOUND_BACK, SOUND_MOVE, SOUND_CHOOSE, SOUND_TEST, SOUND_NONE = 255 };

/* The texts, */
extern u8* D_80078018[];
enum {
    TEXT_LEVEL_NAMES = 1, /* (of files) */
    TEXT_SAVE_TITLE = 12, /* "PM00:00:                       " */
    TEXT_SAVE_NAME,       /* "BASLUS-00884PM000000" */
    TEXT_RATING,
    TEXT_FAILED = 16,
    TEXT_STEREO = 20,     /* and mono */
    TEXT_KILLED = 22,     /* who has been, and what: eight */
    TEXT_RATINGS = 30,
    TEXT_ON = 106,
    TEXT_OFF,
    TEXT_QUIT = 110,
    TEXT_CONTINUE,
    TEXT_NEW_FILE,
    TEXT_CURRENT_LEVEL,
    TEXT_REALLY_QUIT,
    TEXT_YES = 118,
    TEXT_NO,
    TEXT_CHECKING = 121,
    TEXT_FORMAT_ERROR = 130,
    TEXT_OVERWRITE,
    TEXT_NO_CARD = 134,
    TEXT_LOADS,
    TEXT_SAVES,
    TEXT_LOADED,
    TEXT_SAVED,
    TEXT_LOAD_ERROR,
    TEXT_ERROR,
    TEXT_NO_BLOCKS,
    TEXT_RESTART,
    TEXT_EXIT = 144,
    TEXT_SAVE_ERROR,
    TEXT_CREDITS = 153,
    TEXT_SELECT = 169,
    TEXT_CANCEL = 171,
    TEXT_SURE = 173,
    TEXT_LEVELS,          /* their names */
    TEXT_FORMAT = 185,
    TEXT_NO_GAMES,
    TEXT_NO_CARD_1,       /* "Save games require a Memory card with at / least one free block" */
    TEXT_UNFORMATTED_1 = 190,
    TEXT_UNFORMATTED,
    TEXT_LOAD_GAME = 195
};
/* in two sizes, */
#define FONT_BIG 60
#define FONT_SMALL 243
/* and in their places */
typedef struct {
    /* 0x0 */ u16 text;
    /* 0x2 */ u8 font, unk3;
    /* 0x4 */ u16 color;
    /* 0x6 */ u16 x; /* | TEXT_CENTERED: around it */
    /* 0x8 */ u16 y;
} TextLine; /* size = 0xA */
SIZE(TextLine, 0xA);
#define TEXT_CENTERED 0x8000
extern TextLine D_800783F8[];
enum {
    LINE_WEAPONS = 10,    /* the menu in a level, */
    LINE_ITEMS,
    LINE_SAVE,
    LINE_LOAD,
    LINE_OPTIONS,
    LINE_CONTINUE,
    LINE_QUIT,
    LINE_SOUND = 18,      /* the options, */
    LINE_MUSIC,
    LINE_SPEECH,
    LINE_STEREO,
    LINE_SUBTITLES,
    LINE_VIBRATION,
    LINE_CONTROLS,
    LINE_CREDITS,
    LINE_TEST,            /* a page for tests */
    LINE_TEST_LEVEL,
    LINE_TEST_SOUND,
    LINE_TEST_MOVIE,
    LINE_TEST_IMMORTAL,
    LINE_CONTROLS_TITLE = 34,
    LINE_CREDITS_TITLE
};
s32 func_80015524(s32 glyph, s32 x, s32 y, s32 width, s32 height, s32 color, s32 partX, s32 partY);
void func_80015738(s32 glyph, s32 x, s32 y, s32 color, s32 width, s32 height);
s32 func_8001597C(s32 font, s32 x, s32 y, u8* text, s32 color);
s32 func_80015B10(s32 font, u8* text);
void func_80015BE8(s32 line);
s32 func_80015E18(s32 font, s32 x, s32 y, u8* text, s32 color, s32 unused);

/* The options */
typedef struct {
    /* 0x00 */ u8 speechOn, musicOn, soundOn, unk3;
    /* 0x04 */ u16 speech, music, sound; /* how loud: 0..256 */
    /* 0x0A */ u8 vibration;
    /* 0x0B */ u8 controls;  /* which button does what (pad.c) */
    /* 0x0C */ u8 subtitles;
    /* 0x0D */ u8 mono;      /* so says the menu; music.c has a voice for each side then */
    /* 0x10 */ s32 pieceAfter, piece; /* (saved with them: the music, D_800A2E94, D_8009AE88) */
} Options; /* size = 0x18 */
AT(Options, speech, 4);
AT(Options, vibration, 0xA);
AT(Options, pieceAfter, 0x10);
SIZE(Options, 0x18);
extern Options D_80077B34;

#endif
