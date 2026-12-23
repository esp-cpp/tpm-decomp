#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_80010000);
#else
/* the motors of a controller: how they are asked for (libpad), and what is wanted of them */
typedef struct {
    /* 0x0 */ s32 size; /* -1: not one to use, 0: on or off, 1: how strong */
    /* 0x4 */ s32 level;
} Motor;
extern Motor D_8008631C[6];
extern u8 D_80086314[6];  /* what it gets */
extern s32 D_80077754;    /* how many */
extern s32 D_8008634C;    /* the frames it shakes yet */
extern s32 D_80086350;    /* why: only something as important takes its place */
void func_80010000(s32 stops) {
    s32 i;
    if (stops) {
        func_8008470C(D_80086314, 0, sizeof(D_80086314));
    }
    D_8008634C = 0;
    D_80086350 = -1;
    for (i = 0; i < D_80077754; i++) {
        D_8008631C[i].level = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_80010074);
#else
extern s32 D_8008681C; /* there is a controller; -1: not known yet */
/* 1: one has just been put in */
s32 func_80010074(s32 there) {
    s32 isNew = 0;
    if (D_8008681C != there) {
        if (there == 1) {
            isNew = D_8008681C != -1;
        } else if (there == 0) {
            func_80010000(0);
            D_80077754 = 0;
        }
    }
    D_8008681C = there;
    return isNew;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_800100E8);
#else
s32 func_80060BC8(s32 port, s32 motor, s32 what);        /* PadInfoAct */
void func_80060CD4(s32 port, u8* data, s32 bytes);       /* PadSetAct */
extern u8 D_80077B3E;  /* it may shake (options) */
extern s32 D_8008636C; /* one was put in: its motors are not known yet */
/* which motors it has */
void func_800100E8(void) {
    s32 i;
    D_80077754 = func_80060BC8(0, -1, 0);
    for (i = 0; i < D_80077754; i++) {
        D_8008631C[i].size = -1;
        if (func_80060BC8(0, i, 1) == 1) {
            D_8008631C[i].size = func_80060BC8(0, i, 3);
        }
    }
    func_8008470C(D_80086314, 0, sizeof(D_80086314));
    if (D_80077754 != 0) {
        func_80060CD4(0, D_80086314, sizeof(D_80086314));
    }
    if (D_8008636C != 0 && D_80077754 != 0) {
        D_80077B3E = 1;
    }
    D_8008636C = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_80010204);
#else
/* what a controller sends */
typedef struct {
    /* 0x00 */ u8 status;   /* 255: nothing */
    /* 0x01 */ u8 id;       /* PAD_ */
    /* 0x02 */ u16 buttons; /* 0: pressed; the bytes the other way round */
    /* 0x04 */ u8 rightX, rightY, leftX, leftY;
    /* 0x08 */ u8 unk8[26];
} Pad; /* size = 0x22 */
SIZE(Pad, 0x22);
#define PAD_BUTTONS 0x41
#define PAD_STICKS 0x73
extern Pad D_8008637C[2]; /* the library's */
void PadInitDirect(Pad* first, Pad* second);
void func_80060ABC(void);        /* PadStartCom */
s32 func_80060AFC(s32 port);     /* PadGetState */
s32 VSync(s32 mode);
#define PAD_NONE 0
#define PAD_SIMPLE 2 /* (buttons, and no motors) */
#define PAD_STABLE 6 /* it is known what it has */
void func_80010204(void) {
    s32 state;
    D_8008636C = 0;
    func_80010074(-1);
    PadInitDirect(&D_8008637C[0], &D_8008637C[1]);
    func_80060ABC();
    VSync(2);
    VSync(20);
    do {
        WAITS();
        state = func_80060AFC(0);
    } while (state != PAD_SIMPLE && state != PAD_NONE && state != PAD_STABLE);
    func_80010074(state != PAD_NONE);
    func_800100E8();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_800102A4);
#else
void EnterCriticalSection(void);
void ExitCriticalSection(void);
void func_80010C80(void);
void func_80010DB8(void);
void func_80010F54(void);
void func_80010F84(void);
void func_8001EA2C(void); /* (a direction that is held counts again) */
s32 func_80060C9C(s32 port, u8* order); /* PadSetActAlign: 0 if not now */
/* the buttons */
#define BUTTON_SELECT 0x100
#define BUTTON_START 0x800
#define BUTTON_UP 0x1000
#define BUTTON_RIGHT 0x2000
#define BUTTON_DOWN 0x4000
#define BUTTON_LEFT 0x8000
/* and what they are for (some of it) */
#define ACTION_SIDESTEP 8
#define ACTION_RUN 0x10
#define ACTION_RIGHT 0x200
#define ACTION_LEFT 0x800
extern s16 D_8007E1B8[][16]; /* by the options' choice and the button */
extern u8 D_80077B3F;        /* that choice */
extern Pad D_800863C0[2];    /* a frame's */
extern s32 D_800B778C, D_800B7788; /* vertical blanks: so far, in the last frame */
extern s32 D_80077894, D_80077898; /* a demo is to play, to be made; */
extern s32 D_8007788C, D_80077890; /* it plays, is made */
extern s32 D_80077748, D_80077750; /* the last frame's buttons and actions */
extern s32 D_80086818, D_80086404; /* the buttons that are down; those new in this frame, */
extern s32 D_80086814, D_80086410, D_80086374; /* the same of actions; those that are over */
extern s32 D_8008640C;       /* buttons that do not count until they are let go */
extern s32 D_80077878;       /* no action */
extern s32 D_800B6AE8;       /* so many frames without any */
extern struct { u8 x, y, rightX, rightY; } D_80086310; /* the sticks: 0..255 */
extern s32 D_80086370;       /* so long both start and select */
extern s32 D_800B6ADC, D_800B6AD8; /* the game is over, and why: */
#define OVER_RESET 5
extern s32 D_8007774C;       /* who has the input: */
#define INPUT_MENU 2
#define INPUT_TALK 4
extern s32 D_80086368, D_80086408; /* a menu's buttons, new and down */
extern s32 D_80086364, D_8008635C; /* a choice's actions and buttons, new */
extern u8 D_80077758[6];     /* which motor gets which byte */
#define STICK_MIDDLE 128
#define NEAR_MIDDLE(V) ((V) >= 92 && (V) <= 164)
#define IS_PAD(P) (((P)->id == PAD_BUTTONS || (P)->id == PAD_STICKS) && (P)->status != 255)
static s32 stick(s32 v) {
    return NEAR_MIDDLE(v) ? STICK_MIDDLE : v;
}
/* the input of a frame */
void func_800102A4(void) {
    Pad* pad = &D_800863C0[0];
    s32 actions = 0;
    s32 buttons, sticks, there, last;
    s32 port = 0;
    s32 taken = 0;
    u32 i;
    EnterCriticalSection();
    D_800B7788 = D_800B778C;
    D_800B778C = 0;
    ExitCriticalSection();
    if (D_80077894 != 0) {
        func_80010F84();
    }
    if (D_8007788C != 0) {
        func_80010C80();
    }
    if (D_80077898 != 0) {
        func_80010F54();
    }
    if (D_80077890 != 0) {
        func_80010DB8();
    }
    if (D_8007788C == 0) {
        D_800863C0[0] = D_8008637C[0];
    }
    if (!IS_PAD(pad)) {
        /* the second one, then (which nobody copies) */
        if (IS_PAD(&D_800863C0[1])) {
            D_800863C0[0] = D_800863C0[1];
            func_80010074(0);
            port = 1;
        }
    } else {
        if (func_80010074(1)) {
            D_8008636C = 1;
        }
    }
    if (IS_PAD(pad)) {
        there = 1;
        sticks = pad->id >> 4 == PAD_STICKS >> 4;
        buttons = ((pad->buttons & 0xFF) << 8 | pad->buttons >> 8) ^ 0xFFFF;
    } else {
        there = 0;
        sticks = 0;
        buttons = 0;
    }
    func_80010074(there);
    if (D_8008681C != 0 && D_8008636C != 0 && func_80060AFC(port) == PAD_STABLE) {
        func_800100E8();
    }
    if (D_800B6AE8 != 0) {
        buttons = 0;
    }
    D_8008640C &= buttons;
    buttons &= ~D_8008640C;
    for (i = 0; i < 16; i++) {
        if (buttons & 1 << i) {
            actions |= D_8007E1B8[D_80077B3F][i];
        }
    }
    last = D_80077748;
    D_80077748 = buttons;
    D_80086818 = buttons;
    D_80086404 = (buttons ^ last) & buttons;
    last = D_80077750;
    D_80077750 = actions;
    D_80086814 = actions;
    D_80086410 = (actions ^ last) & actions;
    D_80086374 = (actions ^ last) & ~actions;
    D_80077878 = actions == 0;
    if (sticks) {
        D_80086310.x = stick(pad->leftX);
        D_80086310.y = stick(pad->leftY);
        D_80086310.rightX = stick(pad->rightX);
        D_80086310.rightY = stick(pad->rightY);
        if (D_80086310.rightX < 90) {
            D_80086818 |= BUTTON_LEFT;
            D_80086814 |= ACTION_SIDESTEP;
        } else if (D_80086310.rightX > 166) {
            D_80086818 |= BUTTON_RIGHT;
            D_80086814 |= ACTION_SIDESTEP;
        }
        if (D_80086310.y < 33) {
            D_80086814 |= ACTION_RUN;
        }
    }
    if (D_80077B3F == 1 && (D_80086814 & (ACTION_LEFT | ACTION_RIGHT)) != (ACTION_LEFT | ACTION_RIGHT)) {
        /* (the choice with a button to each side) */
        if ((D_80086814 & (ACTION_LEFT | ACTION_SIDESTEP)) == (ACTION_LEFT | ACTION_SIDESTEP)) {
            D_80086818 = (D_80086818 | BUTTON_LEFT) & ~BUTTON_RIGHT;
        } else if ((D_80086814 & (ACTION_RIGHT | ACTION_SIDESTEP)) == (ACTION_RIGHT | ACTION_SIDESTEP)) {
            D_80086818 = (D_80086818 | BUTTON_RIGHT) & ~BUTTON_LEFT;
        }
    }
    if (D_800B6AE8 != 0) {
        D_80086818 = 0;
        D_80086814 = 0;
    }
    /* the buttons move the stick */
    if (D_80086818 & BUTTON_LEFT) {
        D_80086310.x = 0;
    } else if (D_80086818 & BUTTON_RIGHT) {
        D_80086310.x = 255;
    } else if (!sticks) {
        D_80086310.x = STICK_MIDDLE;
    }
    if (D_80086818 & BUTTON_DOWN) {
        D_80086310.y = 255;
    } else if (D_80086818 & BUTTON_UP) {
        D_80086310.y = 0;
    } else if (!sticks) {
        D_80086310.y = STICK_MIDDLE;
    }
    D_80086310.rightX = STICK_MIDDLE;
    D_80086310.rightY = STICK_MIDDLE;
    if ((D_80086818 & (BUTTON_START | BUTTON_SELECT)) == (BUTTON_START | BUTTON_SELECT)) {
        if (++D_80086370 > 50) {
            D_800B6ADC = 1;
            D_800B6AD8 = OVER_RESET;
        }
    } else {
        D_80086370 = 0;
    }
    /* a menu, or a choice in a talk, has it all but start and select (of the actions, 0x800: left) */
    switch (D_8007774C) {
    case INPUT_MENU:
        D_80086368 = D_80086404;
        D_80086408 = D_80086818;
        func_8001EA2C();
        taken = 1;
        break;
    case INPUT_TALK:
        D_80086364 = D_80086410;
        D_8008635C = D_80086404;
        taken = 1;
        break;
    default:
        D_8008635C = 0;
        D_80086364 = 0;
        D_80086408 = 0;
        D_80086368 = 0;
        break;
    }
    if (D_8007774C != INPUT_MENU && !IS_PAD(pad)) {
        /* none there: the game pauses */
        D_80086404 = BUTTON_START;
        D_80086818 = BUTTON_START;
    }
    if (taken) {
        D_80086310.y = STICK_MIDDLE;
        D_80086310.x = STICK_MIDDLE;
        D_80086310.rightY = STICK_MIDDLE;
        D_80086310.rightX = STICK_MIDDLE;
        D_80086404 &= BUTTON_START | BUTTON_SELECT;
        D_80086818 &= BUTTON_START | BUTTON_SELECT;
        D_80086814 &= BUTTON_START | BUTTON_SELECT;
        D_80086410 &= BUTTON_START | BUTTON_SELECT;
    }
    if (D_80077754 > 0 && D_80077B3E != 0 && func_80060AFC(port) == PAD_STABLE) {
        s32 any = 0;
        s32 k;
        for (k = 0; k < D_80077754; k++) {
            if (D_8008631C[k].size >= 0) {
                D_80086314[k] = D_8008631C[k].size == 0 ? D_8008631C[k].level != 0 : D_8008631C[k].level;
                any += D_80086314[k];
            }
        }
        if (any != 0 && func_80060C9C(port, D_80077758) == 0) {
            D_8008634C++;
        }
        if (--D_8008634C <= 0) {
            func_80010000(0);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_80010BAC);
#else
/* how far the stick is to the left (1), up (2): 4096 all the way, less than 0 to the other side */
s32 func_80010BAC(s32 axis) {
    switch (axis) {
    case 1:
        return 4096 - D_80086310.x * 32;
    case 2:
        return 4096 - D_80086310.y * 32;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_80010BEC);
#else
/* the ways to shake */
typedef struct {
    /* 0x00 */ char* name;
    /* 0x04 */ s32 frames;
    /* 0x08 */ s32 levels[2]; /* of each motor */
    /* 0x10 */ s32 importance;
} Shake; /* size = 0x14 */
SIZE(Shake, 0x14);
#define SHAKES 14
extern Shake D_80077760[SHAKES];
void func_80010BEC(u32 kind) {
    if (D_8007788C == 0 && D_80077890 == 0 && kind < SHAKES && D_80077760[kind].importance >= D_80086350) {
        D_80086350 = D_80077760[kind].importance;
        D_8008634C = D_80077760[kind].frames;
        D_8008631C[0].level = D_80077760[kind].levels[0];
        D_8008631C[1].level = D_80077760[kind].levels[1];
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_80010C80);
#else
/* What is played in a demo: how many frames after the last word (12 bits) something else is pressed, or frames take
 * another time; that follows. */
#define DEMO_FRAMES 0xFFF
#define DEMO_BUTTONS 0x1000
#define DEMO_TIME 0x2000
#define DEMO_ENDS 0x4000
extern u16* D_80086354;               /* the next word */
extern u16 D_80077888;                /* frames since the last */
extern u16 D_80077886, D_80077884;    /* the buttons now, when it plays; when it is made */
extern s32 D_80077880;                /* a frame's vertical blanks */
extern s32 D_8007790C;                /* which demo is next */
/* a demo plays: its buttons and times for the frame */
void func_80010C80(void) {
    u16* p = D_80086354;
    u16 what = *p;
    if ((what & DEMO_ENDS) || D_8008637C[0].buttons != 0xFFFF) {
        /* it is over, or somebody has pressed something */
        D_8007788C = 0;
        D_8008637C[0].buttons = 0xFFFF;
        D_800863C0[0].buttons = 0xFFFF;
        D_800B6ADC = 1;
        D_800B6AD8 = OVER_RESET;
        if (++D_8007790C >= 4) {
            D_8007790C = 0;
        }
        return;
    }
    if (D_80077888 >= (what & DEMO_FRAMES)) {
        D_80086354 = p + 1;
        if (what & DEMO_BUTTONS) {
            D_80077886 = *D_80086354++;
        }
        if (what & DEMO_TIME) {
            D_80077880 = *D_80086354++;
        }
        D_80077888 = 0;
    }
    D_80077888++;
    if (D_80077886 != 0) {
        D_800863C0[0].buttons = D_80077886;
        D_800863C0[0].status = 0;
    } else {
        D_800863C0[0].status = 255;
    }
    D_800B7788 = D_80077880;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_80010DB8);
#else
/* one is made */
void func_80010DB8(void) {
    u16 buttons, status;
    s32 what = 0;
    EnterCriticalSection();
    buttons = D_8008637C[0].buttons;
    status = D_8008637C[0].status;
    ExitCriticalSection();
    if (status != 0) {
        buttons = 0;
    }
    if (D_80077884 != buttons) {
        what = DEMO_BUTTONS;
    }
    if (D_800B7788 != D_80077880) {
        what |= DEMO_TIME;
    }
    if (what != 0) {
        *D_80086354++ = what | D_80077888;
        if (what & DEMO_BUTTONS) {
            *D_80086354++ = buttons;
        }
        if (what & DEMO_TIME) {
            *D_80086354++ = D_800B7788;
        }
        D_80077888 = 0;
    }
    D_80077884 = buttons;
    D_80077880 = D_800B7788;
    D_80077888++;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_80010EBC);
#else
void func_80011050(void);
void srand(s32 seed);
extern u16 D_80086414[]; /* the demo's words */
extern u32 D_80086378, D_80086358; /* (nothing uses them) */
/* the start of a demo, whether it plays or is made: all that is random has to be the same */
void func_80010EBC(void) {
    D_80086354 = D_80086414;
    D_80077888 = 0;
    D_80077886 = 0xFFFF;
    D_80077884 = 0xFFFF;
    D_800863C0[0].buttons = 0xFFFF;
    D_80077880 = -1;
    D_80077894 = 0;
    D_80077898 = 0;
    D_800B778C = 0;
    D_800B7788 = 3;
    func_80011050();
    D_80086378 = 0x80300000;
    srand(0);
    D_8005B678 = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_80010F54);
#else
void func_80010F54(void) {
    D_80077890 = 1;
    D_8007788C = 0;
    func_80010EBC();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/pad", func_80010F84);
#else
/* where the demos start */
typedef struct {
    /* 0x00 */ s16 x, y, z, pad;
    /* 0x08 */ s32 angle;
    /* 0x0C */ s32 level;
    /* 0x10 */ s32 music[2];
    /* 0x18 */ s32 unk18;
} Demo; /* size = 0x1C */
SIZE(Demo, 0x1C);
extern Demo D_8007789C[4];
void func_8001337C(s32 music);
void func_80013408(s32 music);
extern s32 D_8009AE90;
void func_80010F84(void) {
    D_8007788C = 1;
    D_80077890 = 0;
    func_80010EBC();
    func_8001337C(D_8007789C[D_8007790C].music[0]);
    func_80013408(D_8007789C[D_8007790C].music[1]);
    D_800863C0[0].status = 0;
    D_80086358 = 0x80300000;
    D_800863C0[0].id = PAD_BUTTONS;
    D_8009AE90 = D_8007789C[D_8007790C].unk18;
}
#endif
