#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "actor.h"
#include "menu.h"
#include "player.h"
#include "shot.h"
#include "talk.h"
#include "task.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004833C);
#else
/* What who is played does: his states (Player.state), most with a function that begins it and one for each frame. */
#define COPY_XYZ(TO, FROM) ((TO).x = (FROM).x, (TO).y = (FROM).y, (TO).z = (FROM).z)
/* he stands on something that has one of these flags */
#define ON_FACE(PLAYER, FLAGS) \
    ((PLAYER)->hero.under.face != 0 && (FACE_FLAGS((PLAYER)->hero.under.face) & (FLAGS)))
/* what is heard and seen of his moves (level.c) */
#define MOVE_WALK 1
#define MOVE_RUN 2
#define MOVE_LAND 3
#define MOVE_BACK 4
#define MOVE_SWIM 6
#define MOVE_SLIDE 7
#define MOVE_FLOAT 8
#define MOVE_FLOAT_TURN 9
#define MOVE_SWIM_BACK 10
#define MOVE_PUSH 11
void func_8004FCE8(s32 move, s32 boots, Body* body);
extern s32 D_8007A788[4]; /* 1: the Queen, whose steps sound another way */
/* his animations: what they are for, as the functions here have them (those by his weapon: PlayerAnims) */
enum {
    ANIM_SIDLE_LEFT = 18,
    ANIM_SIDLE_RIGHT,
    ANIM_JUMP,
    ANIM_JUMP_2,         /* the same with the other foot */
    ANIM_FALL,
    ANIM_LAND_HARD,
    ANIM_SLIDE,
    ANIM_DIE,
    ANIM_DIE_WALL,       /* (no room to fall) */
    ANIM_DIE_WATER,
    ANIM_DIE_FAILED = 42,
    ANIM_PUSH = 47,
    ANIM_PULL,
    ANIM_HANG = 51,
    ANIM_HANG_MOVE,
    ANIM_CLIMB,
    ANIM_GUN,
    ANIM_GUN_TAKE = 56,
    ANIM_ROLL = 63,
    ANIM_SWIM_FALL,      /* he falls into the water */
    ANIM_SWIM_LEFT = 66,
    ANIM_SWIM_RIGHT,
    ANIM_SWIM_STAY,
    ANIM_SWIM,
    ANIM_SWIM_BACK,
    ANIM_BLOW_MIDAIR = 85,
    ANIM_FLIP_BACK = 88,
    ANIM_FLIP
};
s32 func_80029FC4(Body* b, s32 n, s32 how);
#define ANIM_AT_ONCE 2
#define ANIM_BLENDS 4
AnimTrack* func_8002A510(Body* b, s32 second);
static void move_effects(Player* p, s32 move) {
    func_8004FCE8(move, D_8007A788[p->who], p->body);
}
static s32 anim_marks(Player* p, s32 marks) {
    return func_8002A510(p->body, 0)->marks & marks;
}
/* the camera looks at this place from now on, not at him */
void func_8004833C(SVec* at) {
    Player* p = D_8007A7A8;
    COPY_XYZ(p->cameraAt, *at);
    p->cameraStays = 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004837C);
#else
void func_8004586C(s32 most, s32 mostBack); /* how fast he can go: now, */
void func_80045AF4(s32 most, s32 mostBack, s32 step); /* or nearer to that */
/* he stands */
void func_8004837C(void) {
    D_8007A7A8->state = STATE_STAND;
    func_8004586C(512, 256);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_800483B4);
#else
/* stands, walks, runs */
void func_800483B4(void) {
    Player* p = D_8007A7A8;
    if ((D_80086814 & ACTION_RUN) && (p->stick & STICK_FORWARD) && p->weapon != 4) {
        move_effects(p, MOVE_RUN);
        if (p->anim != p->anims->runs) {
            func_80029FC4(p->body, p->anims->runs, ANIM_BLENDS);
        }
        func_80045AF4(896, 256, 64);
    } else if (p->speed != 0) {
        if (p->stick & STICK_FORWARD) {
            move_effects(p, MOVE_WALK);
            if (p->anim != p->anims->walks) {
                func_80029FC4(p->body, p->anims->walks, ANIM_BLENDS);
            }
        } else if (p->stick & STICK_BACK) {
            move_effects(p, MOVE_BACK);
            if (p->anim != p->anims->back) {
                func_80029FC4(p->body, p->anims->back, ANIM_BLENDS);
            }
        }
        func_80045AF4(512, 256, 64);
    } else if (p->anim < p->anims->stands[0] || p->anim > p->anims->stands[2]) {
        func_80029FC4(p->body, p->anims->stands[0], ANIM_BLENDS);
    } else if (anim_marks(p, MARK_ENDED)) {
        if (p->anim != p->anims->stands[0]) {
            func_80029FC4(p->body, p->anims->stands[0], ANIM_BLENDS);
        } else if (rand() % 15 < 3) {
            func_80029FC4(p->body, p->anims->stands[rand() % 3], ANIM_BLENDS);
        } else {
            func_8002A510(p->body, 0)->marks &= ~MARK_ENDED;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80048674);
#else
void func_8002ECE8(s32 id, s32 flags); /* a sound */
void func_800462E4(void);              /* nextWeapon is in his hand */
/* he is in the water */
void func_80048674(void) {
    Player* p = D_8007A7A8;
    if (p->state == STATE_SWIM) {
        return;
    }
    p->state = STATE_SWIM;
    func_8004586C(384, 192);
    /* (that is never so: the state has just changed) */
    if (p->state == STATE_FALL) {
        move_effects(p, MOVE_LAND);
        func_80029FC4(p->body, ANIM_SWIM_FALL, ANIM_BLENDS);
    } else {
        func_8002ECE8(0x813C, 0);
    }
    if (p->weapon != p->nextWeapon || p->weapon != 0) {
        p->nextWeapon = 0;
        func_800462E4();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80048744);
#else
s32 func_80048038(void); /* is the water so deep that he swims? */
s32 func_800480AC(void); /* is there an edge before him that he can climb on? */
void func_80049D00(void);
void func_8004A4F8(s32 anim, s32 up, s32 gravity, s32 speed, s32 around);
extern s32 D_800B6AC8;   /* how high the water is */
static void anim_if_other(Player* p, s32 n) {
    if (p->body->anim != n) {
        func_80029FC4(p->body, n, ANIM_BLENDS);
    }
}
void func_80048744(void) {
    Player* p = D_8007A7A8;
    if (ON_FACE(p, FACE_WATER_END)) {
        func_80049D00();
        p->gravity = 5120;
        p->up = 0;
        return;
    }
    p->at.z = D_800B6AC8 - 184;
    p->hero.lit = func_80048038();
    if (p->hero.lit == 0) {
        func_8004837C();
        return;
    }
    if (func_800480AC()) {
        if (IS_JEDI(p)) {
            func_8004A4F8(ANIM_CLIMB, 2048, 5120, 256, p->around);
        } else {
            func_8004A4F8(ANIM_CLIMB, 320, 256, 102, p->around);
        }
        p->hero.lit = 0;
        return;
    }
    if (p->anim >= ANIM_SWIM_FALL && p->anim < ANIM_SWIM_LEFT && !anim_marks(p, MARK_ENDED)) {
        return;
    }
    if (p->speed != 0 || (p->stick & (STICK_FORWARD | STICK_BACK))) {
        if (p->stick & STICK_FORWARD) {
            move_effects(p, MOVE_SWIM);
            anim_if_other(p, ANIM_SWIM);
        } else {
            move_effects(p, MOVE_SWIM_BACK);
            anim_if_other(p, ANIM_SWIM_BACK);
        }
    } else if (p->stick & STICK_LEFT) {
        /* (the other way round here) */
        move_effects(p, MOVE_FLOAT_TURN);
        anim_if_other(p, ANIM_SWIM_RIGHT);
    } else if (p->stick & STICK_RIGHT) {
        move_effects(p, MOVE_FLOAT_TURN);
        anim_if_other(p, ANIM_SWIM_LEFT);
    } else {
        move_effects(p, MOVE_FLOAT);
        anim_if_other(p, ANIM_SWIM_STAY);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80048A78);
#else
void func_80048A78(void) {
    Player* p = D_8007A7A8;
    p->state = STATE_SLIDE;
    func_8004586C(1024, 1024);
    func_80029FC4(p->body, ANIM_SLIDE, ANIM_BLENDS);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80048AC8);
#else
void func_80049910(void);
void func_80049A8C(void);
void func_800435EC(void);                         /* nothing more in this frame */
s32 func_8006031C(s32 x, s32 y, s32 z, SVec* to); /* the same direction, 4096 long; how long it was */
/* down a slope, always as fast */
void func_80048AC8(void) {
    Player* p = D_8007A7A8;
    if (D_80086814 & ACTION_JUMP) {
        if (IS_JEDI(p)) {
            func_80049A8C();
        } else {
            func_80049910();
        }
    }
    if (ON_FACE(p, FACE_SLIDES)) {
        SVec* normal = &p->hero.under.normal;
        p->step.x = (normal->x * 614 >> 12) * p->time >> 12;
        p->step.y = (normal->y * 614 >> 12) * p->time >> 12;
        p->to.x = p->at.x + p->step.x;
        p->to.y = p->at.y + p->step.y;
        p->to.z = p->at.z + p->step.z;
        COPY_XYZ(p->way, p->step);
        func_8006031C(p->way.x, p->way.y, p->way.z, &p->way);
        move_effects(p, MOVE_SLIDE);
        p->moves = 1;
    } else {
        func_8004837C();
        func_800435EC();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80048CCC);
#else
/* The blows; each can be followed by another one */
typedef struct {
    /* 0x00 */ s32 anim;
    /* 0x04 */ s32 next;
    /* 0x08 */ s32 bone;   /* the kind of the one that hits, */
    /* 0x0C */ s32 reach;  /* how thick it is, */
    /* 0x10 */ s32 weapon; /* and what it does (Body) */
    /* 0x14 */ s32 unk14;  /* 1 to 3: how it is blocked (func_800470C4) */
    /* 0x18 */ s32 speed;  /* he goes that fast */
    /* 0x1C */ s32 chain;  /* CHAIN_: how the next one is reached */
} Strike; /* size = 0x20 */
SIZE(Strike, 0x20);
#define CHAIN_STAND 1   /* the button is down at the end: and the stick not forward, nor back, */
#define CHAIN_FORWARD 2 /* or it is forward, */
#define CHAIN_BACK 5    /* or back; */
#define CHAIN_PRESSED 3 /* or the button was let go not long before the animation's key: and the stick is not forward, */
#define CHAIN_PRESSED_FORWARD 4 /* or it is */
extern Strike D_8007A378[28];
void func_800494B8(s32 n);
s32 func_80046BCC(void); /* does he block a shot that comes, */
s32 func_800470C4(void); /* or a blow? */
/* a new blow with the lightsaber; 0: not now */
s32 func_80048CCC(void) {
    Player* p = D_8007A7A8;
    if (p->action != NULL) {
        return 0;
    }
    if (p->state == STATE_FALL) {
        func_800494B8(22);
    } else {
        if ((p->stick & STICK_BACK) && func_800470C4() == 1) {
            return 0;
        }
        if (func_80046BCC() == 1) {
            return 0;
        }
        if (p->speed >= 640) {
            func_800494B8(23);
        } else if (p->attackHolds != 0) {
            /* the button is held */
            if (p->attackHolds < 409) {
                return 0;
            }
            if (p->stick & STICK_FORWARD) {
                func_800494B8(9);
            } else if (p->stick & STICK_BACK) {
                func_800494B8(18);
            } else {
                func_800494B8(6);
            }
        } else {
            if (p->attackHeld >= 409) {
                return 0;
            }
            if (p->stick & STICK_FORWARD) {
                func_800494B8(15);
            } else if (p->stick & STICK_BACK) {
                func_800494B8(18);
            } else {
                func_800494B8(12);
            }
        }
    }
    p->state = STATE_SABRE_ATTACK;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80048E4C);
#else
void func_8004930C(void);
void func_8004B63C(void);
void func_80048E4C(void) {
    enum { GOES_ON, NEXT, ANOTHER, ENDS } then = GOES_ON;
    Player* p = D_8007A7A8;
    func_8004930C();
    func_80045AF4(D_8007A378[p->strike].speed, 0, 64);
    if (anim_marks(p, MARK_ENDED)) {
        then = ENDS;
        if (D_80086814 & ACTION_ATTACK) {
            then = ANOTHER;
            switch (D_8007A378[p->strike].chain) {
            case CHAIN_STAND:
                if (!(p->stick & (STICK_FORWARD | STICK_BACK))) {
                    then = NEXT;
                }
                break;
            case CHAIN_FORWARD:
                if (p->stick & STICK_FORWARD) {
                    then = NEXT;
                }
                break;
            case CHAIN_BACK:
                if (p->stick & STICK_BACK) {
                    then = NEXT;
                }
                break;
            }
        }
    }
    if (anim_marks(p, MARK_PASSED)) {
        then = ENDS;
        if (p->attackIdle > 0 && p->attackIdle < 1638) {
            switch (D_8007A378[p->strike].chain) {
            case CHAIN_PRESSED:
                if (!(p->stick & STICK_FORWARD)) {
                    then = NEXT;
                }
                break;
            case CHAIN_PRESSED_FORWARD:
                if (p->stick & STICK_FORWARD) {
                    then = NEXT;
                }
                break;
            }
        }
    }
    if (then == NEXT) {
        if (((p->stick & STICK_BACK) && func_800470C4() == 1) || func_80046BCC() == 1) {
            then = ENDS;
        } else if ((p->stick & STICK_RIGHT) && p->rightTime > 2048) {
            func_800494B8(20);
        } else if ((p->stick & STICK_LEFT) && p->leftTime > 2048) {
            func_800494B8(21);
        } else {
            func_800494B8(D_8007A378[p->strike].next);
        }
    }
    if (then == ANOTHER && !func_80048CCC()) {
        then = ENDS;
    }
    if (then == ENDS) {
        func_8004B63C();
        func_8004837C();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004913C);
#else
/* Panaka's blows, with his hands */
void func_8004913C(void) {
    Player* p = D_8007A7A8;
    if (p->action == NULL) {
        p->state = STATE_PANAKA_ATTACK;
        func_800494B8(p->stick & STICK_FORWARD ? 3 : 0);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80049198);
#else
void func_80049198(void) {
    Player* p = D_8007A7A8;
    if (ON_FACE(p, FACE_SLIDES)) {
        func_8004B63C();
        func_8004837C();
    }
    func_8004930C();
    func_80045AF4(D_8007A378[p->strike].speed, 0, 64);
    if (!anim_marks(p, MARK_ENDED)) {
        return;
    }
    if (D_80086814 & ACTION_ATTACK) {
        if (D_8007A378[p->strike].chain == CHAIN_STAND) {
            func_800494B8(p->stick & STICK_FORWARD ? 3 : D_8007A378[p->strike].next);
        } else {
            func_800494B8(p->stick & STICK_FORWARD ? D_8007A378[p->strike].next : 0);
        }
    } else {
        func_8004B63C();
        func_8004837C();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004930C);
#else
s32 func_8002B5F0(Body* b, s32 bone, SVec* at); /* where a bone is */
s32 func_80057418(SVec* from, SVec* to, s32 radius, s32 radius2, s32 e, s32 f, s32 g); /* the face that is hit; 0 */
void func_8004BA4C(s32 cry);
void func_8004BACC(SVec* at);
void func_8004EB80(s32 unused, s32 x, s32 y, s32 z, s32 what); /* what is seen where something is hit */
void func_80010BEC(u32 vibration);
/* does what he strikes with hit the level? That throws him back */
void func_8004930C(void) {
    Player* p = D_8007A7A8;
    SVec at;
    func_8002B5F0(p->body, p->strikeBone, &at);
    if ((p->strikeAt.x != 0 || p->strikeAt.y != 0 || p->strikeAt.z != 0) &&
        func_80057418(&p->strikeAt, &at, 0, D_8007A378[p->strike].reach, 19, 2, 1)) {
        s32 s = func_80084ADC((p->around + 2048) & 0xFFF);
        s32 c = func_80084AD8((p->around + 2048) & 0xFFF);
        p->pushed.x += -s * 256 >> 12;
        p->pushed.y += c * 256 >> 12;
        if (IS_JEDI(p)) {
            func_8004BA4C(1);
            func_8004BACC(&at);
            func_8004EB80(0, at.x, at.y, at.z, 1);
            func_80010BEC(5);
        } else {
            func_8002ECE8(0x814B, 0x200);
        }
    }
    COPY_XYZ(p->strikeAt, at);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_800494B8);
#else
s32 func_8002ABD8(Body* b, s32 kind);           /* the bone of a kind */
s32 func_8002A1A0(Body* b, s32 n, s32 how);     /* an animation at the same time as the other one */
void func_800236C8(Body* b);                    /* (does nothing) */
void func_800494B8(s32 n) {
    Player* p = D_8007A7A8;
    Strike* s = &D_8007A378[n];
    p->strike = n;
    p->strikeBone = func_8002ABD8(p->body, s->bone);
    p->body->part = p->strikeBone;
    p->body->reach = s->reach;
    p->body->unk3C = s->unk14;
    p->body->weapon = s->weapon;
    if (IS_JEDI(p)) {
        p->body->partWhat = 37;
        func_800236C8(p->body);
    } else {
        p->body->partWhat = 33;
    }
    if (s->anim == ANIM_BLOW_MIDAIR) {
        func_8002A1A0(p->body, ANIM_BLOW_MIDAIR, ANIM_BLENDS);
    } else {
        func_80029FC4(p->body, s->anim, ANIM_BLENDS);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80049608);
#else
/* he takes hold of a crate */
void func_80049608(void) {
    Player* p = D_8007A7A8;
    if (p->stick & STICK_FORWARD) {
        func_80029FC4(p->body, ANIM_PUSH, ANIM_BLENDS);
    } else if (p->stick & STICK_BACK) {
        func_80029FC4(p->body, ANIM_PULL, ANIM_BLENDS);
    }
    func_8004586C(0, 0);
    p->speed = 0;
    p->state = STATE_PUSH_BLOCK;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80049688);
#else
s32 func_8005139C(Body* who, s32 n, s32 unused, SVec* move); /* a crate is pushed; 0: it cannot go there, or falls */
/* pushes it, or pulls, as long as the stick is not let go */
void func_80049688(void) {
    Player* p = D_8007A7A8;
    SVec move;
    s32 radius;
    s32 s = func_80084ADC(p->around);
    s32 c = func_80084AD8(p->around);
    move.x = p->time >> 5;
    move.y = p->time >> 5;
    move.z = 0;
    if (p->stick & STICK_FORWARD) {
        if (p->body->anim != ANIM_PUSH) {
            func_80029FC4(p->body, ANIM_PUSH, ANIM_BLENDS);
        }
        move.x = move.x * -s >> 12;
        move.y = move.y * c >> 12;
        radius = 25;
    } else if (p->stick & STICK_BACK) {
        if (p->body->anim != ANIM_PULL) {
            func_80029FC4(p->body, ANIM_PULL, ANIM_BLENDS);
        }
        move.x = move.x * s >> 12;
        move.y = move.y * -c >> 12;
        radius = 65;
    } else {
        func_8004837C();
        return;
    }
    p->moves = 1;
    p->to.x = p->at.x + move.x;
    p->to.y = p->at.y + move.y;
    p->to.z = p->at.z + move.z;
    if (func_80057418(&p->at, &p->to, 128, radius, 3, 2, 1)) {
        p->moves = 0;
        return;
    }
    p->hero.under.crate = func_8005139C(p->body, p->crate, (s32)&p->at, &move);
    if (p->hero.under.crate == 0) {
        func_8004837C();
        return;
    }
    move_effects(p, MOVE_PUSH);
    /* (it may have gone another way) */
    p->to.x = p->at.x + move.x;
    p->to.y = p->at.y + move.y;
    p->to.z = p->at.z + move.z;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80049910);
#else
s32 func_8005765C(SVec* at, s32 up); /* how much room there is above; 0: enough */
extern s32 D_8007A798[4];
/* a jump begins, as fast as there is room for, and with the foot that is in front */
static void jump(Player* p) {
    if (func_8005765C(&p->at, 2048)) {
        p->up = 1228;
        p->lowJump = 1;
    } else {
        p->up = D_8007A798[p->who];
        p->lowJump = 0;
    }
    if ((func_8002A510(p->body, 0)->time / 2) >> 12 < 16) {
        func_80029FC4(p->body, ANIM_JUMP, ANIM_BLENDS);
    } else {
        func_80029FC4(p->body, ANIM_JUMP_2, ANIM_BLENDS);
    }
}
void func_80049910(void) {
    Player* p = D_8007A7A8;
    if (p->jumpWait > 0) {
        return;
    }
    p->state = STATE_JUMP;
    jump(p);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80049A08);
#else
#define GRAVITY 5120
/* up, until he falls */
void func_80049A08(void) {
    Player* p = D_8007A7A8;
    p->up -= p->time * GRAVITY >> 12;
    p->at.z += p->up * p->time >> 12;
    if (p->up < 0) {
        func_80049D00();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80049A8C);
#else
/* the same for a Jedi */
void func_80049A8C(void) {
    Player* p = D_8007A7A8;
    if (p->jumpWait > 0) {
        return;
    }
    p->state = STATE_JEDI_JUMP;
    p->jumpHolds += 4096; /* (this press is not the one for the flip) */
    jump(p);
    func_8004586C(614, 256);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80049BA4);
#else
s32 func_80010BAC(s32 axis); /* how far the stick is to the left (1), up (2): -4096..4096 */
/* the button once more: a flip; the stick back right at the start: one backward */
void func_80049BA4(void) {
    Player* p = D_8007A7A8;
    p->up -= p->time * GRAVITY >> 12;
    if (p->anim >= ANIM_JUMP && p->anim <= ANIM_JUMP_2 && !p->lowJump) {
        if (p->up < 1280 && p->jumpHolds > 0 && p->jumpHolds < 4096) {
            func_80029FC4(p->body, ANIM_FLIP, ANIM_BLENDS);
            p->anim = ANIM_FLIP;
        } else if (p->up > 1792 && func_80010BAC(2) < 0) {
            func_80029FC4(p->body, ANIM_FLIP_BACK, ANIM_BLENDS);
            p->speed = -1024;
        }
    }
    p->at.z += p->up * p->time >> 12;
    if (p->up < 0) {
        func_80049D00();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80049D00);
#else
/* he falls; slowly, as long as the flip lasts */
void func_80049D00(void) {
    Player* p = D_8007A7A8;
    if (p->state != STATE_HANG && p->anim != ANIM_FLIP) {
        func_80029FC4(p->body, ANIM_FALL, ANIM_BLENDS);
    }
    if (p->anim != ANIM_FLIP) {
        p->gravity = GRAVITY * 2;
    } else {
        p->gravity = GRAVITY / 4;
    }
    p->state = STATE_FALL;
    p->unk7C = 0;
    p->fallTime = 0;
    p->falls = FALLS_DOWN;
    p->fallen = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_80049DA8);
#else
void func_800573D8(SVec* unused, SVec* normal); /* the normal of the face that was hit last */
void func_80029980(s32 number, s32 flags, SVec* offset, SVec* turn); /* one of the level's cameras gets a place, */
void func_8002995C(s32 number);                 /* and is used from now on, */
void func_80029974(void);                       /* until here */
#define CAMERA_OWN 13
extern SVec D_8007A238, D_8007A240, D_8007A248, D_8007A250;
void func_8004ACF0(s32 death);
void func_800435C0(PlayerFunc last);            /* this, and nothing more in this frame */
void func_8002B884(Body* b, s32 time, s32 fades); /* the animation at the same time ends */
void func_8004E200(s32 less);                   /* less health */
/* he comes down on the ground */
static void land(Player* p) {
    move_effects(p, MOVE_LAND);
    p->speed = 0;
    p->at.z += p->hero.under.nearest;
    if (func_80048038()) {
        func_80048674();
    } else if (p->fallen >= 1332) {
        p->to.z += p->hero.under.distance;
        func_8004ACF0(DEATH_FALL);
    } else if (ON_FACE(p, FACE_SLIDES)) {
        p->jumpWait = 1638;
        func_800435C0(FN(80048A78));
    } else if (p->airStrike == 2) {
        func_8002B884(p->body, 0, 0);
        p->action = NULL;
        p->airStrike = 0;
        func_80048CCC();
    } else if (p->up < -2816) {
        func_8004586C(256, 128);
        if (p->fallen > 896 && !IS_JEDI(p)) {
            func_8004E200(10);
        }
        func_80029FC4(p->body, ANIM_LAND_HARD, ANIM_BLENDS);
        p->falls = FALLS_DOWN_HARD;
    } else {
        p->jumpWait = 819;
        func_8004837C();
    }
}
void func_80049DA8(void) {
    Player* p = D_8007A7A8;
    if (p->anim == ANIM_FLIP && anim_marks(p, MARK_ENDED)) {
        p->gravity = GRAVITY * 2;
        func_80029FC4(p->body, ANIM_FALL, ANIM_BLENDS);
    }
    if (p->falls == FALLS_DOWN && !func_80048038() && p->fallen > 2048) {
        /* too far: the camera looks after him from up here */
        p->falls = FALLS_TOO_FAR;
        p->fallTime = 4096;
        func_80029980(CAMERA_OWN, 0, &D_8007A238, &D_8007A240);
        func_8002995C(CAMERA_OWN);
        func_8004833C(&p->at);
        p->cameraAt.z += 1280;
    }
    if (p->falls == FALLS_DOWN_HARD) {
        if (anim_marks(p, MARK_ENDED)) {
            func_8004837C();
        }
        return;
    }
    if (p->falls == FALLS_TOO_FAR) {
        p->turns = 0;
        p->fallTime -= p->time;
        if (p->fallTime <= 0) {
            p->at.z += p->hero.under.nearest;
            func_8004ACF0(DEATH_DEPTH);
        }
    } else {
        s32 ground = p->hero.under.nearest;
        s32 hit;
        if ((ABS(ground) < 64 || ground > 0) && ground != FAR_AWAY) {
            if (!ON_FACE(p, FACE_NO_STAND)) {
                land(p);
                return;
            }
            if (ground > 0) {
                p->at.z += ground;
            }
        }
        /* away from a wall he touches, */
        hit = func_80057418(&p->at, &p->at, 0, 51, 3, 2, 0);
        if (hit != 0) {
            SVec normal, to;
            func_800573D8(&normal, &normal);
            if (normal.z < 1228 && !(FACE_FLAGS(hit) & FACE_CRATE)) {
                to.x = p->at.x - ((p->up * p->time >> 12) * (normal.x * 4096 / 14336) >> 12);
                to.y = p->at.y - ((p->up * p->time >> 12) * (normal.y * 4096 / 14336) >> 12);
                to.z = p->at.z;
                if (func_80057418(&p->at, &to, 128, 65, 3, 2, 1) == 0) {
                    p->at.x = to.x;
                    p->at.y = to.y;
                }
            }
        }
        /* and down from what is too steep */
        if (ON_FACE(p, FACE_NO_STAND)) {
            SVec* normal = &p->hero.under.normal;
            if (p->hero.under.nearest > -128) {
                p->at.x -= (p->up * p->time >> 12) * (normal->x * 4096 / 6144) >> 12;
                p->at.y -= (p->up * p->time >> 12) * (normal->y * 4096 / 6144) >> 12;
            }
            p->fallen = 0;
            if (p->up < -2560) {
                p->up = -2560;
            }
        }
    }
    if (p->up < -10239) {
        p->fallen = 2049;
    } else {
        p->up -= p->gravity * p->time >> 12;
        p->at.z += p->up * p->time >> 12;
        p->fallen -= p->up * p->time >> 12;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004A4F8);
#else
/* a jump that he cannot steer: up on an edge, over something */
void func_8004A4F8(s32 anim, s32 up, s32 gravity, s32 speed, s32 around) {
    Player* p = D_8007A7A8;
    s32 s, c;
    p->state = STATE_FIXED_JUMP;
    p->gravity = gravity;
    p->turns = 0;
    p->gain = 0;
    around &= 0xFFF;
    s = func_80084ADC(around);
    c = func_80084AD8(around);
    p->jump.x = speed * -s >> 12;
    p->jump.y = speed * c >> 12;
    p->jump.z = up;
    func_80029FC4(p->body, anim, ANIM_BLENDS);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004A5D8);
#else
void func_8004A5D8(void) {
    Player* p = D_8007A7A8;
    p->jump.z -= p->gravity * p->time >> 12;
    p->at.x += p->jump.x * p->time >> 12;
    p->at.y += p->jump.y * p->time >> 12;
    p->at.z += p->jump.z * p->time >> 12;
    if (anim_marks(p, MARK_ENDED)) {
        func_80049D00();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004A6B8);
#else
/* he has got hold of an edge */
void func_8004A6B8(void) {
    Player* p = D_8007A7A8;
    p->state = STATE_HANG;
    p->unk7C = 0;
    func_80029FC4(p->body, ANIM_HANG, ANIM_BLENDS);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004A700);
#else
void func_8004B594(SVec* to, SVec* from, s32 ahead, s32 around);
/* the first edge of the level's on the way from `at` to `to`, and where (`edge`); how it lies (an angle), or NO_EDGE.
 * (It reads $s4: config/unset_regs.us.txt) */
s32 func_80057738(SVec* at, SVec* to, SVec* edge, s32 radius, s32 e, s32 around, s32 most);
#define NO_EDGE 0x7FFFFFFF
#define EDGE_HEIGHT 243    /* so far the edge is above him, */
extern s32 D_8007A6F8[4];  /* and so far he is from it */
/* hangs: along the edge, up on it, or down */
void func_8004A700(void) {
    Player* p = D_8007A7A8;
    s32 side = func_80010BAC(1);
    SVec from, to, edge;
    if (side != 0) {
        s32 s, c;
        if (p->body->anim != ANIM_HANG_MOVE) {
            func_80029FC4(p->body, ANIM_HANG_MOVE, ANIM_BLENDS);
        } else if (anim_marks(p, MARK_PASSED)) {
            func_80029FC4(p->body, ANIM_HANG_MOVE, ANIM_AT_ONCE);
        }
        COPY_XYZ(p->to, p->at);
        s = func_80084ADC(p->around - 1024);
        c = func_80084AD8(p->around - 1024);
        p->to.x -= side * (-s * 5 >> 12) >> 12;
        p->to.y -= side * (c * 5 >> 12) >> 12;
        func_8004B594(&from, &p->at, 51, p->around);
        func_8004B594(&to, &p->to, 51, p->around);
        if (func_80057418(&from, &to, 294, 12, 1, 2, 1) == 0) {
            s32 around;
            to.z += EDGE_HEIGHT;
            around = func_80057738(&p->to, &to, &edge, 128, 51, p->around, 910);
            if (around != NO_EDGE) {
                COPY_XYZ(p->at, edge);
                p->around = around;
                s = func_80084ADC(p->around);
                c = func_80084AD8(p->around);
                p->at.x -= D_8007A6F8[p->who] * -s >> 12;
                p->at.y -= D_8007A6F8[p->who] * c >> 12;
                p->at.z -= EDGE_HEIGHT;
            }
        }
    }
    if ((D_80086814 & ACTION_USE) || p->hurt > 0) {
        func_80049D00();
        p->at.z -= 128;
        p->to.z -= 128;
    }
    if (D_80086814 & ACTION_JUMP) {
        func_8004B594(&from, &p->at, IS_JEDI(p) ? 128 : 51, p->around);
        if (func_80057418(&p->at, &from, 384, 65, 1, 2, 1) == 0) {
            if (IS_JEDI(p)) {
                func_8004A4F8(ANIM_CLIMB, 2048, 5120, 256, p->around);
            } else {
                func_8004A4F8(ANIM_CLIMB, 384, 256, 38, p->around);
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004AB14);
#else
/* a leap to one side, or a roll */
void func_8004AB14(s32 anim) {
    Player* p = D_8007A7A8;
    s32 speed = 384;
    s32 around, s, c;
    if (p->unk12C != 0 || p->jumpWait > 0) {
        return;
    }
    p->turns = 0;
    p->gain = 0;
    p->state = STATE_SIDLE;
    if (anim == ANIM_ROLL) {
        func_80029FC4(p->body, ANIM_ROLL, ANIM_BLENDS);
        around = p->around;
        if (p->stick & STICK_BACK) {
            around += 2048;
        }
        if (!IS_JEDI(p)) {
            speed = 0;
        }
    } else if (anim == ANIM_SIDLE_LEFT) {
        around = p->around + 1024;
    } else {
        around = p->around - 1024;
    }
    around &= 0xFFF;
    s = func_80084ADC(around);
    c = func_80084AD8(around);
    p->jump.x = speed * -s >> 12;
    p->jump.y = speed * c >> 12;
    func_80029FC4(p->body, anim, ANIM_BLENDS);
    func_800435EC();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004AC80);
#else
void func_8004AC80(void) {
    Player* p = D_8007A7A8;
    if (anim_marks(p, MARK_ENDED)) {
        func_80029FC4(p->body, p->anims->stands[0], ANIM_AT_ONCE);
        p->jumpWait = 204;
        func_8004837C();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004ACF0);
#else
void func_8004E1DC(s32 health);
void func_80013408(s32 id); /* the music ends (func_8001337C begins some) */
void func_8001337C(s32 id);
#define MUSIC_DEATH 131
void func_8002F340(Skeleton* s); /* it comes apart */
extern s32 D_800B88C4; /* how often he has died (level.c) */
extern s32 D_8007A718[4], D_8007A728[4]; /* the sounds of that; of his pieces */
/* he dies */
void func_8004ACF0(s32 death) {
    Player* p = D_8007A7A8;
    SVec at;
    D_800B7790->touched = NULL;
    p->dead = 1;
    func_8004E1DC(0);
    D_800B88C4++;
    func_80013408(-1);
    func_8001337C(MUSIC_DEATH);
    p->moves = 0;
    p->state = STATE_DEATH;
    p->death = death;
    p->body->flags &= ~2;
    switch (p->death) {
    case DEATH_HEALTH:
    case DEATH_FALL:
        func_8002E4F0(0, D_8007A718[p->who], NULL, NULL, SND_FIXED | 4);
        if (ON_FACE(p, FACE_WATER)) {
            func_80029FC4(p->body, ANIM_DIE_WATER, ANIM_BLENDS);
        } else {
            func_8004B594(&at, &p->at, 256, p->around);
            if (func_80057418(&p->at, &at, 128, 65, 19, 2, 1)) {
                func_80029FC4(p->body, ANIM_DIE_WALL, ANIM_BLENDS);
            } else {
                func_80029FC4(p->body, ANIM_DIE, ANIM_BLENDS);
            }
        }
        break;
    case DEATH_PIECES:
        func_8002E4F0(0, D_8007A718[p->who], NULL, NULL, SND_FIXED | 4);
        func_8002F340(p->body->skeleton);
        p->deathTime = 8192;
        func_8002E4F0(0, D_8007A728[p->who], NULL, &p->at.x, SND_FIXED | 4);
        break;
    case DEATH_DEPTH:
        func_8002E4F0(0, D_8007A718[p->who], NULL, NULL, SND_FIXED | 4);
        break;
    case DEATH_FAILED:
        func_80029FC4(p->body, ANIM_DIE_FAILED, ANIM_BLENDS);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004AF88);
#else
extern s32 D_800B6AD8; /* how the level is: */
#define OVER_LOST 5
/* is dead: when that has been seen, the level is over */
void func_8004AF88(void) {
    Player* p = D_8007A7A8;
    p->at.z += p->hero.under.distance;
    if (p->deathTime > 0) {
        p->deathTime -= p->time;
    }
    switch (p->death) {
    case DEATH_HEALTH:
    case DEATH_FALL:
        if (anim_marks(p, MARK_ENDED)) {
            D_800B6AD8 = OVER_LOST;
            p->death = DEATH_OVER;
        }
        break;
    case DEATH_DEPTH:
        D_800B6AD8 = OVER_LOST;
        p->death = DEATH_OVER;
        break;
    case DEATH_PIECES:
        if (p->deathTime <= 0) {
            D_800B6AD8 = OVER_LOST;
            p->death = DEATH_OVER;
        }
        break;
    case DEATH_FAILED:
        if (anim_marks(p, MARK_ENDED)) {
            p->death = DEATH_OVER;
        }
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004B0BC);
#else
void func_80030FA8(Actor* actor); /* he does nothing any more, */
void func_80030FC4(Actor* actor); /* and is as he was before */
Actor* func_80030FE0(s32 n);      /* who has come from the level's nth spawn */
void func_8004B6C0(SVec* at, s32 around, s32 time);
/* the bones of a gun, by their kinds: */
#define GUN_TURNS 24
#define GUN_SEAT 25      /* he stands there; */
#define GUN_BARREL_1 26
#define GUN_BARREL_2 27
/* he takes a gun that stands in the level (an actor's body), */
void func_8004B0BC(Body* gun) {
    Player* p = D_8007A7A8;
    SVec at;
    p->gun = gun;
    p->state = STATE_TRIPOD_GUN;
    p->gunWait = 4096;
    p->moves = 0;
    p->gunShotWait = 0;
    p->gunUp = 0;
    p->gunAround = 0;
    p->gunAngle = p->gun->angles.y;
    p->gunBone = func_8002ABD8(p->gun, GUN_TURNS);
    func_80029980(CAMERA_OWN, 0, &D_8007A248, &D_8007A250);
    func_8002995C(CAMERA_OWN);
    func_80030FA8(p->gun->actor);
    p->gunActor = p->gun->actor->number;
    func_8002B5F0(p->gun, func_8002ABD8(p->gun, GUN_SEAT), &at);
    func_8004B6C0(&at, p->gun->angles.y, 2048);
    func_80029FC4(p->body, ANIM_GUN_TAKE, ANIM_BLENDS);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004B1F8);
#else
#define SHOT_TRIPOD_GUN 22
#define GUN_TURN_MOST 454 /* to each side, up, down */
void func_8004B858(void);
s32 func_8002B7B4(Body* b, u32 bone, s32 angle); /* a bone is turned: around, */
s32 func_8002B840(Body* b, u32 bone, s32 angle); /* up */
extern s32* D_800B2F10; /* what he has: the first is his health (hud.c) */
/* and fires it, until he goes or is dead */
void func_8004B1F8(void) {
    Player* p = D_8007A7A8;
    SVec at;
    s32 stick;
    if (p->gun == NULL) {
        /* (a saved game has only the number) */
        p->gun = func_80030FE0(p->gunActor)->body;
    }
    if (p->body->anim == ANIM_GUN_TAKE) {
        func_8004B858();
        if (anim_marks(p, MARK_ENDED)) {
            func_80029FC4(p->body, ANIM_GUN, ANIM_BLENDS);
        }
    }
    if (p->gunShotWait > 0) {
        p->gunShotWait -= p->time;
    } else if (D_80086814 & ACTION_ATTACK) {
        func_8002B5F0(p->gun, func_8002ABD8(p->gun, GUN_BARREL_2), &at);
        func_80024D1C(SHOT_TRIPOD_GUN, &at, p->gunUp, p->gunAround + p->gunAngle, BODY_PLAYER);
        func_8002B5F0(p->gun, func_8002ABD8(p->gun, GUN_BARREL_1), &at);
        func_80024D1C(SHOT_TRIPOD_GUN, &at, p->gunUp, p->gunAround + p->gunAngle, BODY_PLAYER);
        p->gunShotWait = ((rand() & 0xFFF) * 614 >> 12) + 409;
    }
    stick = func_80010BAC(1);
    if (stick != 0) {
        s32 turn = (stick * p->time >> 12) * 71 >> 10;
        if ((turn < 0 && p->gunAround >= -GUN_TURN_MOST) || (turn > 0 && p->gunAround <= GUN_TURN_MOST)) {
            p->gunAround += turn;
        }
    }
    stick = func_80010BAC(2);
    if (stick != 0) {
        s32 turn = (stick * p->time >> 12) * 71 >> 10;
        if ((turn > 0 && p->gunUp >= -GUN_TURN_MOST) || (turn < 0 && p->gunUp <= GUN_TURN_MOST)) {
            p->gunUp -= turn;
        }
    }
    func_8002B7B4(p->gun, p->gunBone, p->gunAround);
    func_8002B840(p->gun, p->gunBone, p->gunUp);
    if (((D_80086814 & ACTION_USE) || *D_800B2F10 <= 0) && p->gunWait <= 0) {
        func_80030FC4(p->gun->actor);
        func_80029974();
        p->gunWait = 4096;
        p->pushed.z = 0;
        p->pushed.y = 0;
        p->pushed.x = 0;
        func_8004837C();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004B594);
#else
/* a place so far ahead of another one */
void func_8004B594(SVec* to, SVec* from, s32 ahead, s32 around) {
    s32 s, c;
    COPY_XYZ(*to, *from);
    s = func_80084ADC(around);
    c = func_80084AD8(around);
    to->x += ahead * -s >> 12;
    to->y += ahead * c >> 12;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004B63C);
#else
#define WEAPON_NONE 41
void func_800236C0(Body* b); /* (does nothing) */
/* his blow is over: nothing of him hits any more */
void func_8004B63C(void) {
    Body* body = D_8007A7A8->body;
    body->unk3C = 0;
    body->weapon = WEAPON_NONE;
    body->part = 0;
    body->partWhat = 0;
    body->reach = 0;
    func_800236C0(body);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004B6C0);
#else
s32 func_80028858(s32 from, s32 to); /* how far it is from one angle to another */
/* he is to be at a place, and look in a direction, after this time: how far that is in a frame */
void func_8004B6C0(SVec* at, s32 around, s32 time) {
    Player* p = D_8007A7A8;
    COPY_XYZ(p->goal, *at);
    p->goalStep.x = at->x - p->at.x;
    p->goalStep.y = at->y - p->at.y;
    p->goalStep.x = p->goalStep.x * (p->time * 4096 / time) >> 12;
    p->goalStep.y = p->goalStep.y * (p->time * 4096 / time) >> 12;
    p->goalAngle = around;
    p->goalAngleStep = func_80028858(p->around, around) * (p->time * 4096 / time) >> 12;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004B858);
#else
/* a frame of that */
void func_8004B858(void) {
    Player* p = D_8007A7A8;
    s32 x = p->goal.x - p->at.x;
    s32 y = p->goal.y - p->at.y;
    s32 far = x * x + y * y;
    s32 step = p->goalStep.x * p->goalStep.x + p->goalStep.y * p->goalStep.y;
    s32 angle;
    if (step >= ABS(far)) {
        p->at.x = p->goal.x;
        p->at.y = p->goal.y;
    } else {
        p->at.x += p->goalStep.x;
        p->at.y += p->goalStep.y;
    }
    angle = p->goalAngle - p->around;
    if (ABS(p->goalAngleStep) >= ABS(angle)) {
        p->around = p->goalAngle;
    } else {
        p->around += p->goalAngleStep;
    }
    p->angles.y = p->around;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004B9D8);
#else
/* where an address is in a list that ends with NULL; -1: it is not */
s32 func_8004B9D8(void** list, void* what) {
    s32 i = 0;
    if (what == NULL) {
        return -1;
    }
    while (list[i] != NULL && list[i] != what) {
        i++;
    }
    return list[i] != NULL ? i : -1;
}
#endif

void func_8004BA44(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004BA4C);
#else
extern s32 D_8007A738[4]; /* the first of three sounds each */
/* he cries out, but not again and again */
void func_8004BA4C(s32 cry) {
    Player* p = D_8007A7A8;
    if (p->groans > 0) {
        return;
    }
    p->groans = 819;
    func_8002ECE8(D_8007A738[cry] + rand() % 3, 0);
}
#endif

void func_8004BACC(SVec* at) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004BAD4);
#else
void func_8004BAD4(SVec* at) {
    func_8004EB80(0, at->x, at->y, at->z, 1);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004BB0C);
#else
/* he is not played for now, a script has him (func_80031E2C); 0: not now: he does something else */
s32 func_8004BB0C(void) {
    Player* p = D_8007A7A8;
    if (p->body == NULL || p->mode == PLAYER_WAITS) {
        return 0;
    }
    if (p->state == STATE_SABRE_ATTACK || p->state == STATE_PANAKA_ATTACK) {
        func_8004B63C();
        func_8004837C();
        func_80029FC4(p->body, p->anims->walks, ANIM_AT_ONCE);
    } else if (p->state != STATE_STAND) {
        return 0;
    }
    if (p->action != NULL) {
        return 0;
    }
    p->modeBefore = p->mode;
    p->mode = PLAYER_WAITS;
    p->saber = -1;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004BBF8);
#else
void func_80044CB4(s32 length); /* the lightsaber's blade: 4096: all of it */
/* and he is played again, from where that has left him */
s32 func_8004BBF8(void) {
    Player* p = D_8007A7A8;
    if (p->body == NULL) {
        return 0;
    }
    p->mode = p->modeBefore;
    p->step.z = 0;
    p->step.y = 0;
    p->step.x = 0;
    p->carried.z = 0;
    p->carried.y = 0;
    p->carried.x = 0;
    p->speed = 0;
    COPY_XYZ(p->at, *p->body);
    p->angles = p->body->angles;
    p->around = p->angles.y;
    p->body->flags |= 2;
    p->body->flags |= BODY_THERE;
    p->body->actor = NULL;
    if (IS_JEDI(p)) {
        /* what has been done with his lightsaber */
        if (p->saber == 0 && p->weapon == 1) {
            p->nextWeapon = 0;
            func_800462E4();
        } else if (p->saber == 1) {
            p->nextWeapon = 1;
            func_800462E4();
            p->bladeOut = 4096;
            func_80044CB4(4096);
        }
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004BDB0);
#else
s32 func_8002AD18(Body* b, u32 bone); /* what hangs on a bone is not drawn, */
s32 func_8002ADA4(Body* b, u32 bone); /* a bone is */
/* a script has him put his lightsaber out, */
void func_8004BDB0(void) {
    Player* p = D_8007A7A8;
    if (p->saber == 0) {
        return;
    }
    func_8002AD18(p->body, p->handBone);
    if (p->weapon == 1) {
        func_8002ECE8(0x8137, 0x200);
    }
    p->saber = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004BE24);
#else
/* and light it */
void func_8004BE24(void) {
    Player* p = D_8007A7A8;
    if (p->saber == 1) {
        return;
    }
    func_8002AD18(p->body, p->handBone);
    func_8002ADA4(p->body, func_8002ABD8(p->body, 8));
    if (p->weapon != 1) {
        func_8002ECE8(0x8138, 0);
    }
    func_80044CB4(4096);
    p->saber = 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004BECC);
#else
void func_8004C0BC(SVec* at);
/* he is here now (a script, a saved game). (His body gets `to`, which he has from before: only for this frame) */
void func_8004BECC(SVec* at, s32 around) {
    Player* p = D_8007A7A8;
    Body* body;
    COPY_XYZ(p->at, *at);
    p->around = around;
    func_8004C0BC(at);
    p->angles.y = around;
    body = p->body;
    body->lastX = body->x;
    body->lastY = body->y;
    body->lastZ = body->z;
    body->x = p->to.x;
    body->y = p->to.y;
    body->z = p->to.z;
    COPY_XYZ(body->lastAngles, body->angles);
    COPY_XYZ(body->angles, p->angles);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C040);
#else
/* sparks where the lightsaber hits something, and a sound */
void func_8004C040(SVec* at) {
    func_8004EB80(0, at->x, at->y, at->z, 1);
    func_8002ECE8(D_8007A738[3] + rand() % 3, 0);
}
#endif

void func_8004C0B4(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C0BC);
#else
void func_8004C0BC(SVec* at) {
    Player* p = D_8007A7A8;
    func_8008470C(&p->hero, 0, sizeof(p->hero));
    COPY_XYZ(p->at, *at);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C124);
#else
s32 func_8004C124(void) {
    return D_8007A7A8->state == STATE_HANG;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C144);
#else
extern Hero D_800B8448;
Hero* func_8004C144(void) {
    return &D_800B8448;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C150);
#else
/* how strong the Force's push is */
s32 func_8004C150(void) {
    return D_8007A7A8->pushForce;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C168);
#else
/* ---- the talks (Talk): what begins and ends them; hud.c shows them ---- */
s32 func_8004C70C(void);
void func_8004C834(s32 time);
s32 func_8004CB54(void);
s32 func_8004CF08(s32 task);
s32 func_8004CF70(s32 what);
void func_8004C55C(s32 speaks);
s32 func_8004C60C(s32 important);
#define TALK_ANY 99
/* the part "Dialog" */
s32 func_8004C168(s32 message, s32 a, s32 b) {
    s32 answer = TASK_IGNORES;
    switch (message) {
    case MSG_BOOT:
        answer = func_8004C70C();
        break;
    case MSG_LEVEL:
    case MSG_LEVEL_END:
        func_8004C55C(0);
        func_8004C60C(TALK_ANY);
        answer = TASK_DONE;
        break;
    case MSG_QUIT:
        answer = TASK_DONE;
        break;
    case MSG_DRAW:
        func_8004C834(b);
        answer = func_8004CB54();
        break;
    case MSG_SAVE:
        answer = func_8004CF08(a);
        break;
    case MSG_LOAD:
        answer = func_8004CF70(a);
        break;
    }
    return answer;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C218);
#else
u32 strlen(const char* s);
void func_8004C3E4(s32 text, s32 answer);
void func_8004C4BC(s32 all);
/* somebody says something (camera: the level's to look from; -1: none). 1: that is new */
s32 func_8004C218(void* with, s32 camera, s32 text, s32 unused) {
    Talk* t = &D_800B84F4;
    s32 isNew = 0;
    /* the time it takes to read it: a twentieth of a second for each letter, but the end comes after two seconds at the earliest */
    s32 time = (strlen((char*)TALK_TEXT(text)) << 12) * 204 >> 12;
    if (t->with != with || t->unk3C != 0) {
        func_8004C4BC(0);
        t->with = with;
        func_8004C3E4(text, 0);
        if (camera >= 0) {
            func_8002995C(camera);
        }
        t->on = 1;
        t->answersAt = D_8009A9A0->time + time;
        isNew = 1;
    }
    t->count = 0;
    t->text = text;
    t->end = D_8009A9A0->time + (time < 8192 ? 8192 : time);
    return isNew;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C360);
#else
/* is there still something to be heard (or read) of what has been said? */
s32 func_8004C360(void) {
    if (!D_80077B34.speechOn) {
        return D_8009A9A0->time < D_800B84F4.end;
    }
    return D_800B84F4.speech >= 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C3A4);
#else
/* and of the player's answer? */
s32 func_8004C3A4(void) {
    if (!D_80077B34.speechOn) {
        return D_800B84F4.time > 0 && D_800B84F4.time < 2048;
    }
    return D_800B84F4.answerSpeech >= 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C3E4);
#else
void func_80042DF0(s32 speech); /* he moves his hands as he speaks */
void func_800144E0(s32 id, s32* over); /* speech; `over` gets -1 when it is over */
/* a text is spoken, if that is not the last one that was: the player's answer, or what the other one says */
void func_8004C3E4(s32 text, s32 answer) {
    Talk* t = &D_800B84F4;
    TalkText* said;
    if (!D_80077B34.speechOn) {
        return;
    }
    said = &TALK_TEXTS[text];
    if (said == NULL || text == t->said) {
        return;
    }
    t->said = text;
    t->speech = -1;
    if (answer == 1) {
        t->answerSpeech = -1;
        func_80042DF0(0);
        func_800144E0(said->speech, &t->answerSpeech);
    } else {
        func_800144E0(said->speech, &t->speech);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C490);
#else
void func_8004C490(s32 speech) {
    if (D_80077B34.speechOn) {
        func_800144E0(speech, NULL);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C4BC);
#else
/* nothing is said, and nothing answered. all: nor is anything to be heard */
void func_8004C4BC(s32 all) {
    Talk* t = &D_800B84F4;
    s32 i;
    for (i = 0; i < t->count; i++) {
        t->answers[i].taken = 0;
    }
    t->count = 0;
    t->with = NULL;
    t->at = 0;
    t->chosen = -1;
    t->time = 0;
    t->unk1C = 0;
    t->blink = 0;
    t->answersAt = 0;
    t->color = ANSWER_1;
    t->answersNow = 0;
    t->unk3C = 0;
    t->asks = 0;
    if (all) {
        t->speech = -1;
        t->answerSpeech = -1;
        t->said = -1;
        t->down = 0;
        /* (when the game starts there is no level yet) */
        t->end = ((Level*)OR_RAM(D_8009A9A0))->time;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C55C);
#else
void func_80029974(void);
/* the talk is over (speaks: what is spoken goes on) */
void func_8004C55C(s32 speaks) {
    if (speaks) {
        D_8007774C = 0;
    }
    if (func_8004C60C(1) && D_800B84F4.asks) {
        func_80029974();
    }
    func_8004C4BC(speaks == 0);
    D_800B84F4.on = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C5D0);
#else
/* a talk takes the buttons, if none has them yet: 1 */
s32 func_8004C5D0(s32 important) {
    s32 taken = 0;
    if (D_8007AAD0 == 0) {
        D_8007774C = INPUT_TALK;
        taken = 1;
    }
    if (D_8007AAD0 < important) {
        D_8007AAD0 = important;
    }
    return taken;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C60C);
#else
/* and gives them back, if it is not more important than this */
s32 func_8004C60C(s32 important) {
    if (D_8007AAD0 > 0 && important >= D_8007AAD0) {
        D_8007AAD0 = 0;
        D_8007774C = 0;
        return 1;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C640);
#else
s32 func_8004C640(s32 important) {
    return D_8007AAD0 >= important;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor6", func_8004C658);
#else
#define CAMERA_ANY 999
/* can somebody say something now? The talk before is over then */
s32 func_8004C658(void* with, s32 camera) {
    Talk* t = &D_800B84F4;
    s32 can = 0;
    if (D_80077B34.speechOn && !t->asks && t->speech < 0) {
        func_8004C55C(0);
        can = 1;
    }
    if (!t->on || camera == CAMERA_ANY || t->with == NULL || t->with == with) {
        t->with = NULL;
        can = 1;
    }
    return can;
}
#endif
