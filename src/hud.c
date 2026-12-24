#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "actor.h"
#include "menu.h"
#include "task.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004C70C);
#else
/* A talk: what somebody says, and up to nine answers to choose from (the functions before these begin and end it). */
typedef struct {
    /* 0x0 */ s32 taken;  /* it has been said */
    /* 0x4 */ s32 color;  /* ANSWER_ */
    /* 0x8 */ s32 lines;
    /* 0xC */ s32 text;
} Answer; /* size = 0x10 */
#define ANSWERS 9
#define ANSWER_PLAIN 0
#define ANSWER_1 1          /* the one that can be chosen now, */
#define ANSWER_2 2          /* or was, */
#define ANSWER_NONE 3       /* (no answer: what the other one has said) */
typedef struct {
    /* 0x00 */ void* with;
    /* 0x04 */ s32 on;
    /* 0x08 */ s32 wait;    /* so many frames it is not shown */
    /* 0x0C */ s32 count;
    /* 0x10 */ s32 at;      /* the answer the buttons are at */
    /* 0x14 */ s32 chosen;  /* -1: none yet */
    /* 0x18 */ s32 blink;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 time;    /* since it was chosen */
    /* 0x24 */ s32 end;     /* (the level's time) */
    /* 0x28 */ s32 answersAt; /* then the answers come, */
    /* 0x2C */ s32 answersNow; /* or sooner */
    /* 0x30 */ s32 down;    /* the button is still down */
    /* 0x34 */ s32 color;   /* ANSWER_, of the one the buttons are at */
    /* 0x38 */ s32 lines;   /* of all together */
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 asks;    /* there are answers */
    /* 0x44 */ s32 speech, answerSpeech; /* what is to be heard */
    /* 0x4C */ s32 said;
    /* 0x50 */ s32 unk50[3];
    /* 0x5C */ s32 text;
    /* 0x60 */ Answer answers[ANSWERS];
} Talk; /* size = 0xF0 */
AT(Talk, blink, 0x18);
AT(Talk, asks, 0x40);
AT(Talk, text, 0x5C);
SIZE(Talk, 0xF0);
extern Talk D_800B84F4;
void func_8004C4BC(s32 all); /* nothing is said */
s32 func_8004C70C(void) {
    D_800B84F4.on = 0;
    func_8004C4BC(1);
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004C734);
#else
/* what is said in a level */
typedef struct {
    /* 0x0 */ s16 speech;
    /* 0x2 */ u16 text; /* from the texts' start on: how many lines it has, and it; '@' first: another color */
} TalkText;
#define TALK_TEXT(I) ((u8*)D_8009A9A0->unk10 + ((TalkText*)D_8009A9A0->unkC)[I].text)
void func_8001E60C(s32 font, u8* text, s32 x, s32 y, s32 color);
/* one of them is written, so many lines from below; how many it has */
s32 func_8004C734(s32 line, s32 how, s32 i, s32 unused, s32 unused2) {
    u8* text = TALK_TEXT(i);
    s32 lines, color;
    if (text == NULL) {
        return 0;
    }
    lines = *text++;
    switch (how) {
    case ANSWER_1:
        color = 1;
        break;
    case ANSWER_2:
        color = 5;
        break;
    case ANSWER_NONE:
        color = 20;
        break;
    default:
        color = 17;
        if (text != NULL && *text == '@') {
            color = 19;
        }
        break;
    }
    if (text != NULL && *text == '@') {
        text++;
    }
    func_8001E60C(FONT_SMALL, text, 10, 218 - line * 12, color);
    return lines;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004C834);
#else
extern s32 D_80086364, D_8008635C; /* a choice's actions and buttons, new (pad.c) */
#define ACTION_4 4
void func_80030F9C(s32 a);
s32 func_8004C640(s32 a);
s32 func_8004CD80(void);
void func_8004C3E4(s32 text, s32 answer); /* it is heard */
/* the buttons choose an answer, and which color each has */
void func_8004C834(s32 time) {
    Talk* t = &D_800B84F4;
    s32 lines, i;
    if (!t->on || t->wait != 0) {
        return;
    }
    if (t->chosen < 0) {
        if (D_8008635C & BUTTON_UP) {
            if (--t->at < 0) {
                t->at = t->count - 1;
            }
            t->color = ANSWER_1;
        }
        if (D_8008635C & BUTTON_DOWN) {
            if (++t->at >= t->count) {
                t->at = 0;
            }
            t->color = ANSWER_1;
        }
    }
    func_80030F9C(0);
    if ((D_80086364 & ACTION_4) | (D_8008635C & BUTTON_CROSS)) {
        if (t->chosen >= 0) {
            t->down = 0;
        } else if (!t->down) {
            t->down = 1;
            if (!t->asks) {
                if (!func_8004C640(5)) {
                    t->speech = -1;
                    func_80030F9C(1);
                }
            } else if (!func_8004CD80()) {
                t->answersNow = 1;
            } else {
                t->time = 0;
                t->color = ANSWER_2;
                t->chosen = t->at;
                func_8004C3E4(t->answers[t->at].text, 1);
            }
        }
    } else {
        t->down = 0;
    }
    lines = 0;
    for (i = t->count - 1; i >= 0; i--) {
        Answer* a = &t->answers[i];
        a->color = ANSWER_PLAIN;
        t->blink += time;
        if (i == t->chosen) {
            t->time += time;
            if (t->time > 1024) {
                t->answers[t->at].taken = 1;
            }
            if (t->blink > 614) {
                t->blink = 0;
                t->color ^= ANSWER_2;
            }
            a->color = t->color;
        } else if (i == t->at) {
            if (t->blink >= 820) {
                t->blink = 0;
            }
            a->color = t->color;
        }
        a->lines = *TALK_TEXT(a->text);
        lines += a->lines;
    }
    if (D_80077B34.subtitles) {
        lines += *TALK_TEXT(t->text);
    }
    t->lines = lines;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CB54);
#else
void func_8004C5D0(s32 a);
s32 func_8004C360(void);      /* is there still something to be heard? */
void func_8004C55C(s32 a);    /* the talk is over */
void func_8004D078(s32 x, s32 y, s32 width, s32 height, s32 green);
/* the texts at the screen's foot, each on its box */
s32 func_8004CB54(void) {
    Talk* t = &D_800B84F4;
    s32 answers, line, top, i;
    if (!t->on) {
        return 0;
    }
    if (t->asks) {
        func_8004C5D0(1);
    }
    if (t->asks ? t->end < D_8009A9A0->time : !func_8004C360()) {
        func_8004C55C(0);
        return 0;
    }
    if (t->chosen >= 0 && t->time >= 2868) {
        t->wait = 2;
        return 0;
    }
    if (t->wait > 0) {
        t->wait--;
        return 0;
    }
    answers = func_8004CD80();
    if (answers) {
        t->answersNow = 1;
    }
    line = t->lines;
    if (D_80077B34.subtitles) {
        s32 lines = func_8004C734(line, ANSWER_NONE, t->text, 1, t->count);
        func_8004D078(8, 209 - line * 12, 304, lines * 12, 0);
        line -= lines;
    }
    top = line;
    for (i = 0; i < t->count && answers; i++) {
        line -= func_8004C734(line, t->answers[i].color, t->answers[i].text, answers, t->count - i - 1);
    }
    if (i != 0) {
        func_8004D078(8, 209 - top * 12, 304, (top - line) * 12, 1);
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CD80);
#else
/* are the answers there already? (when it has been said, or by the time that takes; or sooner by the button) */
s32 func_8004CD80(void) {
    if (D_8009A9A0->time >= D_800B84F4.answersAt && (!D_80077B34.speechOn || !func_8004C360())) {
        return 1;
    }
    return D_800B84F4.answersNow;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CDFC);
#else
extern s32 D_8007774C; /* who has the input: */
#define INPUT_TALK 4
/* one more answer */
void func_8004CDFC(s32 text) {
    if (D_800B84F4.on) {
        D_800B84F4.asks = 1;
        if (D_800B84F4.count < ANSWERS) {
            D_800B84F4.answers[D_800B84F4.count++].text = text;
        }
        D_8007774C = INPUT_TALK;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CE50);
#else
/* it lasts another second */
void func_8004CE50(void) {
    D_800B84F4.end = D_8009A9A0->time + 4096;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CE70);
#else
/* was that the answer? */
s32 func_8004CE70(s32 text) {
    s32 taken = 0;
    s32 i;
    if (D_800B84F4.on) {
        for (i = 0; i < D_800B84F4.count; i++) {
            if (D_800B84F4.answers[i].text == text && D_800B84F4.answers[i].taken) {
                taken = 1;
            }
        }
    }
    return taken;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CEE4);
#else
void func_8004CEE4(void* with) {
    if (D_800B84F4.with == with) {
        D_800B84F4.unk3C = 1;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CF08);
#else
s32 func_80051E2C(s32 task, void* data, s32 size, s32 what); /* to a saved game, 0: no room; */
s32 func_80051E84(void* data, s32 size);                     /* and from there: how much there was */
extern s32 D_8007AAD0;             /* how important the talk is */
extern s32 D_8007A0D4, D_8007A0D8; /* the last piece of music: its track, its number */
extern s32 D_8007A0DC, D_8007A0E0; /* and of speech */
typedef struct {
    /* 0x0 */ s16 important;
    /* 0x2 */ s16 musicTrack, music, speechTrack, speech;
    /* 0xA */ s16 unkA;
} TalkSave; /* size = 0xC */
#define SAVED_TALK 4
s32 func_8004CF08(s32 task) {
    TalkSave s;
    s.important = D_8007AAD0;
    s.musicTrack = D_8007A0D4;
    s.music = D_8007A0D8;
    s.speechTrack = D_8007A0DC;
    s.speech = D_8007A0E0;
    s.unkA = 0;
    return func_80051E2C(task, &s, sizeof(s), SAVED_TALK) != 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CF70);
#else
extern s32 D_800A2E94, D_8009AE88; /* what is to play (music.h) */
void func_80013218(s32 stream);
void func_80013314(void);
void func_800131C8(void);
s32 func_8004CF70(s32 what) {
    TalkSave s;
    s.important = D_8007AAD0;
    s.musicTrack = -1;
    s.music = -1;
    s.speechTrack = -1;
    s.speech = -1;
    if (what != SAVED_TALK || func_80051E84(&s, sizeof(s)) == 0) {
        return 1;
    }
    D_8007AAD0 = s.important;
    if (s.important != 0) {
        D_8007774C = INPUT_TALK;
    } else {
        D_8007774C = 0;
    }
    D_8007A0D4 = s.musicTrack;
    D_8007A0D8 = s.music;
    D_8007A0DC = s.speechTrack;
    D_8007A0E0 = s.speech;
    D_800A2E94 = s.speech;
    D_8009AE88 = s.music;
    if (D_80077B34.musicOn) {
        func_80013314();
    } else {
        func_800131C8();
    }
    func_80013218(0);
    func_80013218(1);
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004D078);
#else
typedef struct {
    u32 tag;
    u8 r, g, b, code;
    s16 x0, y0, x1, y1, x2, y2, x3, y3;
} PolyF4; /* size = 0x18 */
void SetDrawTPage(void* p, s32 drawShown, s32 dither, s32 tpage);
/* a dark box one can see through, blue or green */
void func_8004D078(s32 x, s32 y, s32 width, s32 height, s32 green) {
    PolyF4* p = (PolyF4*)D_80088A08;
    void* mode;
    if ((u32)(D_80088A2C - D_80088A08) < sizeof(PolyF4) + 8) {
        return;
    }
    D_80088A08 += sizeof(PolyF4);
    ((u8*)&p->tag)[3] = 5;
    p->code = 0x28;
    x -= 160;
    y -= 120;
    if (green) {
        p->r = 0;
        p->g = 32;
        p->b = 0;
    } else {
        p->r = 0;
        p->g = 0;
        p->b = 32;
    }
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + width;
    p->y1 = y;
    p->x2 = x;
    p->y2 = y + height;
    p->x3 = x + width;
    p->y3 = y + height;
    p->code |= 2;
    AddPrim(D_80088A14, p);
    mode = D_80088A08;
    D_80088A08 += 8;
    SetDrawTPage(mode, 0, 1, 0);
    AddPrim(D_80088A14, mode);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004D184);
#else
extern s32 D_800B6AD8; /* the game is over, and why: */
#define OVER_PLAYS 2
#define OVER_WON 3
s32 func_80021C70(Body* b, void* owner); /* a halo; -1: there are too many */
void func_800220AC(s32 halo, s32 r, s32 g, s32 b, s32 unused);
void func_80022194(s32 halo);
void func_80022174(s32 halo, s32 a);
void func_80022108(s32 halo, s32 size);
Body* func_80042E0C(void); /* who is played */
void func_8004BDB0(void);  /* his sword is off, */
void func_8004BE24(void);  /* and on */
s32 func_8002ABD8(Body* b, s32 kind); /* the bone of that kind */
s32 func_8002AD18(Body* b, u32 bone); /* what hangs on a bone is not drawn, */
s32 func_8002ADA4(Body* b, u32 bone); /* a bone is */
s32 func_8002B5F0(Body* b, s32 bone, SVec* at);
void func_8004E330(s32 percent);
void func_8001ECA8(s32 item, s32 unused); /* a message (menu3.c) */
void func_8004C040(SVec* at, s32 a);      /* sparks */
#define HALO_NONE (-1)
/* something the level's script asks for */
s32 func_8004D184(Actor* actor, u32 what, s32 a, s32 b) {
    Body* body = actor->body;
    SVec at;
    switch (what) {
    case 1:
        D_800B6AD8 = OVER_WON;
        break;
    case 2:
        if (body->halo < 0) {
            body->halo = func_80021C70(body, actor);
            switch (a) {
            case 1:
                func_800220AC(body->halo, 255, 0, 0, 255);
                break;
            case 2:
                func_800220AC(body->halo, 0, 0, 255, 255);
                break;
            case 3:
                func_800220AC(body->halo, 96, 0, 96, 255);
                break;
            case 4:
                func_800220AC(body->halo, 255, 255, 0, 255);
                break;
            case 5:
                func_800220AC(body->halo, 0, 255, 255, 255);
                break;
            }
        }
        break;
    case 3:
        if (body->halo != HALO_NONE) {
            func_80022194(body->halo);
        }
        body->halo = HALO_NONE;
        break;
    case 4:
        func_80022174(body->halo, a);
        break;
    case 5:
        func_80022108(body->halo, b);
        break;
    case 8:
        if (func_80042E0C() == actor->body) {
            func_8004BDB0();
        } else {
            func_8002AD18(actor->body, func_8002ABD8(actor->body, 7));
        }
        break;
    case 9:
        if (func_80042E0C() == actor->body) {
            func_8004BE24();
        } else {
            func_8002ADA4(actor->body, func_8002ABD8(actor->body, 8));
        }
        break;
    case 14:
        if (D_800B6AD8 == OVER_PLAYS) {
            D_800B6AD8 = a + 5;
        }
        break;
    case 15:
        func_8004E330(actor->health * 100 / actor->spawn->unk6);
        break;
    case 17:
        func_8002E3C8(actor->sound);
        break;
    case 18:
        func_8001ECA8(a, 0x4000);
        break;
    case 19:
        func_8002B5F0(actor->body, func_8002ABD8(actor->body, a == 0 ? 9 : a == 1 ? 11 : 12), &at);
        func_8004C040(&at, b);
        break;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004D4C4);
#else
/* The player's bars: how bright each is, until when it gets (or stays) bright, and what it shows, which follows the
 * truth by one in each frame. They come when something changes and go a while later. */
#define PLAYERS 4
#define WEAPONS 13
typedef struct {
    u8 bits[6];
} Items;
typedef struct {
    /* 0x00 */ s32 health; /* 0..100 */
    /* 0x04 */ s32 force;  /* the same */
    /* 0x08 */ s32 weapon;
    /* 0x0C */ s32 firstWeapon;
    /* 0x10 */ s32 ammo[WEAPONS];
    /* 0x44 */ Items items;
} Status; /* size = 0x4C */
SIZE(Status, 0x4C);
typedef struct {
    Status of[PLAYERS];
} AllStatus;
extern AllStatus D_800B8630;
extern AllStatus D_800B8764; /* as the level began */
extern s32 D_800B8894;       /* who is played, */
extern Status* D_800B2F10;   /* his */
extern s32 D_800B8760;       /* an enemy's health (0: none is shown) */
extern s32 D_800B85FC, D_800B8604, D_800B8600, D_800B8608; /* how bright: health, Force, weapon, the enemy's health; */
extern s32 D_800B860C, D_800B8614, D_800B8610, D_800B8618; /* and how bright they are to be */
extern s32 D_800B8620, D_800B8624, D_800B8628; /* what is shown */
extern s32 D_800B861C;       /* (for the blinking) */
extern s32 D_80077B20, D_80077B24; /* a level's name, a message (menu3.c) */
extern u8 D_8007AB1C[][4];   /* the bars' color, by who is played */
extern s16 D_8007AB04[];     /* the weapons' pictures (0: none) */
#define BAR_BRIGHT 0x3000    /* (more than all: so it stays for a while) */
#define BRIGHT 0x1000
#define PIECE_FRAME 58
#define PIECE_BAR 59
#define PIECE_DIGIT 243
#define BAR_WIDTH 52
void func_8001E5AC(s32 x, s32 y, s32 wider, s32 piece, u8* color);
void func_8001EA9C(void);
void func_8001EB38(void);
void func_8001EBF0(void);
s32 func_8004DEC4(void);
s32 func_8004E06C(s32 task);
s32 func_8004E098(s32 what);
/* 1: it is as bright as it is to be */
static inline s32 brighten(s32* bright, s32 until, s32 time) {
    if (until >= *bright) {
        *bright += time * 0x4000 >> 12;
        if (*bright >= until) {
            *bright = until;
            return 1;
        }
    } else {
        *bright -= time * 819 >> 12;
        if (*bright < 0) {
            *bright = 0;
        }
    }
    return 0;
}
static inline s32 follow(s32 shown, s32 real) {
    return shown < real ? shown + 1 : real < shown ? shown - 1 : shown;
}
static inline void draw_bar(s32 x, s32 y, s32 part, u8* color) {
    s32 width = part * BAR_WIDTH >> 12;
    if (width < 3) {
        width = 3;
    }
    if (part != 0) {
        func_8001E5AC(x, y, width - 51, PIECE_BAR, color);
    }
}
/* the task "Player Status" */
s32 func_8004D4C4(s32 message, s32 a, s32 time) {
    s32 answer = TASK_IGNORES;
    s32 bright;
    u8 color[4];
    switch (message) {
    case MSG_BOOT:
    case MSG_NEW_GAME:
        func_8008470C(&D_800B8630, 0, sizeof(D_800B8630));
        D_800B2F10 = NULL;
        D_800B8894 = -1;
        answer = TASK_DONE;
        break;
    case MSG_QUIT:
    case 19:
        answer = TASK_DONE;
        break;
    case MSG_SAVE:
        answer = func_8004E06C(a);
        break;
    case MSG_LOAD:
        answer = func_8004E098(a);
        D_80077B20 = 0;
        break;
    case MSG_LEVEL:
        func_8001EA9C();
        answer = func_8004DEC4();
        D_800B8764 = D_800B8630;
        break;
    case MSG_LEVEL_END:
        func_8004DEC4();
        break;
    case MSG_AGAIN:
        D_800B8630 = D_800B8764;
        break;
    case MSG_FRAME:
        D_800B8620 = follow(D_800B8620, D_800B2F10->health);
        D_800B8624 = follow(D_800B8624, D_800B2F10->force);
        D_800B8628 = follow(D_800B8628, D_800B8760);
        D_800B861C += time;
        break;
    case MSG_DRAW:
        answer = TASK_DONE;
        if (D_80077B20 != 0) {
            func_8001EB38();
        }
        if (D_80077B24 != 0) {
            func_8001EBF0();
        }
        if (D_800B2F10 == NULL) {
            break;
        }
        if (brighten(&D_800B85FC, D_800B860C, time) && D_800B2F10->health >= 16 && D_800B2F10->weapon == 0) {
            D_800B860C = 0;
        }
        if (brighten(&D_800B8604, D_800B8614, time)) {
            D_800B8614 = 0;
        }
        if (brighten(&D_800B8600, D_800B8610, time)) {
            D_800B8610 = 0;
        }
        if (brighten(&D_800B8608, D_800B8618, time) && D_800B8760 == 0) {
            D_800B8618 = 0;
        }
        bright = D_800B85FC;
        if (bright != 0) {
            u8* c = D_8007AB1C[D_800B8894];
            s32 part, red, green;
            if (bright > BRIGHT) {
                bright = BRIGHT;
            }
            if (D_800B2F10->health < 16) {
                /* it blinks */
                s32 sine = func_80084ADC(D_800B861C & 0xFFF);
                color[0] = (((ABS(sine) - 1) >> 5) + 20) * bright >> 12;
                color[1] = c[1] * bright >> 11;
                color[2] = c[2] * bright >> 11;
            } else {
                color[0] = c[0] * bright >> 12;
                color[1] = c[1] * bright >> 12;
                color[2] = c[2] * bright >> 12;
            }
            func_8001E5AC(20, 208, 0, PIECE_FRAME, color);
            /* green when all is well, then yellow, then red */
            part = (D_800B8620 << 12) / 100;
            if (part >= 2048) {
                red = (4096 - (part - 2048) * 2) >> 4;
                red = red > 255 ? 255 : red < 0 ? 0 : red;
                green = 127;
            } else {
                green = part * 2 >> 4;
                green = green > 255 ? 255 : green < 0 ? 0 : green;
                red = 127;
            }
            color[0] = red * bright >> 12;
            color[1] = green * bright >> 12;
            color[2] = 0;
            draw_bar(25, 210, part, color);
        }
        if (D_800B8604 != 0 && (u32)D_800B8894 < 2) {
            u8* c = D_8007AB1C[D_800B8894];
            bright = D_800B8604 > BRIGHT ? BRIGHT : D_800B8604;
            color[0] = c[0] * bright >> 12;
            color[1] = c[1] * bright >> 12;
            color[2] = c[2] * bright >> 12;
            func_8001E5AC(20, 194, 0, PIECE_FRAME, color);
            color[0] = 0;
            color[1] = 0;
            color[2] = bright * 255 >> 12;
            draw_bar(25, 196, (D_800B8624 << 12) / 100, color);
        }
        if (D_800B8600 != 0 && D_800B2F10->weapon > 0) {
            s32 picture;
            bright = D_800B8600 > BRIGHT ? BRIGHT : D_800B8600;
            color[0] = color[1] = color[2] = bright * 200 >> 12;
            picture = D_8007AB04[D_800B2F10->weapon];
            if (picture != 0) {
                func_8001E5AC(260, 208, 0, picture, color);
            }
            if (D_800B2F10->weapon != 1 && D_800B2F10->weapon != 9) {
                s32 ammo = D_800B2F10->ammo[D_800B2F10->weapon];
                if (ammo > 0) {
                    s32 x = 251;
                    color[0] = bright * 20 >> 12;
                    color[1] = bright * 150 >> 12;
                    color[2] = bright * 20 >> 12;
                    do {
                        func_8001E5AC(x, 212, 0, PIECE_DIGIT + ammo % 10, color);
                        x -= 8;
                        ammo /= 10;
                    } while (ammo != 0);
                }
            }
        }
        if (D_800B8608 != 0) {
            bright = D_800B8608 >= BRIGHT ? BRIGHT - 1 : D_800B8608;
            color[0] = color[1] = color[2] = bright >> 4;
            func_8001E5AC(140, 20, 0, PIECE_FRAME, color);
            color[0] = bright * 255 >> 12;
            color[1] = 0;
            color[2] = 0;
            draw_bar(145, 22, (D_800B8628 << 12) / 100, color);
        }
        break;
    }
    return answer;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004DEC4);
#else
/* all are well */
s32 func_8004DEC4(void) {
    D_800B8630.of[0].health = 100;
    D_800B8630.of[1].health = 100;
    D_800B8630.of[2].health = 100;
    D_800B8630.of[3].health = 100;
    D_800B8620 = 100;
    D_800B860C = 0;
    D_800B85FC = 0;
    D_800B8614 = 0;
    D_800B8604 = 0;
    D_800B8618 = 0;
    D_800B8608 = 0;
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004DF20);
#else
extern s32 D_800B85E8, D_800B85EC, D_800B85F0, D_800B85F4; /* D_800B860C and so on, meanwhile */
/* the bars go for a while (while there are black bars above and below the picture), and come back */
void func_8004DF20(s32 on) {
    if (on) {
        D_800B860C = D_800B85E8;
        D_800B8614 = D_800B85EC;
        D_800B8618 = D_800B85F0;
        D_800B8610 = D_800B85F4;
    } else {
        D_800B85E8 = D_800B860C;
        D_800B85EC = D_800B8614;
        D_800B85F0 = D_800B8618;
        D_800B85F4 = D_800B8610;
        D_800B860C = 0;
        D_800B85FC = 0;
        D_800B8604 = 0;
        D_800B8614 = 0;
        D_800B8608 = 0;
        D_800B8600 = 0;
        D_800B8618 = 0;
        D_800B8610 = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004DFDC);
#else
extern Items D_800B7D12; /* what the one who is played has, in the game's flags */
/* somebody else is played */
void func_8004DFDC(s32 who) {
    D_800B8894 = who;
    if (D_800B2F10 != NULL) {
        D_800B2F10->items = D_800B7D12;
    }
    D_800B2F10 = &D_800B8630.of[who];
    D_800B7D12 = D_800B2F10->items;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E06C);
#else
#define SAVED_STATUS 1
s32 func_8004E06C(s32 task) {
    return func_80051E2C(task, &D_800B8630, sizeof(D_800B8630), SAVED_STATUS) != 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E098);
#else
s32 func_8004E098(s32 what) {
    if (what != SAVED_STATUS) {
        return 1;
    }
    return func_80051E84(&D_800B8630, sizeof(D_800B8630)) == 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E0CC);
#else
#define ITEM_HEALTH 13     /* 25, */
#define ITEM_ALL_HEALTH 14 /* 100 */
s32 func_8001ED1C(s32 item); /* was that the last message? */
void func_8004E1C0(s32 health);
void func_8004E238(s32 more);
/* is it picked up? Not if he is well. */
s32 func_8004E0CC(s32 item) {
    if (D_800B2F10->health >= 100) {
        if (!func_8001ED1C(13)) {
            func_8001ECA8(13, 0x4000);
        }
        return 0;
    }
    switch (item) {
    case ITEM_HEALTH:
        func_8001ECA8(10, 0x4000);
        func_8004E238(25);
        break;
    case ITEM_ALL_HEALTH:
        func_8001ECA8(11, 0x4000);
        func_8004E1C0(100);
        break;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E170);
#else
#define ITEM_WEAPONS 17 /* the first; weapon 2 */
extern s32 D_8007AB2C[]; /* what is in them */
void func_8004E2AC(s32 weapon, s32 more);
s32 func_8004E170(s32 item) {
    func_8004E2AC(item - 15, D_8007AB2C[item - ITEM_WEAPONS]);
    func_8001ECA8(item - 3, 0x4000);
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E1C0);
#else
void func_8004E1C0(s32 health) {
    D_800B860C = BAR_BRIGHT;
    D_800B2F10->health = health;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E1DC);
#else
void func_8004E1DC(s32 health) {
    D_800B8620 = health;
    D_800B860C = BAR_BRIGHT;
    D_800B2F10->health = health;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E200);
#else
void func_8004E200(s32 less) {
    D_800B2F10->health -= less;
    if (D_800B2F10->health < 0) {
        D_800B2F10->health = 0;
    }
    D_800B860C = BAR_BRIGHT;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E238);
#else
void func_8004E238(s32 more) {
    D_800B2F10->health += more;
    if (D_800B2F10->health > 100) {
        D_800B2F10->health = 100;
    }
    D_800B860C = BAR_BRIGHT;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E280);
#else
void func_8004E280(s32 weapon) {
    if (D_800B2F10->weapon != weapon) {
        D_800B8610 = BAR_BRIGHT;
    }
    D_800B2F10->weapon = weapon;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E2AC);
#else
void func_8004E2AC(s32 weapon, s32 more) {
    D_800B8610 = BAR_BRIGHT;
    D_800B2F10->ammo[weapon] += more;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E2DC);
#else
void func_8004E2DC(s32 weapon, s32 less) {
    D_800B8610 = BAR_BRIGHT;
    D_800B2F10->ammo[weapon] -= less;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E30C);
#else
void func_8004E30C(s32 force) {
    D_800B8624 = force;
    D_800B8614 = BAR_BRIGHT;
    D_800B2F10->force = force;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E330);
#else
/* an enemy's health is shown (0: not any more) */
void func_8004E330(s32 percent) {
    if (percent < 0) {
        percent = 0;
    } else if (percent > 100) {
        percent = 100;
    }
    D_800B8760 = percent;
    if (percent != 0) {
        D_800B8618 = BAR_BRIGHT;
    } else {
        if (D_800B8608 > BRIGHT) {
            D_800B8608 = BRIGHT;
        }
        D_800B8618 = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E390);
#else
#define FREE_NODE ((ListNode*)-1)
#define NODE_AFTER(N, SIZE) ((ListNode*)((u8*)(N) + (SIZE) + sizeof(ListNode)))
/* a new list, with room for so many things of that size */
List* func_8004E390(s32 size, s32 count) {
    List* list = func_80011CFC((size + sizeof(ListNode)) * count + sizeof(List));
    ListNode* n = (ListNode*)(list + 1);
    s32 i;
    list->self = (s32)list;
    list->first = NULL;
    list->at = NULL;
    list->unk14 = 0;
    list->size = size;
    list->count = count;
    for (i = 0; i < count; i++) {
        n->next = FREE_NODE;
        n = NODE_AFTER(n, size);
    }
    return list;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E424);
#else
/* A list goes. A copy's `self` is less than 0, and it stays, as it is no block of the heap's. (But so is an address on the
 * PlayStation: none ever goes. The port's have bit 30 instead of the top one, and a copy's has not.) */
#ifdef TPM_PORT
#define LESS_THAN_0(SELF) ((SELF) < 0 || ((SELF) & 0x40000000))
#else
#define LESS_THAN_0(SELF) ((SELF) < 0)
#endif
void func_8004E424(List* list) {
    if (!LESS_THAN_0(list->self)) {
        list->self = 0;
        func_80011DC4(list);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E44C);
#else
/* to go through a list from where it is while others do, too */
List* func_8004E44C(List* list, List* copy) {
    list = ADDR24(list);
    *copy = *list;
    copy->self = -(s32)list;
    return copy;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E498);
#else
/* a new thing in a list, the first one now; NULL: there is no room */
void* func_8004E498(List* list) {
    ListNode* n = (ListNode*)(list + 1);
    s32 i = 0;
    while (n->next != FREE_NODE) {
        n = NODE_AFTER(n, list->size);
        if (++i >= list->count) {
            return NULL;
        }
    }
    n->next = list->first;
    list->first = n;
    return n + 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E4F8);
#else
/* from the first one on (its result only makes sense if there is one) */
void* func_8004E4F8(List* list) {
    list->at = list->first;
    return list->at + 1;
}
#endif

/* the next one of a list (what follows its link), NULL at the end; then it starts again */
void* func_8004E50C(List* list) {
    ListNode* n = list->at;
    if (n != NULL) {
        list->at = n->next;
        return n + 1;
    }
    list->at = list->first;
    return NULL;
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E53C);
#else
/* one goes */
void func_8004E53C(List* list, void* one) {
    ListNode* n = (ListNode*)one - 1;
    if (list == NULL || one == NULL) {
        return;
    }
    if (list->first == n) {
        list->first = n->next;
    } else {
        ListNode* before = list->first;
        while (before->next != n) {
            before = before->next;
        }
        before->next = n->next;
    }
    if (list->at == n) {
        list->at = n->next;
    }
    n->next = FREE_NODE;
}
#endif
