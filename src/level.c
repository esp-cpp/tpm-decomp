#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "actor.h"
#include "draw.h"
#include "task.h"
#include "gte.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E5C4);
#else
/* What was counted since the game began, and how hard it is: the part "Skills" */
#define LEVELS 11
typedef struct {
    /* 0x00 */ s32 unk0[8];
    /* 0x20 */ s32 again;       /* so often a level was started again, */
    /* 0x24 */ s32 deaths;      /* the player died, */
    /* 0x28 */ s32 loads;       /* a saved game was loaded, */
    /* 0x2C */ s32 saves;       /* and one saved */
    /* 0x30 */ s32 times[LEVELS];  /* each level's time, in seconds, */
    /* 0x5C */ s32 skills[LEVELS]; /* and how hard it was at its end */
    /* 0x88 */ s32 unk88[4];
    /* 0x98 */ s32 skill;       /* how hard it is now: 0 to 9 */
    /* 0x9C */ s32 unk9C[2];
    /* 0xA4 */ s32 time;        /* the level that is played: its time, */
    /* 0xA8 */ s32 level;       /* and number */
    /* 0xAC */ s32 unkAC;
} Skills; /* size = 0xB0 */
SIZE(Skills, 0xB0);
#define SKILL_MIDDLE 4
#define SKILL_MOST 9
extern Skills D_800B88A0;
extern s32 D_800B8898; /* how often it got easier in this level, */
extern s32 D_800B889C; /* because of this (nothing counts it: always 0) */
extern s32 D_800B6AE0; /* (nothing sets it) */
void func_8004E67C(void);
s32 func_8004E6C8(Task* task);
s32 func_8004E6F4(s32 version);
void func_8004E7F0(void);
void func_8004E7F8(void);
void func_8004E8B4(void);
s32 func_8004E5C4(s32 message, s32 a, s32 b) {
    s32 answer = TASK_IGNORES;
    switch (message) {
    case MSG_BOOT:
    case MSG_NEW_GAME:
        func_8004E67C();
        answer = TASK_DONE;
        break;
    case MSG_QUIT:
        answer = TASK_DONE;
        break;
    case MSG_LEVEL_END:
        func_8004E8B4();
        answer = TASK_DONE;
        break;
    case MSG_SAVE:
        answer = func_8004E6C8((Task*)a);
        break;
    case MSG_LOAD:
        answer = func_8004E6F4(a);
        break;
    case MSG_DRAW:
        answer = TASK_DONE;
        if (D_800B6AE0 != 0) {
            func_8004E7F0();
        }
        break;
    case MSG_FRAME:
        func_8004E7F8();
        answer = TASK_DONE;
        break;
    }
    return answer;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E67C);
#else
void func_8004E67C(void) {
    func_8008470C(&D_800B88A0, 0, sizeof(D_800B88A0));
    D_800B88A0.skill = SKILL_MIDDLE;
    D_800B8898 = 0;
    D_800B889C = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E6C8);
#else
#define SKILLS_VERSION 1
s32 func_80051E2C(Task* task, void* data, s32 size, s32 version); /* a part's data into the saved game; 1: no room */
s32 func_80051E84(void* to, s32 size);                            /* and from there: how much there was */
s32 func_8004E6C8(Task* task) {
    return func_80051E2C(task, &D_800B88A0, sizeof(D_800B88A0), SKILLS_VERSION) != 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E6F4);
#else
s32 func_8004E6F4(s32 version) {
    if (version != SKILLS_VERSION) {
        return TASK_FAILED;
    }
    return func_80051E84(&D_800B88A0, sizeof(D_800B88A0)) == 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E728);
#else
/* easier */
void func_8004E728(void) {
    if (D_800B88A0.skill > 0) {
        D_800B88A0.skill--;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E74C);
#else
/* harder */
void func_8004E74C(void) {
    if (D_800B88A0.skill < SKILL_MOST) {
        D_800B88A0.skill++;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E774);
#else
/* the rating at the game's end: how hard it was, less for many saved games loaded */
s32 func_8004E774(void) {
    s32 loads = D_800B88A0.loads;
    s32 rating = D_800B88A0.skill;
    s32 less;
    if (loads > 100) {
        less = 5;
    } else if (loads > 80) {
        less = 4;
    } else if (loads > 40) {
        less = 3;
    } else if (loads > 15) {
        less = 2;
    } else {
        less = loads > 5;
    }
    rating -= less;
    if (rating < 0) {
        rating = 0;
    }
    return rating;
}
#endif

void func_8004E7F0(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E7F8);
#else
Body* func_80042E0C(void); /* the player; NULL: he is not there */
void func_8004E7F8(void) {
    s32 level;
    D_800B88A0.time = D_8009A9A0->time >> 12;
    if (func_80042E0C() == NULL) {
        return;
    }
    level = D_800B6AD4;
    if (level < 0) {
        return;
    }
    D_800B88A0.level = level;
    if ((D_800B889C >= 3 && D_800B8898 <= 0) || (D_800B889C >= 7 && D_800B8898 < 2)) {
        func_8004E728();
        D_800B8898++;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E8B4);
#else
extern s32 D_800B6AD8; /* how the level is: */
#define OVER_WON 3
/* a level is over: if it was won without many deaths, the next one is harder */
void func_8004E8B4(void) {
    if (D_800B6AD8 != OVER_WON) {
        return;
    }
    D_800B88A0.times[D_800B88A0.level] = D_800B88A0.time;
    D_800B88A0.skills[D_800B88A0.level] = D_800B88A0.skill;
    if ((D_800B88A0.deaths < 3 && D_800B88A0.skill < SKILL_MIDDLE) || D_800B88A0.deaths == 0) {
        func_8004E74C();
    }
    D_800B8898 = 0;
    D_800B889C = 0;
    D_800B88A0.time = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E968);
#else
void func_8004E968(PacketList* list) {
    if (list->first != NULL && (u32)list->depth < 1024) {
        *list->last |= D_80088A14[list->depth];
        D_80088A14[list->depth] = TAG(0, list->first);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E9D4);
#else
extern Matrix D_800B7740; /* the camera's */
void func_8002EFC0(void);
void func_80020768(void);
void func_8001FA84(void);
void func_8001FF90(void);
void func_800221B4(void);
void func_80021378(void);
void func_800206EC(void);
void func_8001FF0C(void);
void func_8002331C(s32 time); /* pictures that fly, */
void func_800219AC(void);     /* lightning, */
void func_80022280(void);     /* rings, */
void func_80020B40(void);     /* particles, */
void* func_8001FAB0(void* packets, Matrix* camera, PacketList** lists, s32* count); /* sparks, */
void* func_80020350(s32 time, void* packets, Matrix* camera, PacketList** lists, s32* count); /* and explosions */
s32 func_8004F280(Task* task);
s32 func_8004F35C(s32 version);
void func_8004F428(void);
/* the part "Emitter": the effects, and the level's triggers */
s32 func_8004E9D4(s32 message, s32 a, s32 b) {
    s32 answer = TASK_IGNORES;
    PacketList* lists;
    s32 count;
    switch (message) {
    case MSG_LEVEL:
        func_8002EFC0();
        func_80020768();
        func_8001FA84();
        func_8001FF90();
        func_800221B4();
        func_80021378();
    case MSG_INIT:
        answer = TASK_DONE;
        break;
    case MSG_SAVE:
        answer = func_8004F280((Task*)a);
        break;
    case MSG_LOAD:
        answer = func_8004F35C(a);
        break;
    case MSG_DRAW:
        func_8004F428();
        func_8002331C(b);
        func_800219AC();
        func_80022280();
        func_80020B40();
        D_80088A08 = func_8001FAB0(D_80088A08, &D_800B7740, &lists, &count);
        while (--count >= 0) {
            func_8004E968(&lists[count]);
        }
        D_80088A08 = func_80020350(b, D_80088A08, &D_800B7740, &lists, &count);
        while (--count >= 0) {
            func_8004E968(&lists[count]);
        }
        break;
    case MSG_LEVEL_END:
        func_800206EC();
        func_8001FF0C();
        break;
    }
    return answer;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004EB80);
#else
struct ParticleKind;
SVec* func_80021188(SVec* at, SVec* v, struct ParticleKind* kind, s32 how); /* particles: */
#define SOURCE_GOES_WITH 0
#define SOURCE_ONCE 1
void func_800201C4(SVec* at, s32 size, s32 speed, s32 delay, s32 kind); /* an explosion */
void* func_8001FD00(s32 lists, SVec* at, s32 gravity, s32 narrow, s32 aging, s32 blend, s32 streak, u32 color,
                    u32 streakColor, s32 drag);                         /* sparks */
s32 func_800230B0(s32 kind, SVec* at, u32 to, u32 from, s32 size, s32 sizeEnd, s32 angle, s32 angleEnd, SVec* v, SVec* a,
                  void* step);                                          /* a picture that flies */
void func_800221F4(SVec* at, s32 life, u32 color);                      /* a ring that grows */
extern struct ParticleKind D_800789B4, D_80078A0C, D_80078B6C, D_80078BC4, D_80078C1C, D_80078C74, D_80078CCC;
extern struct ParticleKind D_80078D24, D_80078DD4, D_80078E2C, D_80078E84, D_80078EDC, D_80078F34, D_80078F8C;
/* what is seen where something was hit */
void func_8004EB80(s32 unused, s32 x, s32 y, s32 z, s32 what) {
    SVec at;
    at.x = x;
    at.y = y;
    at.z = z;
    switch (what) {
    case 0:
        func_8001FD00(2, &at, 32, 3, 255, 1, 1, 0x8FCFCF, 0xEF8F8F, 2000);
        break;
    case 1:
        func_8001FD00(1, &at, 32, 3, 192, 1, 1, 0x0060FF, 0xC08000, 2000);
        break;
    case 5:
        func_80021188(&at, NULL, &D_80078E84, SOURCE_ONCE);
        break;
    case 8:
        func_800201C4(&at, 128, 2800, 0, 1);
        break;
    case 11:
        func_800201C4(&at, 192, 3200, 0, 0);
        break;
    case 13:
        func_800201C4(&at, 12, 5000, 0, 0);
        break;
    case 14:
        func_80021188(&at, NULL, &D_80078B6C, SOURCE_ONCE);
        break;
    case 15:
        func_80021188(&at, NULL, &D_80078BC4, SOURCE_ONCE);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004ECE8);
#else
s32 func_8004ECE8(s32 unused, SVec* at, s32 what) {
    func_8004EB80(unused, at->x, at->y, at->z, what);
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004ED1C);
#else
void func_8002E49C(s32 what, s32 value);
extern SVec D_80079298;
/* what is seen at a place of the level's, or of somebody's (that has x, y, z and flags) */
void func_8004ED1C(SVec* at, u32 what) {
    SVec* near = SCRATCH(0);
    switch (what) {
    case 0:
    case 24:
        func_8001FD00(1, at, 32, 3, 192, 1, 1, 0xC08080, 0xC08020, 2000);
        break;
    case 5:
        func_80021188(at, NULL, &D_80078D24, SOURCE_ONCE);
        break;
    case 6:
        /* two of the first level's are others */
        if (D_800B6AD4 == 0 && ((at->x == -1907 && at->y == 8077 && at->z == -22004) ||
                                (at->x == -896 && at->y == 8089 && at->z == -22016))) {
            func_80021188(at, NULL, &D_800789B4, SOURCE_GOES_WITH);
        } else {
            func_80021188(at, NULL, &D_80078A0C, SOURCE_GOES_WITH);
        }
        break;
    case 11:
        func_80021188(at, NULL, &D_80078C74, SOURCE_GOES_WITH);
        break;
    case 12:
    case 21:
        func_80021188(at, NULL, &D_80078CCC, SOURCE_ONCE);
        break;
    case 13:
        func_80021188(at, NULL, &D_80078E2C, SOURCE_ONCE);
        func_8001FD00(1, at, 32, 3, 192, 1, 1, 0xFF7F3F, 0x007F00, 2000);
        break;
    case 14:
        func_80021188(at, NULL, &D_80078EDC, SOURCE_ONCE);
        func_8001FD00(1, at, 32, 3, 192, 1, 1, 0xFF7F3F, 0x007F00, 2000);
        break;
    case 15:
        func_800201C4(at, 1600, 440, 15, 1);
        func_8001FD00(6, at, 32, 0, 32, 1, 1, 0x7FFFFF, 0xFF007F, 1400);
        break;
    case 19:
        func_80021188(at, NULL, &D_80078F8C, SOURCE_ONCE);
    case 7:
    case 34:
        func_8001FD00(1, at, 32, 1, 192, 1, 1, 0xFFFFFF, 0xFFFFFF, 2000);
        break;
    case 20:
        func_80021188(at, NULL, &D_80078F34, SOURCE_ONCE);
        func_8001FD00(4, at, 32, 1, 192, 1, 1, 0x3F7F7F, 0xFFFFFF, 1500);
        func_800201C4(at, 384, 2048, 15, rand() & 1);
        func_8002E49C(0, 255);
        func_8002E49C(3, 999 << 12);
        func_8002E4F0(0, 0x8116, NULL, &at->x, SND_OWN_VOLUME);
        break;
    case 22:
        func_80021188(at, NULL, &D_80078DD4, SOURCE_ONCE);
        break;
    case 23:
        func_80021188(at, NULL, &D_80078E2C, SOURCE_GOES_WITH);
        break;
    case 25:
        func_80021188(at, NULL, &D_80078F34, SOURCE_GOES_WITH);
        break;
    case 29:
        func_80021188(at, NULL, &D_80078C1C, SOURCE_ONCE);
        break;
    case 32:
        near->x = at->x + ((rand() - 0x4000) >> 9);
        near->y = at->y + ((rand() - 0x4000) >> 9);
        near->z = at->z;
        func_800230B0(8, near, 0, 0x7F7F7F, 5, 7, 0, 0, NULL, &D_80079298, NULL);
        break;
    case 33:
        near->x = at->x + ((rand() - 0x4000) >> 9);
        near->y = at->y + ((rand() - 0x4000) >> 9);
        near->z = at->z;
        func_800230B0(8, near, 0, 0xFFFFFF, 8, 8, 0, 0, NULL, &D_80079298, NULL);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F280);
#else
#define TRIGGERS_VERSION 0x100
s32 func_80051DA4(Task* task, s32 size, s32 version); /* the head of a part's data into the saved game, */
s32 func_80051E0C(void* data, s32 size);              /* and data: how much there was room for */
/* of a trigger, in a saved game */
typedef struct {
    s16 what, state;
} SavedTrigger;
s32 func_8004F280(Task* task) {
    SavedTrigger saved;
    s32 count, i;
    func_80051DA4(task, D_8009A9A0->triggerCount * sizeof(saved) + sizeof(count), TRIGGERS_VERSION);
    count = D_8009A9A0->triggerCount;
    func_80051E0C(&count, sizeof(count));
    for (i = 0; i < D_8009A9A0->triggerCount; i++) {
        saved.what = D_8009A9A0->triggers[i].what;
        saved.state = D_8009A9A0->triggers[i].state;
        func_80051E0C(&saved, sizeof(saved));
    }
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F35C);
#else
s32 func_8004F35C(s32 version) {
    SavedTrigger saved;
    s32 count, i;
    if (version != TRIGGERS_VERSION) {
        return TASK_FAILED;
    }
    func_80051E84(&count, sizeof(count));
    if (count != D_8009A9A0->triggerCount) {
        return TASK_FAILED;
    }
    for (i = 0; i < D_8009A9A0->triggerCount; i++) {
        if (func_80051E84(&saved, sizeof(saved)) == 0) {
            return TASK_FAILED;
        }
        D_8009A9A0->triggers[i].what = saved.what;
        D_8009A9A0->triggers[i].state = saved.state;
    }
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F428);
#else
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
            func_8004ED1C((SVec*)t, what); /* (its `state` is the place's flags: 0 when particles go with it) */
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F5E4);
#else
void func_80021D10(s32 i, s32 at0, s32 at1, s32 at2, s32 at3, s32 at4, s32 at5, s32 at6, s32 at7);
/* who has a halo (at0 to at7: his matrix) */
void func_8004F5E4(Body* body, s32 at0, s32 at1, s32 at2, s32 at3, s32 at4, s32 at5, s32 at6, s32 at7, s32 unused,
                   s32 light) {
    s32 halo = body->halo;
    if (halo >= 0) {
        func_80021D10(halo, at0, at1, at2, at3, at4, at5, at6, at7);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F64C);
#else
/* What is heard and seen of the player's moves, by the time of his animation: func_8004FCE8, in each frame */
enum {
    MOVE_WALK = 1,
    MOVE_RUN,
    MOVE_LAND,       /* after a jump, on the ground */
    MOVE_BACK,       /* backward */
    MOVE_SWIM = 6,
    MOVE_SLIDE,      /* down a slope */
    MOVE_FLOAT,      /* in water, in one place, */
    MOVE_FLOAT_TURN, /* and turning; */
    MOVE_SWIM_BACK,
    MOVE_PUSH        /* a crate */
};
extern Body* D_800B8958;   /* his body, while this runs */
extern s32 D_800B895C;     /* (0: other steps) */
extern s32 D_800B8960;     /* how he moves: MOVE_ */
extern SVec* D_800B8964;   /* where he is */
extern s32 D_800B8968;     /* the animation's time, in half keys, */
extern s32 D_800BBCD4;     /* and a frame ago */
extern s32 D_800B896C;     /* what he stands on: */
#define GROUND_NONE 0
#define GROUND_WATER 12    /* shallow, */
#define GROUND_WATER_2 13  /* and deeper */
#define GROUND_SILENT 14
extern s32 D_800B8970;     /* (0: other steps) */
extern s32 D_800B8974;     /* how high the water is where it has just splashed */
extern s32 D_800BBCC4[4];  /* frames: every fourth has a ring */
extern s32 D_800BBCD8, D_800BBCDC, D_800BBCE0; /* sounds chosen before */
#define NO_KEY 0x7FFF
void func_8002ECE8(s32 id, s32 flags);             /* a sound, */
s32 func_8002ED40(s32 id, s32 volume, s32 flags);  /* so loud */
void func_8004F64C(void) {
    if (D_800B896C == GROUND_WATER || D_800B896C == GROUND_WATER_2) {
        func_800221F4(D_800B8964, 4096, 0x282828);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F6A8);
#else
/* a picture that flies (effects.c) */
typedef struct {
    /* 0x00 */ SVec at;
    /* 0x08 */ s32 unk8[8];
    /* 0x28 */ SVec v;
} Drop;
/* does a drop fly on? Where it falls into the water there is a ring */
s32 func_8004F6A8(Drop* drop) {
    if (drop->at.z < D_800B8974 && drop->v.z < 0) {
        func_800221F4(&drop->at, 3000, 0x202020);
        return 0;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F708);
#else
extern s32 D_800B6AC8; /* how high the water is at the player */
extern struct { u32 color, water; } D_800792FC[]; /* by level */
extern SVec D_80079280;
static void drops(SVec* at, s32 count, s32 up, u32 color) {
    s32 i;
    for (i = 0; i < count; i++) {
        SVec v;
        v.x = (rand() - 0x4000) >> 7;
        v.y = (rand() - 0x4000) >> 7;
        v.z = (rand() & up) + 1000;
        if (func_800230B0(7, at, color, D_800792FC[D_800B6AD4].water, 16, 16, 0, 0, &v, &D_80079280,
                          FN(8004F6A8)) == -1) {
            break;
        }
    }
}
/* he comes down on something: dust, or water splashes */
void func_8004F708(void) {
    SVec* at = SCRATCH(0);
    switch (D_800B896C) {
    case 8:
        func_8004ECE8(0, D_800B8964, 15);
        break;
    case GROUND_WATER:
        at->x = D_800B8964->x;
        at->y = D_800B8964->y;
        at->z = D_800B6AC8;
        func_800221F4(at, (rand() & 511) + 6000, 0x202020);
        func_800221F4(at, (rand() & 511) + 5000, 0x181818);
        D_800B8974 = at->z;
        drops(at, 8, 127, 0x0F0F0F);
        break;
    case GROUND_WATER_2:
        at->x = D_800B8964->x;
        at->y = D_800B8964->y;
        at->z = D_800B6AC8;
        func_800221F4(at, (rand() & 511) + 8000, 0x202020);
        func_800221F4(at, (rand() & 511) + 7000, 0x181818);
        func_800221F4(at, (rand() & 511) + 5000, 0x181818);
        D_800B8974 = at->z;
        drops(at, 32, 511, 0x080808);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FA24);
#else
s32 func_8002ABD8(Body* b, s32 kind);          /* the bone of a kind */
s32 func_8002B5F0(Body* b, s32 bone, SVec* at); /* where it is */
/* two rings where the player's bone of a kind is; random: a mask, to make them different */
static void two_rings(s32 kind, s32 random, s32 life, u32 color, s32 life2, u32 color2) {
    SVec at;
    func_8002B5F0(D_800B8958, func_8002ABD8(D_800B8958, kind), &at);
    func_800221F4(&at, (rand() & random) + life, color);
    func_800221F4(&at, (rand() & random) + life2, color2);
}
void func_8004FA24(void) {
    two_rings(3, 255, 4096, 0x101010, 3000, 0x101010);
    two_rings(4, 255, 4096, 0x101010, 3200, 0x101010);
    two_rings(5, 255, 5000, 0x101010, 4500, 0x101010);
    two_rings(6, 255, 5000, 0x101010, 4500, 0x101010);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FBB4);
#else
void func_8004FBB4(void) {
    two_rings(3, 255, 4096, 0x080808, 3500, 0x101010);
    two_rings(4, 255, 4096, 0x080808, 3500, 0x101010);
    two_rings(1, 512, 5000, 0x202020, 5000, 0x242424);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FCE8);
#else
AnimTrack* func_8002A510(Body* b, s32 upper);
void func_8004FEB4(void);
void func_8004FF14(void);
void func_8004FF78(void);
void func_8005001C(void);
void func_8005004C(void);
void func_8005011C(void);
void func_800501EC(void);
void func_80050254(void);
void func_8005025C(void);
void func_8004FCE8(s32 move, s32 b, Body* body) {
    FaceHit* under = &func_8004C144()->under;
    D_800B8958 = body;
    D_800B896C = under->face != 0 ? FACE_GROUND(FACE_FLAGS(under->face)) : GROUND_NONE;
    D_800B8970 = under->face != 0 ? (FACE_FLAGS(under->face) >> 30) & 1 : 0;
    D_800B8964 = (SVec*)&body->x;
    D_800B895C = b;
    D_800B8960 = move;
    D_800B8968 = (func_8002A510(body, 0)->time / 2) >> 12;
    switch (move) {
    case MOVE_WALK:
        func_8004FEB4();
        break;
    case MOVE_BACK:
        func_8004FF14();
        break;
    case MOVE_RUN:
        func_8004FF78();
        break;
    case MOVE_LAND:
        func_8005001C();
        break;
    case MOVE_SWIM:
        func_800501EC();
        break;
    case MOVE_SLIDE:
        func_8005004C();
        break;
    case MOVE_PUSH:
        func_8005011C();
        break;
    case MOVE_FLOAT:
    case MOVE_FLOAT_TURN:
        func_8005025C();
        break;
    case MOVE_SWIM_BACK:
        func_80050254();
        break;
    }
    D_800B8958 = NULL;
    D_800BBCD4 = D_800B8968;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FEB4);
#else
s32 func_80050298(s32 key0, s32 key1, s32 key2, s32 key3);
void func_80050350(s32 move, s32 volume);
void func_8004FEB4(void) {
    D_800BBCC4[0] = (D_800BBCC4[0] + 1) & 3;
    if (D_800BBCC4[0] == 0) {
        func_8004F64C();
    }
    if (func_80050298(6, 18, NO_KEY, NO_KEY)) {
        func_80050350(D_800B8960, 204);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FF14);
#else
void func_8004FF14(void) {
    D_800BBCC4[1] = (D_800BBCC4[1] + 1) & 3;
    if (D_800BBCC4[1] == 0) {
        func_8004F64C();
    }
    if (func_80050298(6, 17, NO_KEY, NO_KEY)) {
        func_80050350(MOVE_WALK, 102);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FF78);
#else
extern s32 D_800B8894; /* who is played: 0 to 3 */
void func_8004FF78(void) {
    s32 who;
    s32 step = 0;
    D_800BBCC4[2] = (D_800BBCC4[2] + 1) & 3;
    who = D_800B8894;
    if (D_800BBCC4[2] == 0) {
        func_8004F64C();
    }
    if (who >= 0) {
        if (who < 2) {
            step = func_80050298(9, 27, NO_KEY, NO_KEY);
        } else if (who < 4) {
            step = func_80050298(5, 19, NO_KEY, NO_KEY);
        }
    }
    if (step == 1) {
        func_80050350(D_800B8960, 204);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8005001C);
#else
void func_8005001C(void) {
    func_80050350(D_800B8960, 204);
    func_8004F708();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8005004C);
#else
/* one of four, but not the last one again */
static s32 another(s32* last) {
    s32 n = rand() & 3;
    if (n == *last) {
        n = (n + 1) & 3;
    }
    *last = n;
    return n;
}
void func_8005004C(void) {
    if (!func_80050298(3, 19, NO_KEY, NO_KEY)) {
        return;
    }
    if (D_800B896C > 0 && D_800B896C < 5) {
        func_8002ECE8(0x814C + another(&D_800BBCD8), 0);
    } else if (D_800B896C >= 6 && D_800B896C < 12) {
        func_8002ECE8(0x8150 + another(&D_800BBCDC), 0);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8005011C);
#else
void func_8005011C(void) {
    s32 which = func_80050298(2, NO_KEY, NO_KEY, NO_KEY) != 0;
    if (func_80050298(26, NO_KEY, NO_KEY, NO_KEY)) {
        which = 2;
    }
    if (which == 0) {
        return;
    }
    switch (D_800B896C) {
    case 1:
    case 4:
        func_8002ECE8(which == 1 ? 0x8140 : 0x8141, 0);
        break;
    case 2:
    case 3:
        func_8002ECE8(which == 1 ? 0x8142 : 0x8143, 0);
        break;
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        func_8002ECE8(which == 1 ? 0x8144 : 0x8145, 0);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_800501EC);
#else
void func_800501EC(void) {
    D_800BBCC4[3] = (D_800BBCC4[3] + 1) & 3;
    if (D_800BBCC4[3] == 0) {
        func_8004FA24();
    }
    if (func_80050298(7, 17, NO_KEY, NO_KEY)) {
        func_80050350(D_800B8960, 204);
    }
}
#endif

void func_80050254(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8005025C);
#else
void func_8005025C(void) {
    if (func_80050298(8, 32, NO_KEY, NO_KEY)) {
        func_8004FBB4();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80050298);
#else
/* has the animation passed one of these since the last frame? */
#define PASSED(KEY) ((KEY) < D_800B8968 && (KEY) >= D_800BBCD4)
s32 func_80050298(s32 key0, s32 key1, s32 key2, s32 key3) {
    return PASSED(key0) || PASSED(key1) || PASSED(key2) || PASSED(key3);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80050350);
#else
extern s32 D_8007AB5C[]; /* by the ground: which are its sounds */
/* A step. The bank has nine sounds for each kind of ground: one for coming down, four for each of two other moves; for the
 * kinds 1 to 5 all of that four times. */
void func_80050350(s32 move, s32 volume) {
    s32 sound = 0;
    if (D_800B896C == GROUND_NONE || D_800B896C == GROUND_SILENT) {
        return;
    }
    if (D_800B896C >= 6) {
        if (move == MOVE_WALK) {
            sound = 225;
        } else if (move == MOVE_RUN) {
            sound = 189;
        } else if (move == MOVE_LAND) {
            sound = 180;
        } else if (move == MOVE_SWIM) {
            sound = 221;
        } else {
            return;
        }
    } else {
        if (D_800B895C == 0) {
            sound = 45;
        }
        if (D_800B8970 == 0) {
            sound += 90;
        }
        if (move == MOVE_WALK) {
            sound += 25;
        } else if (move == MOVE_RUN) {
            sound += 5;
        } else if (move != MOVE_LAND) {
            return;
        }
    }
    if (move == MOVE_LAND) {
        sound += D_8007AB5C[D_800B896C];
    } else {
        if (move != MOVE_SWIM) {
            sound += D_8007AB5C[D_800B896C] * 4;
        }
        sound += another(&D_800BBCE0);
    }
    if ((u32)sound <= 256) {
        func_8002ED40(sound | 0x8000, volume, 0);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_800504DC);
#else
/* Crates, that can be pushed: the part "Bappush". Each is an enemy with a body, a place and angles only (Actor); its faces are
 * among the level's for whoever looks for them (func_8005F880). */
typedef struct {
    /* 0x00 */ u32 face;      /* its FACE_ flags */
    /* 0x04 */ s32 crate;
    /* 0x08 */ SVec at[4];    /* from the crate's place */
} CrateFace; /* size = 0x28 */
/* which corners a face has */
typedef struct {
    u32 face;
    s32 corners[4];
} CrateShape;
typedef struct {
    /* 0x000 */ s32 used;
    /* 0x004 */ s32 number;
    /* 0x008 */ s32 unk8;     /* (the same) */
    /* 0x00C */ s32 hidden;   /* nobody finds its faces: it is moved */
    /* 0x010 */ s32 unk10;
    /* 0x014 */ s32 flags;    /* CRATE_ */
    /* 0x018 */ s32 kind;     /* 1: it breaks when it has fallen */
    /* 0x01C */ SVec at;
    /* 0x024 */ SVec last;    /* a frame ago */
    /* 0x02C */ SVec to;      /* it falls down here; or its place on another one, from there */
    /* 0x034 */ s32 on;       /* that one's number */
    /* 0x038 */ s32 unk38;
    /* 0x03C */ s32 carries;  /* the one on it */
    /* 0x040 */ s32 floor;    /* it falls to this height, */
    /* 0x044 */ s32 lands[3]; /* and that is what func_80050DF0 is told then */
    /* 0x050 */ s32 radius;
    /* 0x054 */ Actor* actor;
    /* 0x058 */ s32 faceCount;
    /* 0x05C */ CrateFace faces[5];
    /* 0x124 */ CrateShape* shape;
    /* 0x128 */ SVec corner;  /* the face it stands on: a corner, */
    /* 0x130 */ s32 thing;    /* and whose it is */
} Crate; /* size = 0x134 */
AT(Crate, radius, 0x50);
AT(Crate, faces, 0x5C);
SIZE(Crate, 0x134);
#define CRATE_ON_1 1      /* (never) */
#define CRATE_ON_CRATE 2
#define CRATE_FALLS 4
#define CRATE_CARRIES 8
#define CRATE_BREAKS 0x10 /* when it is down */
#define CRATES 16
extern Crate D_800B897C[]; /* CRATES */
extern s32 D_8007AC48; /* up to here they may be used */
s32 func_8005055C(void);
s32 func_80050590(void);
s32 func_80050BA4(void);
s32 func_800504DC(s32 message, s32 a, s32 b) {
    s32 answer = TASK_IGNORES;
    switch (message) {
    case MSG_BOOT:
        answer = func_8005055C();
        break;
    case MSG_LEVEL_END:
        answer = func_80050590();
        break;
    case MSG_FRAME:
        answer = func_80050BA4();
        break;
    }
    return answer;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8005055C);
#else
s32 func_8005055C(void) {
    func_8008470C(D_800B897C, 0, CRATES * sizeof(Crate));
    D_8007AC48 = 0;
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80050590);
#else
s32 func_80050590(void) {
    func_8008470C(D_800B897C, 0, CRATES * sizeof(Crate));
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_800505BC);
#else
/* it is gone */
void func_800505BC(Crate* c) {
    c->used = 0;
    if ((u32)c->number + 1 >= (u32)D_8007AC48) {
        do {
            D_8007AC48--;
        } while (D_8007AC48 != 0 && !D_800B897C[D_8007AC48 - 1].used);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80050644);
#else
extern SVec D_8007ABA4[8]; /* its corners */
extern CrateShape D_8007ABE4[5];
/* a new one */
void func_80050644(Actor* actor) {
    Crate* c;
    u32 n, i, k;
    for (n = 0; n < (u32)D_8007AC48; n++) {
        if (!D_800B897C[n].used) {
            break;
        }
    }
    if (D_800B897C[n].used) {
        if (n >= CRATES) {
            return;
        }
        n++;
    }
    if (n >= (u32)D_8007AC48) {
        D_8007AC48 = n + 1;
    }
    c = &D_800B897C[n];
    func_8008470C(c, 0, sizeof(*c));
    c->used = 1;
    c->number = n;
    c->unk8 = n;
    c->actor = actor;
    if (actor->flags & 0x8000) {
        c->kind = 1;
    }
    c->faceCount = 5;
    c->shape = D_8007ABE4;
    c->radius = 128;
    for (i = 0; i < c->faceCount; i++) {
        c->faces[i].face = D_8007ABE4[i].face;
        c->faces[i].crate = n;
        for (k = 0; k < 4; k++) {
            SVec* corner = &D_8007ABA4[D_8007ABE4[i].corners[k]];
            c->faces[i].at[k].x = corner->x;
            c->faces[i].at[k].y = corner->y;
            c->faces[i].at[k].z = corner->z;
        }
    }
    c->at.x = actor->at.x;
    c->at.y = actor->at.y;
    c->at.z = actor->at.z;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80050814);
#else
/* somebody's is gone */
void func_80050814(Actor* actor) {
    s32 i;
    for (i = 0; i < D_8007AC48; i++) {
        Crate* c = &D_800B897C[i];
        if (c->used && c->actor == actor) {
            c->used = 0;
            c->actor = NULL;
            if (i == D_8007AC48 - 1) {
                D_8007AC48 = i;
            }
            return;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_800508A0);
#else
/* its place is its actor's, too */
void func_800508A0(Crate* c) {
    Actor* actor = c->actor;
    Body* body = actor->body;
    actor->at.x = c->at.x;
    actor->at.y = c->at.y;
    actor->at.z = c->at.z;
    actor->spawn->x = c->at.x;
    actor->spawn->y = c->at.y;
    actor->spawn->z = c->at.z;
    body->lastX = body->x;
    body->lastY = body->y;
    body->lastZ = body->z;
    body->x = c->at.x;
    body->y = c->at.y;
    body->z = c->at.z;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8005099C);
#else
/* a face as the hand-written code gets it */
typedef struct {
    /* 0x00 */ u32 face; /* 0: the end */
    /* 0x04 */ s32 thing;
    /* 0x08 */ SVec at[4];
    /* 0x28 */ s32 crate;
} FaceAt; /* size = 0x2C */
SIZE(FaceAt, 0x2C);
#define NEAR(A, B, FAR) ((A) - (B) >= 0 ? (A) - (B) <= (FAR) : (B) - (A) <= (FAR))
/* the faces of the crates near a place */
void func_8005099C(FaceAt* to, SVec* at) {
    s32 i, n, k;
    if (D_8007AC48 == 0) {
        return;
    }
    for (i = 0; i < D_8007AC48; i++) {
        Crate* c = &D_800B897C[i];
        if (!c->used || c->hidden || !NEAR(at->x, c->at.x, 320) || !NEAR(at->y, c->at.y, 320) ||
            !NEAR(at->z, c->at.z, 1280)) {
            continue;
        }
        for (n = 0; n < c->faceCount; n++, to++) {
            CrateFace* face = &c->faces[n];
            to->face = face->face;
            to->thing = c->actor->number;
            to->crate = c->number;
            for (k = 0; k < 4; k++) {
                to->at[k].x = face->at[k].x + c->at.x;
                to->at[k].y = face->at[k].y + c->at.y;
                to->at[k].z = face->at[k].z + c->at.z;
            }
        }
    }
    to->face = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80050BA4);
#else
extern s32 D_800B6AE8; /* the level has just begun */
void func_8002D58C(SVec* at, FaceHit* hit); /* what is under a place, or above */
void func_80030FD4(Actor* actor);           /* he is dead */
void func_80050DF0(Crate* c, s32 on, s32 unused, s32 unused2);
s32 func_8005139C(Body* who, s32 n, s32 unused, SVec* move);
/* in each frame: what stands on something that moves goes with it, and what falls does */
s32 func_80050BA4(void) {
    s32 i;
    for (i = 0; i < D_8007AC48; i++) {
        Crate* c = &D_800B897C[i];
        Actor* actor;
        if (!c->used) {
            continue;
        }
        actor = c->actor;
        if ((actor->under.face != 0 && (FACE_FLAGS(actor->under.face) & FACE_MOVES)) || D_800B6AE8 != 0) {
            s32 thing;
            func_8002D58C(&c->at, &actor->under);
            thing = actor->under.thing;
            if (thing != 0) {
                SVec was, move;
                was.x = c->corner.x;
                was.y = c->corner.y;
                was.z = c->corner.z;
                c->corner.x = actor->under.corner.x;
                c->corner.y = actor->under.corner.y;
                c->corner.z = actor->under.corner.z;
                if (c->thing == thing) {
                    move.x = c->corner.x - was.x;
                    move.y = c->corner.y - was.y;
                    move.z = c->corner.z - was.z;
                    if (move.x != 0 || move.y != 0 || move.z != 0) {
                        func_8005139C(actor->body, i, 0, &move);
                    }
                }
            }
            c->thing = thing;
        } else {
            c->thing = 0;
        }
        c->last.x = c->at.x;
        c->last.y = c->at.y;
        c->last.z = c->at.z;
        if (c->flags & CRATE_FALLS) {
            c->at.x = c->to.x;
            c->at.y = c->to.y;
            c->at.z -= 38;
            if (c->at.z <= c->floor) {
                c->flags &= ~CRATE_FALLS;
                c->at.z = c->floor;
                func_80050DF0(c, c->lands[0], c->lands[1], c->lands[2]);
                c->actor->lean.x = c->actor->lean.y = c->actor->lean.z = 0;
                if (c->flags & CRATE_BREAKS) {
                    func_80030FD4(c->actor);
                    func_800505BC(c);
                }
            }
            func_800508A0(c);
        }
    }
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80050DF0);
#else
/* it stands on another one; -1: on none */
void func_80050DF0(Crate* c, s32 on, s32 unused, s32 unused2) {
    if (c->flags & (CRATE_ON_CRATE | CRATE_ON_1)) {
        if (!(c->flags & CRATE_ON_1)) {
            D_800B897C[c->on].flags &= ~CRATE_CARRIES;
        }
        c->flags &= ~(CRATE_ON_CRATE | CRATE_ON_1);
    }
    if (on >= 0) {
        Crate* other = &D_800B897C[on];
        c->on = on;
        c->flags |= CRATE_ON_CRATE;
        c->to.x = c->at.x - other->at.x;
        c->to.y = c->at.y - other->at.y;
        c->to.z = c->at.z - other->at.z;
        other->flags |= CRATE_CARRIES;
        other->carries = c->number;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80050EF8);
#else
s32 func_80057418(SVec* from, SVec* to, s32 radius, s32 radius2, s32 e, s32 f, s32 g); /* the face that is hit; 0 */
s32 func_800573FC(void);                          /* whose that was: the crate's number */
s32 func_8006031C(s32 x, s32 y, s32 z, SVec* to); /* the same direction, 4096 long; how long it was */
/* what is nearest is above: is there nothing below either? */
static s32 is_bottomless(FaceHit* hit) {
    if (hit->distance <= 0) {
        return 0;
    }
    hit->distance = hit->below;
    return hit->distance > 0;
}
/* there is no floor under the place it is pushed to (or it is far down). 0: it cannot go there; 1: it falls; 2: it does
 * not, the floor is as high as it was */
s32 func_80050EF8(Crate* c, SVec* to, SVec* move) {
    SVec d, at, low;
    FaceHit hit;
    s32 r, wall;
    d.x = move->x;
    d.y = move->y;
    d.z = move->z;
    func_8006031C(d.x, d.y, 0, &d);
    r = c->radius * 0x1800 >> 12;
    at.x = to->x + (d.x * r >> 12);
    at.y = to->y + (d.y * r >> 12);
    at.z = to->z;
    c->lands[1] = -1;
    c->lands[2] = -1;
    c->lands[0] = -1;
    func_8002D58C(&at, &hit);
    if (is_bottomless(&hit) || hit.thing != 0) {
        return 0;
    }
    at.z = to->z + hit.distance;
    low.x = at.x;
    low.y = at.y;
    low.z = at.z;
    wall = func_80057418(&at, &low, c->radius, c->radius, 1, 2, 1);
    if (wall != 0 && !(c->kind & 3)) {
        /* not so far, or farther, if that is a crate */
        if (FACE_FLAGS(wall) & FACE_CRATE) {
            Crate* other = &D_800B897C[func_800573FC()];
            at.x = other->at.x + (d.x * 51 >> 12);
            at.y = other->at.y + (d.y * 51 >> 12);
        } else {
            at.x = to->x + (d.x * c->radius >> 12);
            at.y = to->y + (d.y * c->radius >> 12);
        }
        at.z = to->z;
        func_8002D58C(&at, &hit);
        if (is_bottomless(&hit)) {
            return 0;
        }
        at.z = to->z + hit.distance;
        low.x = at.x;
        low.y = at.y;
        low.z = at.z;
        wall = func_80057418(&at, &low, c->radius, c->radius, 1, 2, 1);
    }
    if (ABS(hit.distance) < 26) {
        return 2;
    }
    if (wall != 0) {
        if (!(c->kind & 3)) {
            return 0;
        }
        c->flags |= CRATE_BREAKS;
    }
    func_80050DF0(c, -1, -1, -1);
    c->flags |= CRATE_FALLS;
    if (c->kind & 1) {
        c->flags |= CRATE_BREAKS;
    }
    c->to.x = at.x;
    c->to.y = at.y;
    c->to.z = hit.distance;
    c->floor = to->z + hit.distance;
    /* Here the original stores three registers it has not set (it may have been meant to be what `hit` says). The first
     * has always the 2 of func_8005139C's calls: whatever falls stands on the third crate then, if anybody asks. Nobody
     * reads the others. */
    c->lands[0] = 2;
    at.x -= to->x;
    at.y -= to->y;
    func_8006031C(at.x, at.y, 0, &at);
    c->actor->lean.x = at.y * 341 >> 12;
    c->actor->lean.y = 0;
    c->actor->lean.z = at.x * 341 >> 12;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8005139C);
#else
s32 func_8002C548(s32 height, s32 unused, SVec* from, SVec* to, Body* who); /* is somebody in the way? */
s32 func_80057A48(SVec* from, SVec* to, s32 unused, s32 unused2); /* along the face hit last; 0: not possible */
/* a crate is pushed (by itself, if it goes with what it stands on): 1: it is there, 0: it is not, or falls */
s32 func_8005139C(Body* who, s32 n, s32 unused, SVec* move) {
    Crate* c = &D_800B897C[n];
    Actor* actor = c->actor;
    SVec from, to, at;
    s32 on = -1;
    if (move->x == 0 && move->y == 0 && move->z == 0) {
        return 0;
    }
    if (n >= D_8007AC48 || !c->used || (c->flags & CRATE_FALLS)) {
        return 0;
    }
    from.x = c->at.x;
    from.y = c->at.y;
    from.z = c->at.z;
    to.x = from.x + move->x;
    to.y = from.y + move->y;
    to.z = from.z + move->z;
    if (func_8002C548(c->radius, c->radius, &from, &to, who)) {
        return 0;
    }
    c->hidden = 1;
    if (func_80057418(&from, &to, c->radius, c->radius - 6, 3, 2, 0) && func_80057A48(&from, &to, 0, 0)) {
        if (func_80057418(&from, &to, c->radius, c->radius, 3, 2, 0)) {
            c->hidden = 0;
            return 0;
        }
        move->x = to.x - from.x;
        move->y = to.y - from.y;
        move->z = to.z - from.z;
    }
    at.x = to.x;
    at.y = to.y;
    at.z = to.z;
    func_8002D58C(&at, &actor->under);
    if (actor->under.distance != FAR_AWAY && actor->under.face != 0 &&
        (FACE_FLAGS(actor->under.face) & FACE_CRATE)) {
        on = actor->under.crate;
    }
    if (actor->under.size != 0) {
        if (actor->under.size < 25) {
            if (actor->under.distance > 0) {
                c->hidden = 0;
                return 0;
            }
            to.z += actor->under.distance;
        } else if (actor->under.below >= 0 || func_80050EF8(c, &to, move) == 0) {
            c->hidden = 0;
            return 0;
        }
    }
    c->hidden = 0;
    c->at.x = to.x;
    c->at.y = to.y;
    c->at.z = to.z;
    if (!(c->flags & CRATE_FALLS)) {
        func_80050DF0(c, on, -1, -1);
    }
    func_800508A0(c);
    return !(c->flags & CRATE_FALLS);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_800516D8);
#else
/* Saved games: the parts' data, one after the other, each with a head; all of it packed. It is put together in the
 * buffer for packets that is not in use. */
typedef struct {
    /* 0x00 */ char name[8]; /* the part's */
    /* 0x08 */ s32 size;     /* of its data */
    /* 0x0C */ u8 unkC, unkD;
    /* 0x0E */ u16 version;
    /* 0x10 */ s32 unk10[2];
} SavedHead; /* size = 0x18 */
SIZE(SavedHead, 0x18);
/* the first one's, with a name that is no part's */
typedef struct {
    /* 0x00 */ s32 unk0[11];
    /* 0x2C */ s32 level;
    /* 0x30 */ s32 over;
    /* 0x34 */ s32 gameOver;
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s32 cannotDie;
    /* 0x40 */ SVec at;      /* the player */
    /* 0x48 */ s32 angle;
    /* 0x4C */ s32 time;
    /* 0x50 */ s32 unk50;
} SavedLevel; /* size = 0x54 */
SIZE(SavedLevel, 0x54);
#define SAVED_2 2
#define SAVED_VERSION 3
#define SAVED_MOST 0x4000
extern u8* D_800B9CC0; /* it is written here, */
extern u8* D_800B9CC4; /* the buffer, */
extern u8* D_800B9CC8; /* and read here */
extern u8* D_800B9D24; /* the end of the buffer, or of what there is to read */
extern SavedLevel D_800B9CCC;
extern s32 D_800B9D20; /* (nobody reads it) */
extern char D_80080A90[]; /* "ZANZIBAR" */
char* strncpy(char* to, const char* from, u32 n);
s32 strncmp(const char* a, const char* b, u32 n);
void* memcpy(void* to, const void* from, u32 n);
extern u8* D_80088A1C[3];  /* the packets' two buffers, and the end */
extern s32 D_80077928;     /* which one is in use */
u8* func_800516D8(s32 size) {
    return D_80088A1C[D_80077928 ^ 1];
}
#endif

/* (the memory of func_800516D8 is not needed any more) */
void func_80051700(void* buffer) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80051708);
#else
void func_800517C8(void);
s32 func_800518A0(s16* to, s32 room, u8* from, u8* end);
/* the game as it is, packed; 1: it has no room */
s32 func_80051708(void* to, s32 room) {
    D_800B9CC4 = func_800516D8(SAVED_MOST);
    D_800B9CC0 = D_800B9CC4;
    D_800B9D24 = D_800B9CC4 + SAVED_MOST;
    func_800517C8();
    D_800B88A0.saves++;
    func_800307C4(NULL);
    if (func_800518A0(to, room, D_800B9CC4, D_800B9CC0) != 0) {
        func_80051700(D_800B9CC4);
        return 0;
    }
    func_80051700(D_800B9CC4);
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_800517C8);
#else
s32 func_80051F10(void* data, s32 size); /* it is written, */
s32 func_80051EA4(void* to, s32 size);   /* and read: how much of it */
extern s32 D_800B6ADC;                   /* the game is over */
extern s32 D_800B6AE4;                   /* the player cannot die */
void func_800517C8(void) {
    SavedHead head;
    Body* player;
    strncpy(head.name, D_80080A90, sizeof(head.name));
    head.size = sizeof(D_800B9CCC);
    head.unkC = SAVED_2;
    head.version = SAVED_VERSION;
    /* (the original does not set these; nobody reads them) */
    head.unkD = 0;
    head.unk10[0] = 0;
    head.unk10[1] = 0;
    func_80051F10(&head, sizeof(head));
    D_800B9CCC.level = D_800B6AD4;
    D_800B9CCC.over = D_800B6AD8;
    D_800B9CCC.gameOver = D_800B6ADC;
    D_800B9CCC.unk38 = D_800B6AE0;
    D_800B9CCC.cannotDie = D_800B6AE4;
    D_800B9CCC.unk0[10] = 0;
    player = OR_RAM(func_80042E0C());
    D_800B9CCC.at.x = player->x;
    D_800B9CCC.at.y = player->y;
    D_800B9CCC.at.z = player->z;
    D_800B9CCC.angle = player->angles.y;
    D_800B9CCC.time = D_800B88A0.time;
    func_80051F10(&D_800B9CCC, sizeof(D_800B9CCC));
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_800518A0);
#else
/* Packed data: 1 to 127: so many zeros; 0x80 + n: the next byte n times; 0xC0 + n: n bytes; 0: the end */
#define PACK_ZEROS 127
#define PACK_BYTES 63
#define PACK_SAME 0x80
#define PACK_DIFFERENT 0xC0
/* `from` up to `end`; its length first. The length of all of it, 0: it has no room */
s32 func_800518A0(s16* to, s32 room, u8* from, u8* end) {
    u8* p = (u8*)(to + 1);
    s32 left = (s16)(end - from);
    s32 zeros = 0;
    u16 length = 0;
    s32 n;
    room -= sizeof(*to);
    do {
        s32 byte = *from++;
        if (byte == 0) {
            zeros++;
        } else {
            if (zeros != 0) {
                for (; zeros > PACK_ZEROS; zeros -= PACK_ZEROS) {
                    *p++ = PACK_ZEROS;
                    length++;
                }
                *p++ = zeros;
                length++;
                zeros = 0;
            }
            if (*from == byte) {
                n = 1;
                do {
                    from++;
                    left--;
                    if (left <= 0) {
                        break;
                    }
                    n++;
                } while (*from == byte);
                for (; n > PACK_BYTES; n -= PACK_BYTES) {
                    *p++ = PACK_SAME | PACK_BYTES;
                    *p++ = byte;
                    length += 2;
                }
                *p++ = PACK_SAME | n;
                *p++ = byte;
                length += 2;
            } else {
                u8* head = p;
                *p++ = PACK_DIFFERENT;
                length++;
                n = 0;
                do {
                    *p++ = byte;
                    length++;
                    n++;
                    if (n == PACK_BYTES) {
                        *head = PACK_DIFFERENT | PACK_BYTES;
                        head = p;
                        *p++ = PACK_DIFFERENT;
                        length++;
                        n = 0;
                    }
                    if ((from[0] == 0 && from[1] == 0) || (from[0] == byte && from[1] == byte)) {
                        break;
                    }
                    byte = *from++;
                    left--;
                } while (left > 0);
                if (n != 0) {
                    *head = PACK_DIFFERENT | n;
                } else {
                    p--;
                    length--;
                }
            }
        }
        left--;
    } while (left > 0);
    if (zeros != 0) {
        for (; zeros > PACK_ZEROS; zeros -= PACK_ZEROS) {
            *p++ = PACK_ZEROS;
            length++;
        }
        *p++ = zeros;
        length++;
    }
    *p = 0;
    length++;
    if (room < length) {
        return 0;
    }
    *to = length;
    return length + sizeof(*to);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80051AE0);
#else
/* and back: how long it is, 0: that was no packed data */
s32 func_80051AE0(u8* to, u8* from, s32 size) {
    s32 length = 0;
    while (size > 0) {
        s32 byte = *from++;
        s32 n;
        size--;
        if (byte & PACK_SAME) {
            n = byte & PACK_BYTES;
            if ((byte & PACK_DIFFERENT) == PACK_SAME) {
                byte = *from++;
                size--;
                for (; n != 0; n--) {
                    *to++ = byte;
                    length++;
                }
            } else {
                for (; n != 0; n--) {
                    *to++ = *from++;
                    size--;
                    length++;
                }
            }
        } else if (byte == 0) {
            break;
        } else {
            for (n = byte; n != 0; n--) {
                *to++ = 0;
                length++;
            }
        }
    }
    return size == 0 ? length : 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80051BD8);
#else
void func_8004BECC(SVec* at, s32 angle); /* the player's place */
/* A saved game: each part gets its data (the level is there already). 1: that is none, or not of this game's */
s32 func_80051BD8(s16* from) {
    s32 size = *from;
    s32 failed;
    s32 length;
    SavedHead head, part;
    D_800B9CC4 = func_800516D8(SAVED_MOST);
    if (D_800B9CC4 == NULL) {
        return 1;
    }
    D_800B9CC8 = D_800B9CC4;
    length = func_80051AE0(D_800B9CC4, (u8*)(from + 1), size);
    D_800B9D24 = D_800B9CC8 + length;
    failed = 1;
    if (length != 0 && func_80051EA4(&head, sizeof(head)) != 0 &&
        strncmp(head.name, D_80080A90, sizeof(head.name)) == 0 && head.unkC == SAVED_2 &&
        head.version == SAVED_VERSION && head.size == sizeof(D_800B9CCC) &&
        func_80051EA4(&D_800B9CCC, sizeof(D_800B9CCC)) != 0) {
        failed = 0;
        func_8004BECC(&D_800B9CCC.at, D_800B9CCC.angle);
        while (D_800B9CC8 < D_800B9D24) {
            if (func_80051EA4(&part, sizeof(part)) != 0) {
                Task* task = func_80030AC0(part.name, sizeof(part.name));
                if (task == NULL || func_80030870(task, part.version) != TASK_DONE) {
                    failed = 1;
                    break;
                }
            }
        }
        if (!failed) {
            func_8004BECC(&D_800B9CCC.at, D_800B9CCC.angle);
            D_800B88A0.loads++;
        }
    }
    func_80051700(D_800B9CC4);
    D_800B9D20 = 0;
    return failed;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80051DA4);
#else
/* The parts write with these four: the head of their data, */
s32 func_80051DA4(Task* task, s32 size, s32 version) {
    SavedHead head;
    func_80030A70(task, head.name, sizeof(head.name));
    head.size = size;
    head.unkC = SAVED_2;
    head.unkD = 0;
    head.version = version;
    head.unk10[0] = 0;
    head.unk10[1] = 0;
    return func_80051F10(&head, sizeof(head)) != sizeof(head);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80051E0C);
#else
/* the data, */
s32 func_80051E0C(void* data, s32 size) {
    return func_80051F10(data, size);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80051E2C);
#else
/* or both; */
s32 func_80051E2C(Task* task, void* data, s32 size, s32 version) {
    if (func_80051DA4(task, size, (u16)version) == 1) {
        return 1;
    }
    return func_80051E0C(data, size) == 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80051E84);
#else
/* and read with this */
s32 func_80051E84(void* to, s32 size) {
    return func_80051EA4(to, size);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80051EA4);
#else
s32 func_80051EA4(void* to, s32 size) {
    if (D_800B9CC8 + size > D_800B9D24) {
        size = D_800B9D24 - D_800B9CC8;
    }
    if (size != 0) {
        memcpy(to, D_800B9CC8, size);
        D_800B9CC8 += size;
    }
    return size;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80051F10);
#else
s32 func_80051F10(void* data, s32 size) {
    if (D_800B9CC0 + size >= D_800B9D24) {
        size = D_800B9D24 - D_800B9CC0;
    }
    if (size != 0) {
        memcpy(D_800B9CC0, data, size);
        D_800B9CC0 += size;
    }
    return size;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80051F80);
#else
/* how much a hit of a kind takes, and more about it */
typedef struct {
    /* 0x00 */ s32 damage[SKILL_MOST + 1]; /* by how hard the game is */
    /* 0x28 */ s32 unk28;
    /* 0x2C */ u32 flags;
} HitKind; /* size = 0x30 */
SIZE(HitKind, 0x30);
#define HITS_FROM 41
#define HITS 21
extern HitKind D_8007AC4C[HITS];
/* (bySkill 1: as hard as the game is; else as if it were 4. NULL: not asked for.) 0: there is no such kind */
s32 func_80051F80(s32 kind, s32 bySkill, s32* damage, s32* flag0, s32* flag1, s32* unk28) {
    s32 skill = D_800B88A0.skill;
    HitKind* hit = &D_8007AC4C[kind - HITS_FROM];
    if ((u32)(kind - HITS_FROM) >= HITS) {
        return 0;
    }
    if (bySkill != 1) {
        skill = SKILL_MIDDLE;
    }
    if (damage != NULL) {
        *damage = hit->damage[skill];
    }
    if (flag0 != NULL) {
        *flag0 = hit->flags & 1;
    }
    if (flag1 != NULL) {
        *flag1 = (hit->flags >> 1) & 1;
    }
    if (unk28 != NULL) {
        *unk28 = hit->unk28;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_80052070);
#else
/* a square root (rounded down). Hand-written, as all from here on: only func_800521C0 calls it */
u32 func_80052070(u32 n) {
    u32 root = 0;
    u32 bit = 0x40000000;
    GTE_SET(GTE_LZCS, n);
    if ((s32)n >= 0) {
        bit >>= GTE_GET(GTE_LZCR) & 0x1C;
    }
    do {
        u32 t = root + bit;
        if (n >= t) {
            n -= t;
            root = t + bit;
        }
        root >>= 1;
        bit >>= 2;
    } while (bit != 0);
    return root;
}
#endif
