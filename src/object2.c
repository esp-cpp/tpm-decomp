#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "task.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028858);
#else
/* how far it is from one angle to another, the shorter way */
s32 func_80028858(s32 from, s32 to) {
    s32 d = (to & 0xFFF) - (from & 0xFFF);
    if (d < 0) {
        return d < -0x800 ? d + 0x1000 : d;
    }
    return d <= 0x800 ? d : d - 0x1000;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028898);
#else
/* The camera. It looks at who is played (or at what func_80028E78 is told) from behind, or as one of the level's
 * sixteen says; which one that is, the ground has in it where he stands. */
s32 func_80028954(void);
s32 func_80028998(Task* task);
s32 func_80028B04(s32 what);
s32 func_80028B40(void);
Viewer* func_80028C64(Viewer* v);
void func_80029974(void);
extern s32 D_800B6DFC; /* so many frames it jumps to where it has to be, and does not glide */
/* the part "Camera" */
s32 func_80028898(s32 message, s32 a) {
    s32 r = TASK_IGNORES;
    switch (message) {
    case MSG_BOOT:
        r = func_80028954();
        break;
    case MSG_LEVEL:
        D_800B6DFC = 1;
        func_80028C64(D_8007A08C);
        break;
    case MSG_LEVEL_END:
        r = TASK_DONE;
        func_80029974();
        break;
    case MSG_SAVE:
        r = func_80028998((Task*)a);
        break;
    case MSG_LOAD:
        r = func_80028B04(a);
        break;
    case MSG_LOADED:
        r = func_80028B40();
        break;
    }
    return r;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028954);
#else
extern LevelCamera* D_8007A084; /* the level's that it was in the last frame, 0: none, */
extern LevelCamera* D_8007A088; /* and now */
extern s32 D_800B6DF8;          /* it goes to where another one is, and is not there yet */
/* how fast it gets to where it has to be: what is left of the way after a frame, of 4096 */
extern s32 D_800B6E90; /* up and down, */
extern s32 D_800B6E68; /* around, */
extern s32 D_800B6E9C; /* its place */
s32 func_80028954(void) {
    D_8007A084 = NULL;
    D_800B6DF8 = 1;
    D_800B6DFC = 1;
    D_800B6E9C = 0xD55;
    D_800B6E68 = 0xF5C;
    D_800B6E90 = 0xF5C;
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028998);
#else
#define SAVED_CAMERA 0x104
typedef struct {
    /* 0x00 */ SVec turn, offset, where, angles, from;
    /* 0x28 */ u32 random2;
    /* 0x2C */ s32 random; /* both generators' */
    /* 0x30 */ s32 around;
    /* 0x34 */ u8 fixed, moves, fixedTo, number;
} SavedCamera; /* size = 0x38 */
SIZE(SavedCamera, 0x38);
extern SavedCamera D_800B6E30;
extern SVec D_800B6E10; /* where it has to be turned to, */
extern SVec D_800B6E20; /* and its place */
extern SVec D_800B6E70, D_800B6E78, D_800B6E88; /* the Viewer's offset, place and angles */
extern s32 D_8007A080;  /* how it is turned around who it looks at (Viewer.mode 0), or at all */
extern s32 D_800B6E00;  /* it is one of the level's, whatever the ground says: */
extern s32 D_800B6E04;  /* that */
extern s32 D_800B6E08;  /* the number of the one it is */
#define COPY_XYZ(TO, FROM) ((TO).x = (FROM).x, (TO).y = (FROM).y, (TO).z = (FROM).z)
void srand(s32 seed);
s32 func_80051E2C(Task* task, void* from, s32 size, s32 what); /* a block of the saved game */
s32 func_80051E84(void* to, s32 size);                         /* what comes from there: how much */
/* The original keeps what srand(0) returns as the first generator's state. It returns nothing: that is always what the
 * caller had in $v0, the address of func_80028898's table. (The PlayStation's: the translated original has the host's.) */
s32 func_80028998(Task* task) {
    srand(0);
    COPY_XYZ(D_800B6E30.turn, D_800B6E10);
    COPY_XYZ(D_800B6E30.offset, D_800B6E20);
    COPY_XYZ(D_800B6E30.angles, D_800B6E88);
    COPY_XYZ(D_800B6E30.where, D_800B6E78);
    COPY_XYZ(D_800B6E30.from, D_800B6E70);
    D_800B6E30.around = D_8007A080;
    D_800B6E30.fixed = D_800B6E00;
    D_800B6E30.moves = D_800B6DF8;
    D_800B6E30.fixedTo = D_800B6E04;
    D_800B6E30.number = D_800B6E08;
    D_800B6E30.random = 0x8007FF90;
    D_800B6E30.random2 = D_8005B678;
    srand(D_800B6E30.random);
    return func_80051E2C(task, &D_800B6E30, sizeof(SavedCamera), SAVED_CAMERA) != 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028B04);
#else
s32 func_80028B04(s32 what) {
    if (what == SAVED_CAMERA) {
        return func_80051E84(&D_800B6E30, sizeof(SavedCamera)) == 0;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028B40);
#else
void func_8002995C(s32 number);
/* when all of a saved game is there */
s32 func_80028B40(void) {
    D_8007A080 = D_800B6E30.around;
    COPY_XYZ(D_800B6E10, D_800B6E30.turn);
    COPY_XYZ(D_800B6E20, D_800B6E30.offset);
    COPY_XYZ(D_800B6E88, D_800B6E30.angles);
    COPY_XYZ(D_800B6E78, D_800B6E30.where);
    COPY_XYZ(D_800B6E70, D_800B6E30.from);
    func_80029974();
    if (D_800B6E30.fixed) {
        func_8002995C(D_800B6E30.fixedTo);
    }
    D_800B6E08 = D_800B6E30.number;
    D_800B6DF8 = D_800B6E30.moves;
    srand(D_800B6E30.random);
    D_8005B678 = D_800B6E30.random2;
    srand(D_800B6E30.random);
    D_800B6DFC = 1;
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028C64);
#else
/* another one; the one before */
Viewer* func_80028C64(Viewer* v) {
    Viewer* before = D_8007A08C;
    D_8007A08C = v;
    return before;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028C74);
#else
extern Matrix D_800B7740; /* the camera's */
void func_80059E98(Matrix* m, s16* angles);
void func_80058E88(SVec* to, SVec* v, Matrix* m); /* turned (and moved, if m does: it does not yet) */
void func_80030514(Matrix* m);
void func_800842F8(void);
/* its place, and its matrix for all that is drawn */
void func_80028C74(void) {
    Viewer* v = D_8007A08C;
    func_80059E98(&D_800B7740, v->unk1C);
    if ((u32)D_8007A08C->mode < 2) {
        SVec offset, turned;
        offset.x = v->offset.x;
        offset.y = v->offset.y;
        offset.z = 0;
        func_80058E88(&turned, &offset, &D_800B7740);
        v->x = v->at[0] + turned.x;
        v->y = v->at[1] + turned.y;
        v->z = v->at[2] + v->offset.z;
    } else {
        v->x = v->at[0] + v->offset.x;
        v->y = v->at[1] + v->offset.y;
        v->z = v->at[2] + v->offset.z;
    }
    D_800B7740.t[0] = v->x;
    D_800B7740.t[1] = v->y;
    D_800B7740.t[2] = v->z;
    func_80030514(&D_800B7740);
    func_800842F8();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028DA8);
#else
/* a level's first camera */
void func_80028DA8(Level* level) {
    D_8007A08C->at[0] = level->cameraAt.x;
    D_8007A08C->at[1] = level->cameraAt.y;
    D_8007A08C->at[2] = level->cameraAt.z;
    D_8007A08C->unk1C[0] = level->cameraTurn.x;
    D_8007A08C->unk1C[1] = level->cameraTurn.y;
    D_8007A08C->unk1C[2] = level->cameraTurn.z;
    D_8007A08C->offset.x = level->cameraFrom.x - level->cameraAt.x;
    D_8007A08C->offset.y = level->cameraFrom.y - level->cameraAt.y;
    D_8007A08C->offset.z = level->cameraFrom.z - level->cameraAt.z;
    D_8007A084 = NULL;
    D_800B6DF8 = 1;
    D_800B6DFC = 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028E78);
#else
/* what it looks at: */
extern u32* D_800B6DE4; /* the ground there: an address in the lower 24 bits, or 0 */
extern SVec D_800B6DF0; /* the place, */
extern SVec D_800B6DE8; /* a frame before, */
extern s32 D_800B6E94;  /* and how that is turned, */
extern s32 D_800B6E98;  /* a frame before */
extern s32 D_800B6EA0;  /* how much it has turned since then (it is computed again) */
void func_80028E78(u32* ground, SVec* at, s32 around, s32 turns) {
    COPY_XYZ(D_800B6DE8, D_800B6DF0);
    D_800B6E98 = D_800B6E94;
    D_800B6E94 = around;
    D_800B6EA0 = turns;
    D_800B6DE4 = ground;
    COPY_XYZ(D_800B6DF0, *at);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80028EE0);
#else
s32 func_8004C124(void); /* (is it a certain state of the player's?) */
s32 ratan2(s32 y, s32 x);
void func_800236D0(void);
extern u32 D_80057734;  /* the ground the player is on, as at D_800B6DE4 (hand-written code finds it) */
extern s32 D_8007A090;  /* D_800B6E94, a frame ago */
/* V on its way to TO: K / 4096 of what is still between them stays */
#define NEARER(K, V, TO) ((u32)((V) - (TO) + 2) < 5 ? (TO) : (TO) + (((V) - (TO)) * (K) >> 12))
/* each frame (not when the game stands still): where it has to be, and a step on the way */
void func_80028EE0(void) {
    SVec at, turn, d;
    s32 around = D_800B6E94;
    s32 jumps, number, far, angle;
    LevelCamera* now;
    at.x = (D_8007A08C->at[0] + D_800B6DF0.x) >> 1;
    at.y = (D_8007A08C->at[1] + D_800B6DF0.y) >> 1;
    at.z = (D_8007A08C->at[2] + D_800B6DF0.z) >> 1;
    turn.x = D_8007A08C->unk1C[0];
    turn.y = D_8007A08C->unk1C[1];
    turn.z = D_8007A08C->unk1C[2];
    if (D_800B6DFC == 0) {
        turn.x = NEARER(D_800B6E90, turn.x, D_800B6E10.x);
    }
    if (turn.x < 0xC00) {
        turn.x = 0xC00;
    }
    D_800B6EA0 = D_800B6DFC == 0 ? -func_80028858(around, D_8007A090) : 0;
    D_8007A090 = around;
    if (ABS(D_800B6EA0) < 204) {
        D_800B6EA0 = 0;
    }
    D_8007A08C->at[0] = at.x;
    D_8007A08C->at[1] = at.y;
    D_8007A08C->at[2] = at.z;
    D_8007A08C->unk1C[0] = turn.x;
    D_8007A08C->unk1C[1] = turn.y;
    D_8007A08C->unk1C[2] = turn.z;

    /* which of the level's? */
    jumps = D_800B6DFC;
    if (D_800B6E00) {
        number = D_800B6E04;
    } else {
        number = 0;
        if (D_800B6DE4 != NULL) {
            u32 ground = func_8004C124() ? D_80057734 : *D_800B6DE4;
            if (ground != 0) {
                number = *(s32*)ADDR24(ground) >> 14 & 15;
            }
        }
    }
    if (number != D_800B6E08) {
        D_800B6DF8 = 1;
    }
    D_800B6E08 = number;
    now = &D_8009A9A0->cameras[number];
    D_8007A088 = now;
    D_800B6E10.x = now->up;
    D_800B6E10.y = now->around;
    D_800B6E10.z = 0;
    D_800B6E20.x = now->x;
    D_800B6E20.y = now->y;
    D_800B6E20.z = now->z;
    if ((now->flags & CAMERA_JUMPS) || (D_8007A084 != NULL && (D_8007A084->flags & CAMERA_JUMPS))) {
        jumps = 1;
    }
    D_8007A084 = now;

    if (now->flags & CAMERA_STANDS) { /* at its place, always turned to what it looks at */
        s32 x, y;
        if (D_8007A08C->mode == 0) {
            D_8007A080 += around;
        }
        D_8007A08C->mode = 1;
        around = 0;
        D_800B6EA0 = 0;
        d.x = at.x - D_800B6E20.x;
        d.y = at.y - D_800B6E20.y;
        d.z = at.z - D_800B6E20.z;
        D_800B6E10.y = ratan2(-d.x, d.y) & 0xFFF;
        x = ABS(d.x);
        y = ABS(d.y);
        if (x < y) {
            s32 t = x;
            x = y;
            y = t;
        }
        far = x + (y * 13 >> 5); /* (nearly) */
        D_800B6E10.x = ratan2(d.z, far) & 0xFFF;
        D_800B6E20.x = 0;
        D_800B6E20.y = -far;
        D_800B6E20.z = -d.z;
    } else if (now->flags & CAMERA_STANDS_TURNED) { /* at its place, turned as the level says */
        if (D_8007A08C->mode == 0) {
            D_8007A080 += around;
        }
        D_8007A08C->mode = 2;
        around = 0;
        D_800B6EA0 = 0;
        D_800B6E20.x -= at.x;
        D_800B6E20.y -= at.y;
        D_800B6E20.z -= at.z;
    } else if (now->flags & CAMERA_FOLLOWS) { /* it goes along, but does not turn with it */
        if (D_8007A08C->mode == 0) {
            D_8007A080 += around;
        }
        D_8007A08C->mode = 1;
        around = 0;
        D_800B6EA0 = 0;
    } else {
        if (D_8007A08C->mode != 0) {
            D_800B6EA0 = 0;
            D_8007A080 -= around;
        }
        D_8007A08C->mode = 0;
    }

    /* around, the shorter way */
    D_8007A080 &= 0xFFF;
    if (ABS(D_8007A080 - D_800B6E10.y) > 0x800) {
        if (D_8007A080 < 0x400 || D_800B6E10.y > 0xC00) {
            D_8007A080 += 0x1000;
        } else if (D_8007A080 > 0xC00 || D_800B6E10.y < 0x400) {
            D_800B6E10.y += 0x1000;
        }
        D_8007A080 = NEARER(D_800B6E68, D_8007A080, D_800B6E10.y) & 0xFFF;
        D_800B6E10.y &= 0xFFF;
    } else {
        D_8007A080 = NEARER(D_800B6E68, D_8007A080, D_800B6E10.y);
    }

    /* its place */
    d.x = D_800B6E20.x - D_8007A08C->offset.x;
    d.y = D_800B6E20.y - D_8007A08C->offset.y;
    d.z = D_800B6E20.z - D_8007A08C->offset.z;
    far = SquareRoot0(d.x * d.x + d.y * d.y + d.z * d.z);
    if (far > 256) {
        D_800B6DF8 = 1;
    }
    if (jumps) {
        D_800B6DF8 = 0;
        COPY_XYZ(D_8007A08C->offset, D_800B6E20);
        D_8007A080 = D_800B6E10.y;
        D_8007A08C->unk1C[0] = D_800B6E10.x;
    } else if (D_800B6DF8 == 0 && far < 51) {
        COPY_XYZ(D_8007A08C->offset, D_800B6E20);
    } else {
        func_800236D0(); /* (does nothing) */
        d.x = NEARER(D_800B6E9C, D_8007A08C->offset.x, D_800B6E20.x);
        d.y = NEARER(D_800B6E9C, D_8007A08C->offset.y, D_800B6E20.y);
        d.z = NEARER(D_800B6E9C, D_8007A08C->offset.z, D_800B6E20.z);
        COPY_XYZ(D_8007A08C->offset, d);
        if (far < 2) {
            D_800B6DF8 = 0;
        }
    }

    /* what it looks at has turned: half of the way in a frame */
    angle = around + D_8007A080;
    if (D_800B6EA0 != 0) {
        s32 to = angle & 0xFFF;
        angle = D_8007A08C->unk1C[1];
        if (D_800B6EA0 > 0) {
            if (angle > 0xC00 && to < 0x400) {
                angle -= 0x1000;
            }
        } else if (angle < 0x400 && to > 0xC00) {
            angle += 0x1000;
        }
        angle = NEARER(0x800, angle, to);
    }
    D_8007A08C->unk1C[1] = angle & 0xFFF;
    if (D_800B6DFC != 0) {
        D_800B6DFC--;
    }
    if (D_8007A088 != NULL && (D_8007A088->flags & CAMERA_FAST)) {
        D_800B6E9C = 0x666;
        D_800B6E68 = 0x666;
        D_800B6E90 = 0x666;
    } else {
        D_800B6E9C = 0xD55;
        D_800B6E68 = 0xF5C;
        D_800B6E90 = 0xF5C;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_8002995C);
#else
/* it is this one of the level's from now on, */
void func_8002995C(s32 number) {
    D_800B6E00 = 1;
    D_800B6E04 = number;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80029974);
#else
/* until here */
void func_80029974(void) {
    D_800B6E00 = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_80029980);
#else
/* one of the level's gets another place */
void func_80029980(s32 number, s32 flags, SVec* offset, SVec* turn) {
    LevelCamera* c = &D_8009A9A0->cameras[number];
    c->flags = flags;
    c->up = turn->x;
    c->around = turn->y;
    c->x = offset->x;
    c->y = offset->y;
    c->z = offset->z;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object2", func_800299E8);
#else
s32 func_800299E8(s32 k, s32 v, s32 to) {
    return NEARER(k, v, to);
}
#endif
