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
INCLUDE_ASM("asm/us/nonmatchings/main", main);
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

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_800237BC);
#else
#define LEVELS 11
extern struct {
    char *file, *name;
} D_800792A4[LEVELS];
extern s32 D_800B6ADC, D_800B6AD8; /* the game is over (to the title), and how the level is: */
#define OVER_NO 0
#define OVER_PLAYS 2
#define OVER_WON 3
#define OVER_LOADED 4 /* a saved game is to be played */
#define OVER_RESET 5
extern s32 D_800B6AE8;                              /* so many frames without buttons */
extern s32 D_80077918;                              /* when the last frame was shown */
extern s16 D_8008897C;                              /* the picture gets brighter (1) or darker (-1) */
extern s16 D_80088A10, D_80088A0C;                  /* the frames since a fade was over (to 3); 0: black, 32: as it is */
extern s32 D_800792A0;                              /* (nothing reads it) */
extern s32 D_800B88C0;                              /* how often a level was started again */
/* what all parts of the game are told (func_800308C8) */
#define TELL_READY 3 /* they are all there */
#define TELL_LEVEL 5 /* a level begins */
#define TELL_LEVEL_ENDS 6
#define TELL_AGAIN 7
#define TELL_SAVE 10
#define TELL_LOAD 11
#define TELL_FRAME 13
#define TELL_NEW_GAME 23
#define TELL_LOADED 24
void func_800308C8(void* part, s32 what); /* (NULL: all of them) */
void func_8001CE14(char* name);           /* loads a menu's pictures */
void func_80030BB0(void);                 /* the title's menu -> the level, or a saved game */
s32 func_80030BFC(void);                  /* one is dead: 0: a saved game is loaded, 1: again, 2: to the title */
void func_80030C24(void);                 /* "Load Game failed" */
void func_80030C84(void);                 /* the credits */
void func_80015F5C(s32 movie);
void func_800162D8(s32 level);            /* the movie before it */
void func_80011050(void);
void func_8001185C(s32 bars);
void func_8004C55C(s32 a);
s32 func_8001F1F4(void);                  /* what the saved game has of the level; 0: well done */
s32 func_80061934(s32 how);               /* DrawSync */
s32 VSync(s32 mode);
void func_80014678(void);                 /* the music ends */
void func_80023B30(void);
void func_80023C7C(char* name);
extern char D_8007FB78[]; /* "FRONT" */
static void darken(void) {
    D_8008897C = -1;
    D_80088A10 = 0;
    D_80088A0C = 32;
    do {
        func_80023B30();
    } while (D_8008897C != 0);
}
/* the game: the title, then level after level */
void func_800237BC(void) {
    D_800B6AD8 = OVER_NO;
    for (;;) {
        D_800B6ADC = 0;
        func_8001CE14(D_8007FB78);
        D_800B6AD4 = 0;
        func_80030BB0();
        func_800308C8(NULL, TELL_NEW_GAME);
        do {
            if (D_800B6AD8 != OVER_LOADED) {
                func_800162D8(D_800B6AD4);
            }
            func_80011050();
            func_80023C7C(D_800792A4[D_800B6AD4].file);
            func_800308C8(NULL, TELL_LEVEL);
            D_80077918 = 0;
            func_8001164C(320, 240, 1, 1);
            D_800B6AE8 = 3;
            if (D_800B6AD8 == OVER_LOADED) {
                if (func_8001F1F4() != 0) {
                    func_800308C8(NULL, TELL_LEVEL_ENDS);
                    func_80030C24();
                    D_800B6AD8 = OVER_NO;
                    break;
                }
                func_800308C8(NULL, TELL_LOADED);
            }
            D_8008897C = 1;
            D_80088A10 = 0;
            D_80088A0C = 0;
            D_800B6AD8 = OVER_PLAYS;
            VSync(0);
            while (D_800B6AD8 == OVER_PLAYS) {
                func_80023B30();
                if (D_800B6AE8 != 0) {
                    D_800B6AE8--;
                }
            }
            func_80061934(0);
            func_8001185C(0);
            func_8004C55C(0);
            if (D_800B6AD8 == OVER_WON) {
                darken();
                func_800308C8(NULL, TELL_LEVEL_ENDS);
                D_800B6AD4++;
            } else if (D_800B6AD8 == OVER_LOADED) {
                func_800308C8(NULL, TELL_LEVEL_ENDS);
            } else {
                s32 darkens = 1;
                s32 answer = 2;
                if (D_800B6ADC == 0) {
                    answer = func_80030BFC();
                    if (answer == 0) {
                        darkens = 0;
                    }
                } else if (D_800B6ADC == 2) { /* (from a level's menu) */
                    darkens = 0;
                }
                if (darkens) {
                    darken();
                }
                switch (answer) {
                case 0:
                    func_80014678();
                    func_800308C8(NULL, TELL_LEVEL_ENDS);
                    D_800B6AD8 = OVER_LOADED;
                    break;
                case 1:
                    func_80014678();
                    func_800308C8(NULL, TELL_LEVEL_ENDS);
                    func_800308C8(NULL, TELL_AGAIN);
                    D_800792A0 = 1;
                    D_800B88C0++;
                    break;
                case 2:
                    func_800308C8(NULL, TELL_LEVEL_ENDS);
                    D_800792A0 = 1;
                    D_800B6ADC = 1;
                    func_80014678();
                    break;
                }
            }
            if (D_800B6ADC == 0 && D_800B6AD4 >= LEVELS) {
                func_80015F5C(10);
                func_80030C84();
                break;
            }
        } while (D_800B6ADC == 0);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_80023B30);
#else
extern s32 D_80086818; /* the buttons that are down */
extern s32 D_8008640C; /* those that do not count until they are let go */
#define BUTTON_SELECT 0x100
#define BUTTON_START 0x800
extern void *D_800B6F8C, *D_800B6F84;
s32 func_80030C64(void); /* a level's menu: 0: to the title, 1: a saved game is loaded, 2: go on */
void func_800110F8(void);
void func_800102A4(void);
void func_80023DE0(void);
void func_800136C8(void);
void func_800305F8(void);
void func_80028EE0(void);
void func_80028C74(void);
void func_8002CB74(void);
void func_80030E60(void);
void func_80054B78(void* a, void* b);
void func_80030974(void* part, s32 what, s32 time); /* func_800308C8, with a number */
void func_8002EFE8(void);
void func_80011614(void);
/* a frame of a level; START: its menu */
void func_80023B30(void) {
    if (D_800B6AE8 == 0 && D_800B6AD8 == OVER_PLAYS && (D_80086818 & (BUTTON_START | BUTTON_SELECT)) == BUTTON_START) {
        s32 answer;
        D_8008640C = 0xFFFF;
        answer = func_80030C64();
        if (answer == 1) {
            D_800B6AD8 = OVER_LOADED;
            return;
        }
        if (answer == 0) {
            D_800B6ADC = 2;
            D_800B6AD8 = OVER_RESET;
            return;
        }
        D_8008640C = 0xFFFF;
    }
    func_800110F8();
    func_800102A4();
    func_80023DE0();
    func_800136C8();
    func_800305F8();
    if (D_800B6AE8 == 0) {
        func_80028EE0();
    }
    func_80028C74();
    func_8002CB74();
    func_80030E60();
    func_80054B78(D_800B6F8C, D_800B6F84);
    func_80030974(NULL, TELL_FRAME, D_800B7780);
    func_8002EFE8();
    func_80011614();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_80023C7C);
#else
void func_8001DF38(void);
void func_800129F4(char* name);
void func_8001E208(void);
/* a level is loaded, with a bar that shows how far it is */
void func_80023C7C(char* name) {
    func_8001DF38();
    func_800129F4(name);
    func_8001E208();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_80023CB0);
#else
typedef s32 PartFunction(s32 what, s32 a, s32 b);
PartFunction func_80030CA4, func_8002D9D8, func_80042848, func_80030E80, func_8004E5C4, func_8004E9D4, func_8002401C;
PartFunction func_80029E64, func_8004C168, func_8004D4C4, func_800504DC, func_8002CA5C, func_80028898;
void func_8003067C(void);
void func_800306A0(void* function, char* name);
extern char D_8007FB80[]; /* "Taskman" */
extern char D_8007FB88[]; /* "Bapsound" */
extern char D_8007FB94[]; /* "Player" */
extern char D_8007FB9C[]; /* "Enemy" */
extern char D_8007FBA4[]; /* "Skills" */
extern char D_8007FBAC[]; /* "Emitter" */
extern char D_8007FBB4[]; /* "Shot" */
extern char D_8007FBBC[]; /* "Bapobj" */
extern char D_8007FBC4[]; /* "Dialog" */
extern char D_8007FBCC[]; /* "Player Status" */
extern char D_8007FBDC[]; /* "Bappush" */
extern char D_8007FBE4[]; /* "Bapworld" */
extern char D_8007FBF0[]; /* "Bapview" */
/* The game's parts: a function each, that is told what happens (TELL_). */
void func_80023CB0(void) {
    func_8003067C();
    func_800306A0(FN(80030CA4), D_8007FB80);
    func_800306A0(FN(8002D9D8), D_8007FB88);
    func_800306A0(FN(80042848), D_8007FB94);
    func_800306A0(FN(80030E80), D_8007FB9C);
    func_800306A0(FN(8004E5C4), D_8007FBA4);
    func_800306A0(FN(8004E9D4), D_8007FBAC);
    func_800306A0(FN(8002401C), D_8007FBB4);
    func_800306A0(FN(80029E64), D_8007FBBC);
    func_800306A0(FN(8004C168), D_8007FBC4);
    func_800306A0(FN(8004D4C4), D_8007FBCC);
    func_800306A0(FN(800504DC), D_8007FBDC);
    func_800306A0(FN(8002CA5C), D_8007FBE4);
    func_800306A0(FN(80028898), D_8007FBF0);
    func_800308C8(NULL, TELL_READY);
}
#endif

void func_80023DE0(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_80023DE8);
#else
/* Shots: bolts, missiles, grenades, what the Force pushes. They fly along a line, or a curve, from where they were
 * fired or last bounced; each has a Body, as what lives has. */
struct Shot;
typedef struct {
    /* 0x00 */ u32 flags;
    /* 0x04 */ char* model;
    /* 0x08 */ s32 unk8[3];
    /* 0x14 */ s32 speed;
    /* 0x18 */ s32 unk18[8];
    /* 0x38 */ s32 actsAfter; /* (SHOT_ACTS) */
    /* 0x3C */ s32 (*act)(struct Shot* s, s32 what); /* ACT_ */
    /* 0x40 */ u16 radius, unk42;
    /* 0x44 */ s32 unk44;
} ShotKind; /* size = 0x48 */
SIZE(ShotKind, 0x48);
#define ACT_TIME 1
#define ACT_BOUNCE 4
#define ACT_END 7
#define ACT_FRAME 9
typedef struct {
    /* 0x00 */ s32 unk0[6];
    /* 0x18 */ s16 lastX, lastY, lastZ, unk1E;
    /* 0x20 */ s16 x, y, z, unk26;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 side; /* 1 or 2; the other one when it was thrown back */
    /* 0x30 */ s32 unk30[9];
    /* 0x54 */ SVec push; /* the direction, of what the Force throws */
    /* 0x5C */ s32 unk5C[2];
    /* 0x64 */ struct Shot* shot;
} ShotBody;
AT(ShotBody, push, 0x54);
AT(ShotBody, shot, 0x64);
typedef struct Shot {
    /* 0x00 */ struct Shot* next;
    /* 0x04 */ ShotBody* body;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 flags; /* SHOT_ */
    /* 0x10 */ Matrix matrix;
    /* 0x30 */ SVec from; /* there it was at time 0, */
    /* 0x38 */ SVec at;
    /* 0x40 */ SVec speed; /* and so fast */
    /* 0x48 */ u16 time;
    /* 0x4A */ u16 age, lives; /* (4096: a second) */
    /* 0x4E */ u16 unk4E;
    /* 0x50 */ u8 kind, unk51;
    /* 0x52 */ u8 bounces, unk53;
    /* 0x54 */ s32 unk54; /* (larger kinds have more from here on) */
} Shot;
AT(Shot, speed, 0x40);
AT(Shot, kind, 0x50);
#define SHOT_FALLS 1
#define SHOT_4 4             /* it has hit the level */
#define SHOT_GLOWS 8
#define SHOT_ACTS 0x8000     /* ACT_TIME, from kind->actsAfter on */
#define SHOT_GLOWS_2 0x20000 /* in another color */
#define SHOT_STAYS 0x400000  /* it goes on after it has hit something */
#define SHOT_NO_WALLS 0x4000000
#define SHOT_PUSHED 0x10000000 /* by the Force */
#define SHOT_HELD 0x20000000 /* is not over in this frame, however old it is */
#define SHOT_GONE 0x40000000
#define SHOT_HIT_35 0x80000000 /* (only once) */
extern ShotKind D_80079354[];
extern s32 D_800B6B94; /* the frame's time */
s32 func_8006031C(s32 x, s32 y, s32 z, void* to); /* the same direction, 4096 long; how long it was */
void func_800849AC(SVec* direction, Matrix* to);
/* it bounces at a place of the level, where that is turned to `normal` */
s32 func_80023DE8(SVec* normal, Shot* s, SVec* at) {
    SVec d;
    s32 speed = func_8006031C(s->speed.x, s->speed.y, s->speed.z, &d);
    s32 dot;
    d.x = at->x - s->at.x;
    d.y = at->y - s->at.y;
    d.z = at->z - s->at.z;
    func_8006031C(d.x, d.y, d.z, &d);
    dot = (d.x * normal->x + d.y * normal->y + d.z * normal->z) >> 11; /* (twice) */
    d.x -= normal->x * dot >> 12;
    d.y -= normal->y * dot >> 12;
    d.z -= normal->z * dot >> 12;
    func_800849AC(&d, &s->matrix);
    s->speed.x = d.x * speed >> 12;
    s->speed.y = d.y * speed >> 12;
    s->speed.z = d.z * speed >> 12;
    s->at.x = at->x;
    s->at.y = at->y;
    s->at.z = at->z;
    s->from.x = at->x;
    s->from.y = at->y;
    s->from.z = at->z;
    s->bounces++;
    s->time = D_800B6B94;
    if (D_80079354[s->kind].act == NULL) {
        return 0;
    }
    return D_80079354[s->kind].act(s, ACT_BOUNCE);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_8002401C);
#else
extern Shot* D_800B6DDC; /* all of them */
extern void* D_800B6AF0; /* what they are to func_80030D04 */
extern s32 D_800BBCC0;   /* (func_80024D1C) */
void* func_80030D04(void* function);
s32 func_80028314(s32 a); /* packs them for a saved game, */
s32 func_8002846C(s32 a); /* and takes them from there */
void func_8002155C(s32 time);
s32 func_800241D0(void);
s32 func_80024734(void);
void func_80024850(Shot* s);
/* the part "Shot" */
s32 func_8002401C(s32 what, s32 a, s32 time) {
    D_800B6B94 = time;
    switch (what) {
    case 1:
        D_800B6AF0 = func_80030D04(FN(800241D0));
        return 0;
    case TELL_FRAME:
        func_80024734();
        func_8002155C(time);
        return 0;
    case TELL_SAVE:
        return func_80028314(a);
    case TELL_LOAD:
        return func_8002846C(a);
    case TELL_LEVEL:
    case TELL_LEVEL_ENDS:
        while (D_800B6DDC != NULL) {
            func_80024850(D_800B6DDC);
        }
        D_800BBCC0 = 0;
        return 0;
    }
    return 2;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_80024108);
#else
/* kinds, by their models (shotmiss, shottank, pwrthrm1, forcepsh, pwrgball; evilforc, shotspin) */
enum {
    SHOT_MISSILE = 8,
    SHOT_TANK,
    SHOT_THERMAL,
    SHOT_FORCE,
    SHOT_BALL,
    SHOT_EVIL_FORCE = 18,
    SHOT_SPIN,
    SHOT_MISSILE_2 = 23
};
/* how much faster it gets in a second */
void func_80024108(Shot* s, SVec* v) {
    if (s->flags & SHOT_FALLS) {
        v->x = 0;
        v->y = 0;
        v->z = -1088;
    } else if (s->kind == SHOT_MISSILE || s->kind == SHOT_MISSILE_2) {
        if (s->flags & SHOT_ACTS) {
            v->x = -s->speed.x * 2;
            v->y = -s->speed.y * 2;
            v->z = -s->speed.z * 2;
        } else {
            v->x = s->speed.x * 2;
            v->y = s->speed.y * 2;
            v->z = s->speed.z * 2;
        }
    } else {
        v->z = 0;
        v->y = 0;
        v->x = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_800241D0);
#else
/* one of the up to three kinds of things that hit others (func_80030D04) */
typedef struct {
    /* 0x0 */ void* move; /* each frame, */
    /* 0x4 */ void* hit;  /* and when one of them has hit something */
    /* 0x8 */ s32 hits;
} Movers; /* size = 0xC */
extern Movers* D_800B7790; /* the one whose turn it is */
extern SVec D_800B6B8C;    /* where a shot gets to, */
extern SVec D_800B6B7C;    /* and what it hits there: where that is turned to, */
extern SVec D_800B6B84;    /* and the place */
s32 func_80057418(SVec* from, SVec* to, s32 c, s32 d, s32 e, s32 f, s32 g); /* does it hit the level? */
s32 func_80028050(Shot* s, s32 what, void* whom); /* it has hit somebody (1), the level (2); 1: it is over */
void func_80028238(s32 color, SVec* at); /* light */
s32 func_80024918(void);
#define IN_RANGE(V) ((V) >= -0x8000 && (V) <= 0x7FFF)
/* they fly */
s32 func_800241D0(void) {
    Shot *s, *next;
    SVec more;
    if (!D_800B7790->hits) {
        D_800B7790->hit = FN(80024918);
        D_800B7790->hits = 1;
    }
    for (s = D_800B6DDC; s != NULL; s = next) {
        s32 again;
        next = s->next;
        if (!(s->flags & SHOT_GONE)) {
            if ((s->flags & (SHOT_STAYS | SHOT_4)) == (SHOT_STAYS | SHOT_4)) {
                s->time += D_800B6B94 >> 2;
                s->age += D_800B6B94 >> 2;
                s->unk54 = s->unk54 >= 9 ? s->unk54 - 0x100 : 8;
            } else {
                s->time += D_800B6B94;
                s->age += D_800B6B94;
            }
        }
        if ((s->flags & SHOT_GONE) || (!(s->flags & SHOT_HELD) && s->age >= s->lives)) {
            func_80024850(s);
            continue;
        }
        func_80024108(s, &more);
        do {
            s32 t = s->time;
            s32 tt = t * t >> 12;
            s32 moves;
            again = 0;
            if (s->speed.x != 0 || s->speed.y != 0 || s->speed.z != 0) {
                s32 x = s->from.x + (s->speed.x * t >> 12) + (more.x * tt >> 13);
                s32 y = s->from.y + (s->speed.y * t >> 12) + (more.y * tt >> 13);
                s32 z = s->from.z + (s->speed.z * t >> 12) + (more.z * tt >> 13);
                if (!IN_RANGE(x) || !IN_RANGE(y) || !IN_RANGE(z)) {
                    func_80024850(s); /* (and it is still used below) */
                    break;
                }
                D_800B6B8C.x = x;
                D_800B6B8C.y = y;
                D_800B6B8C.z = z;
            } else {
                D_800B6B8C.x = s->at.x;
                D_800B6B8C.y = s->at.y;
                D_800B6B8C.z = s->at.z;
            }
            moves = D_800B6B8C.x != s->at.x || D_800B6B8C.y != s->at.y || D_800B6B8C.z != s->at.z;
            if (!(s->flags & SHOT_NO_WALLS) && moves) {
                s32 r;
                again = func_80057418(&s->at, &D_800B6B8C, 0, 0, 0, 3, 1);
                if (!again) {
                    break;
                }
                s->flags |= SHOT_4;
                D_800B6B7C.x = ((SVec*)SCRATCH(0x130))->x;
                D_800B6B7C.y = ((SVec*)SCRATCH(0x130))->y;
                D_800B6B7C.z = ((SVec*)SCRATCH(0x130))->z;
                D_800B6B84.x = ((SVec*)SCRATCH(0x138))->x;
                D_800B6B84.y = ((SVec*)SCRATCH(0x138))->y;
                D_800B6B84.z = ((SVec*)SCRATCH(0x138))->z;
                r = func_80028050(s, 2, NULL);
                if (r == 1) {
                    if (!(s->flags & SHOT_STAYS)) {
                        func_80024850(s);
                        s = NULL;
                        again = 0;
                    }
                } else {
                    D_800B6B8C.x = D_800B6B84.x;
                    D_800B6B8C.y = D_800B6B84.y;
                    D_800B6B8C.z = D_800B6B84.z;
                    s->at.x = D_800B6B8C.x;
                    s->at.y = D_800B6B8C.y;
                    s->at.z = D_800B6B8C.z;
                    if (r != 0) {
                        again = 0;
                    }
                }
            }
        } while (again);
        if (s == NULL) {
            continue;
        }
        s->at.x = D_800B6B8C.x;
        s->at.y = D_800B6B8C.y;
        s->at.z = D_800B6B8C.z;
        s->body->lastX = s->body->x;
        s->body->lastY = s->body->y;
        s->body->lastZ = s->body->z;
        s->body->x = s->at.x;
        s->body->y = s->at.y;
        s->body->z = s->at.z;
        if (s->flags & SHOT_GLOWS) {
            func_80028238(4, &s->at);
        } else if (s->flags & SHOT_GLOWS_2) {
            func_80028238(7, &s->at);
        }
        if (s->flags & SHOT_ACTS) {
            ShotKind* kind = &D_80079354[s->kind];
            if (s->time >= kind->actsAfter && kind->act != NULL) {
                kind->act(s, ACT_TIME);
            }
        }
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_80024734);
#else
/* what they do each frame besides (not when the game stands still) */
s32 func_80024734(void) {
    Shot* s;
    for (s = D_800B6DDC; s != NULL; s = s->next) {
        if (D_80079354[s->kind].act != NULL) {
            D_80079354[s->kind].act(s, ACT_FRAME);
        }
        s->flags &= ~SHOT_HELD;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_800247D0);
#else
/* a new one, all zeros */
Shot* func_800247D0(s32 kind) {
    s32 size = 0x54;
    Shot* s;
    switch (kind) {
    case SHOT_SPIN:
        size = 0x98;
        break;
    case SHOT_MISSILE:
    case SHOT_TANK:
    case SHOT_MISSILE_2:
        size = 0x5C;
        break;
    case SHOT_FORCE:
    case SHOT_BALL:
    case SHOT_EVIL_FORCE:
        size = 0x58;
        break;
    }
    s = func_80011CB4(size);
    if (s != NULL) {
        s->next = D_800B6DDC;
        D_800B6DDC = s;
    }
    return s;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_80024850);
#else
extern void* D_8007A094;
void func_8004E53C(void* list, ShotBody* body); /* a body goes */
/* one goes */
void func_80024850(Shot* s) {
    Shot *p, *last;
    if (D_80079354[s->kind].act != NULL) {
        D_80079354[s->kind].act(s, ACT_END);
    }
    last = NULL;
    for (p = D_800B6DDC; p != NULL; p = p->next) {
        if (p == s) {
            if (last != NULL) {
                last->next = p->next;
            } else {
                D_800B6DDC = p->next;
            }
            if (s->body != NULL) {
                func_8004E53C(D_8007A094, s->body);
            }
            func_80011DC4(s);
            break;
        }
        last = p;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/main", func_80024918);
#else
/* what has hit what */
typedef struct {
    /* 0x0 */ void* by;
    /* 0x4 */ ShotBody* who;
    /* 0x8 */ s32 how;
    /* 0xC */ s32 byPart; /* by a part of a skeleton: `how` is which */
} Hit;
extern Hit D_800B77C4;
extern s32 D_800B6B74; /* it was the player */
void* func_80042E0C(void); /* the player */
void func_8002A814(ShotBody* body, void* by);
void func_8004EB80(s32 unused, s32 x, s32 y, s32 z, s32 what); /* sparks */
s32 func_800230B0(s32 kind, SVec* at, u32 to, u32 from, s32 size, s32 sizeEnd, s32 angle, s32 angleEnd, SVec* v,
                  SVec* a, SVec* b);
s32 SquareRoot0(s32 n);
#define PART_SABER 28
#define HOW_FORCE 34
#define HOW_35 35
/* a shot was hit: by somebody it has reached, by a lightsaber, by the Force */
s32 func_80024918(void) {
    ShotBody* by;
    Shot* s;
    SVec d;
    if (D_800B77C4.who == NULL) {
        return 1;
    }
    by = D_800B77C4.by;
    D_800B6B74 = by == func_80042E0C();
    s = D_800B77C4.who->shot;
    if (s == NULL) {
        return 1;
    }
    if (D_800B77C4.byPart && D_800B77C4.how == PART_SABER) {
        if (s->flags & SHOT_STAYS) {
            return 1;
        }
        if (s->kind == SHOT_MISSILE || s->kind == SHOT_MISSILE_2) {
            s->flags |= SHOT_GONE;
            return 1;
        }
        if (s->kind == SHOT_TANK) {
            return 1;
        }
        /* back, more or less where it came from, and now against the other side */
        s->speed.x = -s->speed.x;
        s->speed.y = -s->speed.y;
        s->speed.z = -s->speed.z;
        s->speed.x += ((rand() & 255) - 127) * 2;
        s->speed.y += ((rand() & 255) - 127) * 2;
        func_8006031C(s->speed.x, s->speed.y, s->speed.z, &d);
        func_800849AC(&d, &s->matrix);
        s->speed.x = d.x * D_80079354[s->kind].speed >> 12;
        s->speed.y = d.y * D_80079354[s->kind].speed >> 12;
        s->speed.z = d.z * D_80079354[s->kind].speed >> 12;
        s->body->side = s->body->side == 1 ? 2 : 1;
        func_8002A814(s->body, NULL);
        s->from.x = s->at.x;
        s->from.y = s->at.y;
        s->from.z = s->at.z;
        s->time = 0;
        func_8004EB80(0, s->at.x, s->at.y, s->at.z, 1);
        func_800230B0(5, &s->at, 0x1F1F1F, 0x9F9F9F, 16, 4, 0, 0x800, NULL, NULL, NULL);
        return 1;
    }
    if (D_800B77C4.how == HOW_FORCE) {
        s32 speed;
        if (s->kind != SHOT_THERMAL || (s->flags & SHOT_PUSHED)) {
            return 1;
        }
        d = by->push;
        speed = SquareRoot0(s->speed.x * s->speed.x + s->speed.y * s->speed.y + s->speed.z * s->speed.z);
        s->speed.x = d.x * speed >> 12;
        s->speed.y = d.y * speed >> 12;
        s->speed.z = d.z * speed >> 12;
        s->from.x = s->at.x;
        s->from.y = s->at.y;
        s->from.z = s->at.z;
        s->time = 0;
        s->flags |= SHOT_PUSHED;
        return 1;
    }
    if (D_800B77C4.how == HOW_35) {
        if (s->flags < 0) {
            return 1;
        }
        s->flags |= SHOT_HIT_35;
    }
    if (!(s->flags & SHOT_STAYS) && func_80028050(s, 1, by) != 0) {
        s->flags |= SHOT_GONE;
    }
    return 1;
}
#endif
