#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "actor.h"
#include "player.h"
#include "target.h"
#include "shot.h"
#include "task.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040018);
#else
/* What the actors' scripts ask and do (func_8003289C reads them). */
/* how a value is to another */
enum { IS, AT_LEAST, AT_MOST, IS_NOT, MORE, LESS };
s32 func_80041DAC(s32 how);
s32 func_80041DEC(s32 value, s32 how, s32 other);
/* is somebody (WHO_) so far away? He is a->target then. */
s32 func_80040018(Actor* a, s32 who, s32 how, s32 distance) {
    SVec at;
    if (targetFind(a, BY_VALUE(who), &at)) {
        return func_80041DEC(SQUARE_DISTANCE(at, a->at), how, distance * distance) != 0;
    }
    return func_80041DAC(how);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040800);
#else
extern u32* D_8009A9A4;
/* a bit is set for something in a table of the level's (as func_8002D400 does it); `on` 0: nothing */
void func_80040800(Actor* a, s32 on, s32 n) {
    s32 i = a->spawn->unk38[BY_VALUE(n)];
    if (on) {
        D_8009A9A4[i] |= 0x4000;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040844);
#else
void func_80054CF4(s32 n, s32 on); /* the top bit of all with that number in a table of the level's */
/* and another bit, on or off */
void func_80040844(Actor* a, s32 on, s32 n) {
    func_80054CF4(a->spawn->unk3C[BY_VALUE(n)], on != 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040888);
#else
/* a trigger works, or not */
#define TRIGGER_OFF 0x8000 /* (what) */
void func_80040888(Actor* a, s32 on, s32 n) {
    s32 i = a->spawn->triggers[BY_VALUE(n)];
    if (i > 0) {
        Trigger* t = &D_8009A9A0->triggers[i - 1];
        t->what = (t->what & ~TRIGGER_OFF) | ((1 - on) << 15);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800408F0);
#else
void func_8002EE50(s32 n, s32 on);
/* a place that makes sounds does, or is quiet */
void func_800408F0(Actor* a, s32 on, s32 n) {
    s32 i = a->spawn->emitters[BY_VALUE(n)];
    if (i > 0) {
        func_8002EE50(i, on);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040934);
#else
#define ANIM_BLENDS 4 /* (func_80029FC4) */
s32 func_80029FC4(Body* b, s32 n, s32 how); /* one of a body's animations begins */
AnimTrack* func_8002A510(Body* b, s32 second); /* the track that it is on */
extern Actor* D_800B7820; /* the actor nearest to the player, or one whose script asks for what there is not; */
extern s32 D_800B7800;    /* his distance: 0. (Nothing comes of it.) */
/* his animation is to be the one in a->animNext. 1: that has played to its end */
s32 func_80040934(Actor* a, s32 goesOn) {
    if (a->animNext > a->body->kind->animCount) {
        D_800B7820 = a;
        D_800B7800 = 0;
        a->animNext = 0;
    }
    if (a->anim == a->animNext) {
        if (!(func_8002A510(a->body, 0)->marks & MARK_ENDED)) {
            return 0;
        }
        func_8002A510(a->body, 0)->marks &= ~MARK_ENDED;
        return 1;
    }
    a->anim = a->animNext;
    func_80029FC4(a->body, a->animNext, ANIM_BLENDS);
    if (!goesOn) {
        a->body->skeleton->anim->tracks[a->body->track].marks |= MARK_HOLD;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040A44);
#else
/* Four numbers that all of a level's actors know: */
#define COMMON 4
extern s32 D_800B81F8[COMMON];
extern s32 D_800B8214[COMMON]; /* until when one is what it is now (0: from now on), */
extern s32 D_800B8224[COMMON]; /* and what it is after that */
/* one gets a value, */
void func_80040A44(s32 n, s32 value) {
    D_800B81F8[n] = value;
    D_800B8214[n] = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040A6C);
#else
/* is that, */
s32 func_80040A6C(s32 n, s32 value) {
    return D_800B81F8[n] == value;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040A90);
#else
/* or gets a value for a time (not if that is so now) */
void func_80040A90(s32 n, s32 value, s32 time) {
    if (D_800B8214[n] == 0) {
        s32 before = D_800B81F8[n];
        D_800B81F8[n] = value;
        D_800B8224[n] = before;
        D_800B8214[n] = D_8009A9A0->time + time;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040AF4);
#else
extern s32 D_800B780C; /* somebody has looked for a way round something in this frame (func_80038BB4) */
/* a frame begins: the times that are over */
void func_80040AF4(void) {
    s32 i;
    D_800B780C = 0;
    for (i = 0; i < COMMON; i++) {
        if (D_800B8214[i] > 0 && D_800B8214[i] < D_8009A9A0->time) {
            D_800B8214[i] = 0;
            D_800B81F8[i] = D_800B8224[i];
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040B70);
#else
/* (the same as func_80041DEC) */
s32 func_80040B70(s32 value, s32 how, s32 other) {
    switch (how) {
    case IS:
        return value == other;
    case AT_LEAST:
        return value >= other;
    case AT_MOST:
        return value <= other;
    case IS_NOT:
        return value != other;
    case MORE:
        return value > other;
    case LESS:
        return value < other;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040BE4);
#else
/* what becomes of a number of an actor's */
enum { SET, ADD, SUBTRACT, SET_RANDOM, ADD_RANDOM };
#define UP_TO(N) ((N) != 0 ? rand() % ((N) + 1) : 0)
void func_80040BE4(s16* number, s32 how, s32 by) {
    switch (how) {
    case SET:
        *number = by;
        break;
    case ADD:
        *number += by;
        break;
    case SUBTRACT:
        *number -= by;
        break;
    case SET_RANDOM:
        *number = UP_TO(by);
        break;
    case ADD_RANDOM:
        if (by != 0) {
            *number += rand() % (by + 1);
        }
        break;
    }
}
#endif

void func_80040D08(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040D10);
#else
#define HITS_FROM 41 /* (Touch.weapon) */
/* somebody is told: D_800B77C4 says what */
static inline void tell(Body* who) {
    Process* p = who->process;
    if (p != NULL && p->touched != NULL) {
        Process* runs = D_800B7790;
        D_800B7790 = p;
        p->touched();
        D_800B7790 = runs;
    }
}
/* He hits somebody (WHO_) who is near enough, and not too far above or below: `distance` is that between the two, `height`
 * his own. Whoever is hit is told that he was touched, with what, and thrown by a fifth of the way between them. */
s32 func_80040D10(Actor* a, s32 who, s32 distance, s32 height, s32 what, s32 hit) {
    SVec at;
    if (targetFind(a, BY_VALUE(who), &at)) {
        Body* target = a->target;
        if (target == NULL || target->z + target->height < a->at.z || a->at.z + height < target->z) {
            return 0;
        }
        distance += target->radius;
        if (SQUARE(a->at.x - target->x) + SQUARE(a->at.y - target->y) > distance * distance) {
            return 0;
        }
        D_800B77C4.by = a->body;
        D_800B77C4.who = target;
        D_800B77C4.what = what;
        D_800B77C4.byPart = 0;
        D_800B77C4.part = 0;
        D_800B77C4.weapon = hit + HITS_FROM;
        a->body->weapon = hit + HITS_FROM;
        D_800B77C4.unk18 = 0;
        at.x -= a->at.x;
        at.y -= a->at.y;
        at.z -= a->at.z;
        D_800B77C4.x = at.x * 819 >> 12;
        D_800B77C4.y = at.y * 819 >> 12;
        D_800B77C4.z = at.z * 819 >> 12;
        tell(target);
        return 1;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_8004164C);
#else
/* What a script can ask for */
enum {
    ASK_BUTTON,    /* the player has just pressed the button that does what there is to do, and there was nothing */
    ASK_ARMED,     /* he has a weapon in his hand (Status.weapon), */
    ASK_IMPORTANT, /* an important talk goes on */
    ASK_TALK,      /* a talk */
    ASK_TOLD,      /* the button that ends what is said; only once */
    ASK_ANSWER,    /* there is still something to be heard: an answer, */
    ASK_SPEECH,    /* or what the other one says */
    ASK_SKILL,     /* the game is at least so hard */
    ASK_ALWAYS,
    ASK_WATER,     /* the actor is in the water, deeper than 76 */
    ASK_AMMO       /* the player has something for that weapon */
};
typedef struct {
    /* 0x00 */ s32 health, force;
    /* 0x08 */ s32 weapon, firstWeapon;
    /* 0x10 */ s32 ammo[13];
} Status;                    /* (hud.c) */
extern Status* D_800B2F10;   /* the player's */
extern s32 D_8007A1C0;       /* so many more frames (func_80030F8C) */
extern s32 D_8007A1C4;       /* (func_80030F9C) */
extern s32 D_800B84F8;       /* (the talk is on: hud.c) */
extern s32 D_800B8938;       /* how hard the game is: 0 to 9 */
void func_80030F9C(s32 a);
s32 func_8004C640(s32 a);    /* is the talk at least so important? */
s32 func_8004C3A4(void);
s32 func_8004C360(void);
s32 func_8005F838(SVec* at); /* how far a place is below the water's surface; FAR_AWAY: there is no water */
s32 func_8004164C(Actor* a, s32 what, s32 n) {
    s32 answer = 0;
    switch (what) {
    case ASK_BUTTON:
        if (D_8007A1C0 > 0) {
            answer = 1;
        }
        break;
    case ASK_ARMED:
        if (D_800B2F10->weapon != 0) {
            answer = 1;
        }
        break;
    case ASK_IMPORTANT:
        func_8004C640(5); /* (twice, as below: it only looks) */
        answer = func_8004C640(5);
        break;
    case ASK_TALK:
        answer = D_800B84F8;
        break;
    case ASK_TOLD:
        answer = D_8007A1C4;
        func_80030F9C(0);
        break;
    case ASK_ANSWER:
        func_8004C3A4();
        answer = func_8004C3A4();
        break;
    case ASK_SPEECH:
        answer = func_8004C360();
        break;
    case ASK_SKILL:
        if (D_800B8938 >= n) {
            answer = 1;
        }
        break;
    case ASK_WATER: {
        s32 deep = func_8005F838(&a->at);
        if (deep != FAR_AWAY && deep > 76) {
            answer = 1;
        }
        break;
    }
    case ASK_AMMO:
        if (D_800B2F10->ammo[n] != 0) {
            answer = 1;
        }
        break;
    case ASK_ALWAYS:
        answer = 1;
        break;
    }
    return answer;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800417B0);
#else
/* lightning is all over him from now on, */
void func_800417B0(Actor* a) {
    a->state = ACTOR_SHOCKED;
    a->flags |= ACTOR_SHOCK;
    a->roundStep = 0x100;
    a->animNext = 1;
    a->time = 0x7FFFFFFF;
    a->roundAngle = a->spawn->speed;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800417F4);
#else
/* and no more */
void func_800417F4(Actor* a) {
    a->state = ACTOR_ACTS;
    a->time = 0;
    a->flags &= ~ACTOR_SHOCK;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041818);
#else
#define HIT_LIGHTNING 42
#define BONE_MUZZLE 30 /* (a model's kinds of bones) */
#define RND 4096
#define RANDOM (rand() & (RND - 1)) /* 0 to 1 */
s32 func_80028858(s32 from, s32 to); /* how far an angle is from another: -2048..2048 */
s32 func_80051F80(s32 kind, s32 bySkill, s32* damage, s32* flag0, s32* flag1, s32* unk28); /* a hit of a kind */
s32 func_8002ABD8(Body* b, s32 kind);          /* the bone of a kind */
s32 func_8002B5F0(Body* b, s32 bone, SVec* at); /* where a bone is */
/* While it is: he runs about, turns this way and that, and shoots at nothing. It hurts every now and then.
 * (roundAngle is how fast he runs then, roundStep which way he turns.) */
void func_80041818(Actor* a) {
    s32 around = a->angleTo;
    s32 off = func_80028858(a->angle, around);
    s32 sine, cosine;
    if (off < 0 ? a->turnSpeed >= -off : a->turnSpeed >= off) {
        a->turns = 0;
    } else {
        s32 step;
        if (off < 0) {
            if (a->turns > -4) {
                a->turns--;
            }
            step = a->turns * (a->turnSpeed << 12) >> 12;
            if ((step << 13) >> 12 < off) {
                step = ((step + off) << 11) >> 12;
                a->turns += 2;
            }
        } else {
            if (a->turns < 4) {
                a->turns++;
            }
            step = a->turns * (a->turnSpeed << 12) >> 12;
            if ((step << 13) >> 12 > off) {
                step = ((step + off) << 11) >> 12;
                a->turns -= 2;
            }
        }
        around = a->angle + step;
    }
    sine = func_80084ADC(around);
    cosine = func_80084AD8(around);
    a->v.x += a->roundAngle * -sine >> 12;
    a->v.y += a->roundAngle * cosine >> 12;
    if ((u32)(RANDOM + 0x400) < (u32)a->time) {
        s32 damage = 3;
        s32 flag0 = 0, flag1 = 0, unk28 = 0;
        a->time = 0;
        if (func_80051F80(HIT_LIGHTNING, a->body->what != 2, &damage, &flag0, &flag1, &unk28)) {
            a->health -= damage;
            a->until = D_8009A9A0->time + 0x666;
            if (a->state == ACTOR_ACTS && damage > 0 && a->health > 0) {
                a->state = ACTOR_HIT;
            }
            a->unk11C = 1;
            a->hitBy = NULL;
        }
        a->state = ACTOR_SHOCKED;
        if (a->roundStep < 0) {
            a->angleTo += RANDOM >> 3;
        } else {
            a->angleTo -= RANDOM >> 3;
        }
        if (RANDOM > 0xCCC) {
            a->roundStep = RANDOM > 0x800 ? -0x100 : 0x100;
            a->roundAngle = RANDOM * a->spawn->speed >> 12;
            if (a->roundAngle > 50) {
                a->animNext = 1;
            } else {
                a->animNext = 0;
                a->roundAngle = 0;
            }
        }
    }
    if (a->body->what != 3 && RANDOM > 0x800 && (u32)a->time > 0x800) {
        SVec at, angles;
        s32 bone = a->bones[2];
        if (bone == 0) {
            bone = func_8002ABD8(a->body, BONE_MUZZLE);
        }
        func_8002B5F0(a->body, bone, &at);
        angles.x = 227 - (RANDOM * 455 >> 12);
        angles.y = a->angle + 341 - (RANDOM * 341 >> 11);
        a->shot = func_80024D1C(1, &at, angles.x, angles.y, 3);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041C2C);
#else
/* the place he goes to next; after the last one the first */
void func_80041C2C(Actor* a, s32 n) {
    if (a->spawn->wayCount >= 2) {
        if (n >= a->spawn->wayCount - 1) {
            n = 0;
        }
        a->place = n;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041C64);
#else
#define BONE_HITS 9
s32 func_8002B7B4(Body* b, u32 bone, s32 angle); /* a bone is turned to a side, besides what the animation does, */
s32 func_8002B840(Body* b, u32 bone, s32 angle); /* or up or down; */
s32 func_8002B7F8(Body* b, u32 bone);            /* how it is: to a side, */
s32 func_8002B76C(Body* b, u32 bone);            /* or up or down */
s32 ratan2(s32 y, s32 x);
void func_800236C8(void); /* (nothing) */
/* He strikes at somebody: a part of his hits now. 1: he turns to him by himself (if he is more than 90 degrees aside).
 * 0: which way he is, and how far off. */
s32 func_80041C64(Actor* a, Body* target, s32* around, s32* off) {
    s32 aims = a->bones[0];
    s32 part = func_8002ABD8(a->body, BONE_HITS);
    s32 to = ratan2(a->body->x - target->x, target->y - a->body->y);
    s32 turn = func_80028858(to, a->angle);
    a->body->part = part;
    a->body->partWhat = 28;
    a->body->weapon = HITS_FROM;
    a->body->reach = 64;
    func_800236C8();
    func_8002B7B4(a->body, aims, 0);
    turn = -turn;
    if (a->flags & 0x100000) {
        if (ABS(turn) > 1024) {
            a->angleTo = to;
        }
        return 1;
    }
    if (around != NULL) {
        *around = to;
    }
    if (off != NULL) {
        *off = turn;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041DAC);
#else
/* func_80041DEC, if there is nothing that far (so it is very far) */
s32 func_80041DAC(s32 how) {
    switch (how) {
    case IS:
    case AT_MOST:
    case LESS:
        return 0;
    case AT_LEAST:
    case IS_NOT:
    case MORE:
        return 1;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041DEC);
#else
s32 func_80041DEC(s32 value, s32 how, s32 other) {
    switch (how) {
    case IS:
        return value == other;
    case AT_LEAST:
        return value >= other;
    case AT_MOST:
        return value <= other;
    case IS_NOT:
        return value != other;
    case MORE:
        return value > other;
    case LESS:
        return value < other;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041E60);
#else
s32 func_8006031C(s32 x, s32 y, s32 z, SVec* to); /* the same direction, 4096 long; how long it was */
s32 func_800423B0(Actor* a, SVec* over, SVec* from, SVec* to, s32 more);
/* A way round what stands `distance` from `from` on the way to `to`: over a place next to it, up to four steps of 256
 * to one side, or to the other, or along x or y first. The place is in `to` then (func_800423B0). `more`: how often a
 * way there may have its own detours. */
static inline s32 wayRound(Actor* a, SVec* from, SVec* to, s32 distance, s32 more) {
    SVec direction, side, way, over;
    s32 i, length, part;
    more--;
    way.x = to->x - from->x;
    way.y = to->y - from->y;
    way.z = to->z - from->z;
    length = func_8006031C(way.x, way.y, way.z, &direction);
    if (distance >= length) {
        return 1;
    }
    over.x = -direction.y;
    over.y = direction.x;
    over.z = 0;
    func_8006031C(over.x, over.y, over.z, &side);
    side.x >>= 4;
    side.y >>= 4;
    part = ((distance - 76) << 12) / length;
    way.x = way.x * part >> 12;
    way.y = way.y * part >> 12;
    way.z = way.z * part >> 12;
    over.x = from->x + way.x;
    over.y = from->y + way.y;
    over.z = from->z + way.z;
    for (i = 0; i < 4; i++) {
        over.x += side.x;
        over.y += side.y;
        over.z += side.z;
        if (func_800423B0(a, &over, from, to, more)) {
            return 1;
        }
    }
    over.x = from->x + way.x;
    over.y = from->y + way.y;
    over.z = from->z + way.z;
    for (i = 0; i < 4; i++) {
        over.x -= side.x;
        over.y -= side.y;
        over.z -= side.z;
        if (func_800423B0(a, &over, from, to, more)) {
            return 1;
        }
    }
    over.x = from->x;
    over.y = to->y;
    over.z = to->z;
    if (func_800423B0(a, &over, from, to, more)) {
        return 1;
    }
    over.x = to->x;
    over.y = from->y;
    over.z = to->z;
    return func_800423B0(a, &over, from, to, more) != 0;
}
s32 func_80041E60(Actor* a, SVec* from, SVec* to, s32 distance, s32 more) {
    return wayRound(a, from, to, distance, more);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_8004217C);
#else
/* where a bone of his is, or that of a kind */
void func_8004217C(Actor* a, SVec* at, s32 bone, s32 kind) {
    if (bone == 0) {
        bone = func_8002ABD8(a->body, kind);
    }
    func_8002B5F0(a->body, bone, at);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800421D0);
#else
/* He aims with a bone (or that of a kind) at a place: where the bone is, and the angles from there. It turns to the
 * side as far as it takes, up and down at most 60 degrees. */
#define AIMS_UP 682
void func_800421D0(Actor* a, SVec* angles, SVec* from, SVec* to, s32 bone, s32 kind) {
    s32 up, x, y, turn;
    if (bone == 0) {
        bone = func_8002ABD8(a->body, kind);
    }
    func_8002B5F0(a->body, bone, from);
    angles->y = ratan2(from->x - to->x, to->y - from->y);
    turn = func_80028858(angles->y, a->lean.y + (a->bones[0] != 0 ? func_8002B7F8(a->body, a->bones[0]) : 0));
    func_8002B7B4(a->body, bone, -turn);
    x = 0;
    up = to->z - (from->z - 153);
    if (ABS(up) > 25) {
        x = to->x - from->x;
        y = to->y - from->y;
        x = ABS(x);
        y = ABS(y);
        if (x < y) {
            s32 t = x;
            x = y;
            y = t;
        }
        x = ratan2(up, x + (y * 13 >> 5));
        turn = func_80028858(x, a->lean.x + (a->bones[0] != 0 ? func_8002B76C(a->body, a->bones[0]) : 0));
        if (turn > AIMS_UP) {
            turn = AIMS_UP;
        }
        if (turn < -AIMS_UP) {
            turn = -AIMS_UP;
        }
        func_8002B840(a->body, bone, -turn);
    }
    angles->x = x;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800423B0);
#else
s32 func_80038FD4(Actor* a, SVec* at);   /* can he be there? */
s32 func_8003AB6C(SVec* from, SVec* to); /* is something between them? */
SVec* func_8005740C(void);               /* where */
s32 SquareRoot0(s32 n);
/* Can he go over that place? (0: no.) `to` is that place then, if he comes from there to where he goes, or finds a way
 * round what is between them; if not, it stays as it is. */
s32 func_800423B0(Actor* a, SVec* over, SVec* from, SVec* to, s32 more) {
    if (!func_80038FD4(a, over)) {
        return 0;
    }
    if (func_8003AB6C(from, over)) {
        return 0;
    } else {
        SVec start, end;
        s32 distance;
        start.x = over->x;
        start.y = over->y;
        start.z = over->z;
        end.x = to->x;
        end.y = to->y;
        end.z = to->z;
        if (!func_8003AB6C(over, to)) {
            to->x = over->x;
            to->y = over->y;
            to->z = over->z;
            a->detours = 2 - more;
            return 1;
        }
        distance = SquareRoot0((func_8005740C()->x - over->x) * (func_8005740C()->x - over->x) +
                               (func_8005740C()->y - over->y) * (func_8005740C()->y - over->y) +
                               (func_8005740C()->z - over->z) * (func_8005740C()->z - over->z));
        if (more != 0 && wayRound(a, &start, &end, distance, more)) {
            to->x = over->x;
            to->y = over->y;
            to->z = over->z;
        }
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042848);
#else
/* ---- who is played ---- */
#define PLAYER_VERSION 5
s32 func_80042E58(void);
s32 func_8004294C(Task* task);
s32 func_80042A34(s32 version);
/* the task "Player" */
s32 func_80042848(s32 message, s32 a, s32 b) {
    s32 answer = TASK_IGNORES;
    switch (message) {
    case MSG_BOOT:
        D_800B84DC = func_80030D04(FN(80042E58));
        D_8007A7A8->mode = PLAYER_WAITS;
        answer = TASK_DONE;
        break;
    case MSG_QUIT:
        D_8007A7A8->mode = PLAYER_ENDS;
        answer = TASK_DONE;
        break;
    case MSG_LEVEL:
        func_80042FA0(D_8009A9A0->who, &D_8009A9A0->cameraAt, D_8009A9A0->unk34.y);
        answer = TASK_DONE;
        break;
    case MSG_LEVEL_END:
        func_80043458();
        answer = TASK_DONE;
        break;
    case MSG_SAVE:
        answer = func_8004294C((Task*)a);
        break;
    case MSG_LOAD:
        func_80043458();
        answer = func_80042A34(a);
        if (answer != TASK_DONE) {
            func_80042FA0(D_8009A9A0->who, &D_8009A9A0->cameraAt, D_8009A9A0->unk34.y);
        }
        break;
    }
    return answer;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_8004294C);
#else
/* a whole body in a saved game (body.c) */
typedef struct {
    Body body;
    s32 look[7];
} BodySave; /* size = 0xA4 */
SIZE(BodySave, 0xA4);
s32 func_8002BD9C(Body* b, BodySave** save);
Body* func_8002BE64(BodySave* save, BodyKind* kind);
s32 func_80051E2C(Task* task, void* data, s32 size, s32 version); /* a part's data into the saved game; 1: no room */
s32 func_80051E0C(void* data, s32 size);                          /* and more of it */
s32 func_80051E84(void* to, s32 size);                            /* and from there: how much there was */
s32 func_8004B9D8(void* list, void* what); /* which one of a list; -1: none (NULL, too) */
/* he is saved; not 0: there was no room */
s32 func_8004294C(Task* task) {
    BodySave* save;
    D_8007A7A8->savedAction = func_8004B9D8(D_8007AA54, D_8007A7A8->action);
    D_8007A7A8->savedState = func_8004B9D8(D_8007AA18, D_8007A7A8->state);
    D_8007A7A8->savedBody = func_8002BD9C(D_8007A7A8->body, &save);
    D_8007A7A8->savedTouched = D_800B84DC->touched;
    D_8007A7A8->savedSize = sizeof(Player);
    if (func_80051E2C(task, &D_800B8248, sizeof(Player), PLAYER_VERSION)) {
        return 1;
    }
    if (D_8007A7A8->savedBody != 0) {
        func_80051E0C(save, D_8007A7A8->savedBody);
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042A34);
#else
extern char* D_8007A708[4];               /* the models' names */
extern SVec D_8007A248, D_8007A250;       /* a camera: from where, and how it is turned */
void* func_8001F9CC(s32 unused, const char* name); /* one of the level's models */
void func_8004DFDC(s32 who);              /* whose health and weapons are shown */
void func_8004764C(void);
void func_80044E04(void);
void func_8004B63C(void);
void func_80029980(s32 number, s32 flags, SVec* offset, SVec* turn); /* one of the level's cameras is changed, */
void func_8002995C(s32 number);                                      /* and it is the one that looks */
/* his body goes where he is, and turns as he does */
static inline void bodyTo(SVec* at) {
    Body* b = D_8007A7A8->body;
    b->lastX = b->x;
    b->lastY = b->y;
    b->lastZ = b->z;
    b->x = at->x;
    b->y = at->y;
    b->z = at->z;
}
static inline void bodyTurns(void) {
    Body* b = D_8007A7A8->body;
    b->lastAngles.x = b->angles.x;
    b->lastAngles.y = b->angles.y;
    b->lastAngles.z = b->angles.z;
    b->angles.x = D_8007A7A8->angles.x;
    b->angles.y = D_8007A7A8->angles.y;
    b->angles.z = D_8007A7A8->angles.z;
}
/* he comes from a saved game; 1: he is not in it */
s32 func_80042A34(s32 version) {
    s32 save[64]; /* (a BodySave, and more room) */
    if (version != PLAYER_VERSION || func_80051E84(&D_800B8248, sizeof(Player)) == 0 ||
        D_8007A7A8->savedSize != sizeof(Player)) {
        return 1;
    }
    if (D_8007A7A8->savedBody > 0) {
        if (func_80051E84(save, D_8007A7A8->savedBody) == 0) {
            return 1;
        }
        D_8007A7A8->kind = func_8001F9CC(1, D_8007A708[D_8007A7A8->who]);
        D_8007A7A8->body = func_8002BE64((BodySave*)save, D_8007A7A8->kind);
    }
    D_8007A7A8->state = D_8007AA18[D_8007A7A8->savedState];
    D_8007A7A8->action = D_8007AA54[D_8007A7A8->savedAction]; /* (-1: the NULL before them, the states' end) */
    D_8007A7A8->anims = D_8007A258[D_8007A7A8->weapon].anims;
    D_8007A7A8->gun = NULL;
    D_8007A7A8->hero.under.face = 0;
    D_8007A7A8->moves = 0;
    D_8007A7A8->body->process = D_800B84DC;
    if (D_8007A7A8->savedTouched != NULL) {
        D_800B84DC->touched = FN(80043600);
    } else {
        D_800B84DC->touched = NULL;
    }
    func_8004DFDC(D_8007A7A8->who);
    func_8004764C();
    func_80044E04();
    func_8004B63C();
    if (D_8007A7A8->state == D_8007A9E8) {
        func_80029980(13, 0, &D_8007A248, &D_8007A250);
        func_8002995C(13);
    }
    bodyTo(&D_8007A7A8->at);
    bodyTurns();
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042D40);
#else
/* where he is to be next */
extern struct {
    /* 0x0 */ s32 who, around;
    /* 0x8 */ SVec at;
} D_800B84E0;
void func_800236A0(void); /* (nothing) */
/* he goes somewhere else in the level, and is somebody else, too */
void func_80042D40(s32 who, SVec* at, s32 around) {
    if (D_800B8248.mode == PLAYER_PLAYS) {
        func_800236A0();
        D_800B84E0.who = who;
        D_800B84E0.around = around;
        D_800B84E0.at.x = at->x;
        D_800B84E0.at.y = at->y;
        D_800B84E0.at.z = at->z;
        D_800B84DC->touched = NULL;
        D_800B8248.mode = PLAYER_GOES;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042DF0);
#else
/* he speaks */
void func_80042DF0(s32 speech) {
    D_8007A7A8->speaks = 1;
    D_8007A7A8->speech = speech;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042E0C);
#else
/* His body, for the others to go to and to shoot at; NULL: he dies, or falls too far */
Body* func_80042E0C(void) {
    if (D_8007A7A8->state == D_8007A9B0 || (D_8007A7A8->state == D_8007A90C && D_8007A7A8->falls == 2)) {
        return NULL;
    }
    return D_8007A7A8->body;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042E58);
#else
extern s16 D_8008897C;              /* the picture gets brighter (1) or darker (-1); 0: neither (video.c) */
extern s16 D_80088A10, D_80088A0C;  /* the frames since then (to 3); 0: black, 32: as it is */
void func_80028E78(u32* ground, SVec* at, s32 around, s32 turns); /* what the camera looks at */
void func_800434D0(void);
/* his process */
s32 func_80042E58(void) {
    if (!D_800B7790->started) {
        D_800B7790->started = 1;
    }
    switch (D_8007A7A8->mode) {
    case PLAYER_WAITS:
        D_8007A7A8->answer = 0;
        break;
    case PLAYER_PLAYS:
        func_800434D0();
        break;
    case PLAYER_ENDS:
        D_8007A7A8->answer = -1;
        break;
    case PLAYER_GOES:
        D_8008897C = -1;
        D_80088A10 = 0;
        D_80088A0C = 32;
        D_8007A7A8->mode = PLAYER_FADES;
        break;
    case PLAYER_FADES:
        func_80028E78(&D_8007A7A8->hero.under.face, &D_8007A7A8->at, D_8007A7A8->around, 0);
        if (D_8008897C == 0) {
            func_80043458();
            func_80042FA0(D_800B84E0.who, &D_800B84E0.at, D_800B84E0.around);
            D_8008897C = 1;
            D_80088A10 = 0;
            D_80088A0C = 0;
        }
        break;
    }
    return D_8007A7A8->answer;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042FA0);
#else
extern s32 D_80077894, D_80077898; /* a demo is to play, to be made; */
extern s32 D_8007788C, D_80077890; /* it plays, is made */
extern s32 D_8007790C;             /* which demo */
typedef struct {
    /* 0x00 */ s16 x, y, z, pad;
    /* 0x08 */ s32 angle;
    /* 0x0C */ s32 unkC[4];
} Demo; /* size = 0x1C (pad.c) */
extern Demo D_8007789C[4];
extern PlayerAnims D_8007A1C8;       /* D_8007A258[0]'s: he has nothing in his hand */
Body* func_80029F10(s32 hasModel);
s32 func_8002AAC8(Body* b, BodyKind* kind);
s32 func_8002AD18(Body* b, u32 bone); /* what hangs on a bone is not drawn */
void func_80044A50(void);
void func_80044B44(void);
s32 func_8004837C(void); /* he stands */
#define ANIM_AT_ONCE 2 /* (func_80029FC4) */
#define HIT_PLAYER 61
/* he begins there (a demo: where it begins), with all that he has at the start */
void func_80042FA0(s32 who, SVec* at, s32 around) {
    if (D_80077894 != 0 || D_80077898 != 0 || D_8007788C != 0 || D_80077890 != 0) {
        at->x = D_8007789C[D_8007790C].x;
        at->y = D_8007789C[D_8007790C].y;
        at->z = D_8007789C[D_8007790C].z;
        around = D_8007789C[D_8007790C].angle;
    }
    func_8008470C(&D_800B8248, 0, sizeof(Player));
    D_8007A7A8->at.x = at->x;
    D_8007A7A8->at.y = at->y;
    D_8007A7A8->at.z = at->z;
    D_8007A7A8->around = around;
    D_8007A7A8->who = who;
    D_8007A7A8->weapon = 0;
    D_8007A7A8->action = NULL;
    D_8007A7A8->body = func_80029F10(1);
    D_8007A7A8->kind = func_8001F9CC(1, D_8007A708[D_8007A7A8->who]);
    func_8002AAC8(D_8007A7A8->body, D_8007A7A8->kind);
    bodyTo(&D_8007A7A8->to); /* (that is 0, 0, 0 yet) */
    bodyTurns();
    D_8007A7A8->body->flags |= BODY_THERE;
    D_8007A7A8->body->what = BODY_PLAYER;
    D_8007A7A8->body->side = BODY_PLAYER;
    D_8007A7A8->body->weapon = HIT_PLAYER;
    D_8007A7A8->body->process = D_800B84DC;
    func_80029FC4(D_8007A7A8->body, 0, ANIM_AT_ONCE);
    D_800B84DC->touched = FN(80043600);
    func_8004DFDC(D_8007A7A8->who);
    D_800B2F10->ammo[D_8007A748[D_8007A7A8->who].weapon] = D_8007A748[D_8007A7A8->who].ammo;
    D_800B2F10->firstWeapon = D_8007A748[D_8007A7A8->who].weapon;
    D_8007A7A8->force = 0x1000;
    D_8007A7A8->handBone = func_8002ABD8(D_8007A7A8->body, 7);
    D_8007A7A8->headBone = func_8002ABD8(D_8007A7A8->body, 1);
    D_8007A7A8->backBone = func_8002ABD8(D_8007A7A8->body, 2);
    D_8007A7A8->rootBone = func_8002ABD8(D_8007A7A8->body, 0);
    D_8007A7A8->pushBone = func_8002ABD8(D_8007A7A8->body, 3);
    D_8007A7A8->bladeBone = func_8002ABD8(D_8007A7A8->body, BONE_HITS);
    func_8002AD18(D_8007A7A8->body, D_8007A7A8->handBone);
    if (IS_JEDI(D_8007A7A8)) {
        func_80044A50();
        func_80044B44();
    }
    D_8007A7A8->anims = &D_8007A1C8;
    func_8004837C();
    D_8007A7A8->mode = PLAYER_PLAYS;
    D_8007A7A8->dead = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043458);
#else
void func_80044CB4(s32 size);
void func_8002ADF0(Body* b);
/* he goes */
void func_80043458(void) {
    if (D_8007A7A8->body != NULL) {
        if (IS_JEDI(D_8007A7A8)) {
            func_80044CB4(0x1000);
        }
        func_8002ADF0(D_8007A7A8->body);
        D_8007A7A8->body = NULL;
    }
    D_800B8248.mode = PLAYER_WAITS;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800434D0);
#else
extern PlayerFunc D_8007A7AC[]; /* what he does in a frame (USUAL_ALL: the end) */
/* a frame of his: all of that, or what his state has in its place */
void func_800434D0(void) {
    s32 i = 0;
    PlayerFunc* usual;
    for (usual = D_8007A7AC; *usual != USUAL_ALL; usual++) {
        PlayerFunc step = D_8007A7A8->state[i];
        if (step == USUAL || step == USUAL_ALL) {
            (*usual)();
        } else if (step != NOTHING) {
            step();
        }
        if (D_8007A7A8->state[i] != USUAL_ALL) {
            i++;
        }
        if (D_8007A7A8->stop) {
            D_8007A7A8->stop = 0;
            break;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800435C0);
#else
/* this, and nothing more in this frame */
void func_800435C0(PlayerFunc last) {
    D_8007A7A8->stop = 1;
    last();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800435EC);
#else
void func_800435EC(void) {
    D_8007A7A8->stop = 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043600);
#else
void func_800437AC(s32 what, Body* by);
void func_80043998(s32 what, Body* by);
void func_80043B70(s32 what, Body* by);
void func_80043E8C(s32 force, Body* by);
s32 func_8004ACF0(s32 how); /* he dies */
/* something touches him (Process.touched) */
s32 func_80043600(void) {
    s32 what = D_800B77C4.what;
    Body* by = D_800B77C4.by;
    if (D_800B77C4.part != 0) {
        func_800437AC(what, by);
    } else if (what == 2 || what == 3 || what == 9) {
        /* (those who only stand there) */
    } else if (what == 30) {
        func_8004ACF0(3);
    } else if (what == BODY_FORCE && D_8007A7A8->hurt <= 0) {
        func_80043E8C(947, by);
        D_8007A7A8->hurt = 0x400;
    } else if (what >= BODY_SHOT && what < BODY_SHOTS_END) {
        func_80043998(what, by);
    } else if (what >= BODY_WALKS_END && what < 28 && what != 16) {
        func_80043B70(what, by);
    } else if (what == BODY_BUMP) {
        SVec bump;
        bump.x = D_800B77C4.x;
        bump.y = D_800B77C4.y;
        bump.z = D_800B77C4.z;
        D_8007A7A8->carried.x = bump.x * D_8007A7A8->time >> 12;
        D_8007A7A8->carried.y = bump.y * D_8007A7A8->time >> 12;
        D_8007A7A8->to.x += D_8007A7A8->carried.x;
        D_8007A7A8->to.y += D_8007A7A8->carried.y;
        D_8007A7A8->speed = (D_8007A7A8->speed << 11) >> 12;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800437AC);
#else
void func_80010BEC(s32 vibration);
void func_8002ECE8(s32 id, s32 flags);
void func_8004BA4C(s32 kind);  /* a sound, one of three of that kind */
void func_8004BACC(SVec* at);  /* (nothing) */
s32 func_8004BAD4(SVec* at);   /* sparks */
/* His blade is touched: it has met another one, or stops a blow or a shot. */
void func_800437AC(s32 what, Body* by) {
    SVec at;
    s32 back, vibration;
    if (D_8007A7A8->action == FN(8004703C)) {
        func_80010BEC(7);
        func_8004BA4C(0);
        D_8007A7A8->blocked = 1;
        return;
    }
    if (D_8007A7A8->action == FN(800471FC)) {
        if (D_800B77C4.part != 0 && D_800B77C4.byPart != 0) {
            func_80010BEC(7);
            func_8002B5F0(D_8007A7A8->body, D_8007A7A8->bladeBone, &at);
            func_8004BA4C(3);
            func_8004BACC(&at);
            func_8004BAD4(&at);
        }
        return;
    }
    if ((D_8007A7A8->state == D_8007A848 || D_8007A7A8->airStrike == 1) && D_8007A7A8->parries <= 0) {
        D_8007A7A8->parries = 0x4CC;
        if (what == 2 || what == 3) {
            func_8004BA4C(2);
            func_80010BEC(5);
        } else if (what == 33 || what == 37) {
            func_8004BA4C(3);
            func_80010BEC(6);
        }
        func_8002B5F0(D_8007A7A8->body, D_8007A7A8->bladeBone, &at);
        func_8004BACC(&at);
        func_8004BAD4(&at);
        func_80043E8C(0x100, by);
    } else if (D_8007A7A8->state == D_8007A868 && D_8007A7A8->parries <= 0 && (what == 2 || what == 3)) {
        func_80010BEC(12);
        D_8007A7A8->parries = 0x4CC;
        func_8002ECE8(0x8134, 0x200);
        func_80043E8C(0x200, by);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043998);
#else
extern s32 D_800B88B0;         /* how often he was hurt (Skills.unk0[4], level.c) */
void func_8004E200(s32 less);  /* health */
void func_80043CE0(Body* by, s32 force);
void func_8004ECE8(s32 unused, SVec* at, s32 what); /* something at a place (level.c) */
#define SOUND_HURT 0x8135
/* a shot (or a blow) hurts him */
void func_80043998(s32 what, Body* by) {
    s32 damage, force, groan;
    if (D_8007A7A8->hurt > 0 || D_8007A7A8->shield > 0) {
        return;
    }
    if (D_8007A7A8->action == FN(800471FC) && ++D_8007A7A8->hits < 3) {
        return;
    }
    if (by != NULL && by->side == 9) {
        return;
    }
    func_80051F80(D_800B77C4.weapon, 1, &damage, NULL, NULL, &force);
    D_8007A7A8->hurt = 0x400;
    D_800B88B0++;
    func_8004E200(damage);
    func_80010BEC(damage < 5 ? 1 : damage < 10 ? 2 : 3);
    do {
        groan = (u32)rand() % 3;
    } while (groan == D_8007A7A8->lastGroan);
    func_8002ECE8(SOUND_HURT, 0);
    D_8007A7A8->lastGroan = groan;
    func_80043CE0(by, force * 4);
    if (what == 33 && D_800B77C4.unk18 != 0) {
        SVec at;
        func_8002B5F0(D_8007A7A8->body, D_800B77C4.unk18, &at);
        func_8004ECE8(0, &at, 7);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043B70);
#else
#define ITEM_SHIELD 10
#define ITEM_HEALTH 13  /* to 15 (func_8004E0CC) */
#define ITEM_WEAPONS 17 /* to 27: weapon 2 on */
#define SOUND_TAKEN 0x8136
s32 func_8004E0CC(s32 item); /* he is better; 0: he was well */
s32 func_8004E170(s32 item); /* he has more for a weapon; 1 */
void func_80046054(s32 how, s32 weapon); /* another weapon; 2: this one */
s32 func_80021C70(Body* b, void* owner); /* a halo; -1: there are too many */
/* something lies there, and he picks it up */
void func_80043B70(s32 what, Body* by) {
    s32 taken = 0; /* (not set in the original if it is nothing of these) */
    if (by->flags & BODY_TAKEN) {
        return;
    }
    if (what >= ITEM_HEALTH && what < 16) {
        taken = func_8004E0CC(what);
    } else if (what >= ITEM_WEAPONS && what < 28) {
        taken = func_8004E170(what);
        if (D_8007A7A8->weapon == 0) {
            func_80046054(2, what - 15);
        }
    } else if (what == ITEM_SHIELD) {
        D_8007A7A8->body->halo = func_80021C70(D_8007A7A8->body, NULL);
        D_8007A7A8->shield = 0x64000;
        taken = 1;
    }
    if (taken == 1) {
        func_8002ECE8(SOUND_TAKEN, 0);
        by->flags |= BODY_TAKEN;
        D_800B77C4.who = by;
        D_800B77C4.byPart = 0;
        D_800B77C4.part = 0;
        D_800B77C4.what = BODY_PLAYER;
        D_800B77C4.by = D_8007A7A8->body;
        tell(by);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043CE0);
#else
/* a shot throws him so far, the way it flew; and from which side it came */
void func_80043CE0(Body* by, s32 force) {
    if (by != NULL) {
        SVec way, side;
        s32 sine = -func_80084ADC(by->angles.y);
        s32 cosine = func_80084AD8(by->angles.y);
        D_8007A7A8->pushed.x += force * sine >> 12;
        D_8007A7A8->pushed.y += force * cosine >> 12;
        way.x = sine;
        way.y = cosine;
        D_8007A7A8->hurtFront = (D_8007A7A8->ahead.x * way.x >> 12) + (D_8007A7A8->ahead.y * way.y >> 12);
        side.x = -func_80084ADC((D_8007A7A8->around + 0x400) & 0xFFF);
        side.y = func_80084AD8((D_8007A7A8->around + 0x400) & 0xFFF);
        way.x = by->x - D_8007A7A8->at.x;
        way.y = by->y - D_8007A7A8->at.y;
        way.z = by->z - D_8007A7A8->at.z;
        D_8007A7A8->hurtSide = (side.x * way.x >> 12) + (side.y * way.y >> 12);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043E8C);
#else
/* he is pushed away from somebody (NULL: back) */
void func_80043E8C(s32 force, Body* by) {
    s32 way, sine, cosine;
    if (by != NULL) {
        way = ratan2(by->x - D_8007A7A8->at.x, D_8007A7A8->at.y - by->y) & 0xFFF;
    } else {
        way = (D_8007A7A8->around + 0x800) & 0xFFF;
    }
    sine = -func_80084ADC(way);
    cosine = func_80084AD8(way);
    D_8007A7A8->pushed.x += force * sine >> 12;
    D_8007A7A8->pushed.y += force * cosine >> 12;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043F84);
#else
void func_8004BA44(void); /* (nothing) */
void func_80022194(s32 halo); /* it goes out */
void func_8004E280(s32 weapon); /* the one that is shown */
void func_8004428C(void);
void func_80044394(void);
void func_800445E8(void);
void func_80044948(void);
void func_8004479C(void);
void func_80044888(void);
static inline void runOut(s32* timer) {
    if (*timer > 0) {
        *timer -= D_800B7780;
    }
}
/* the second of what he does in a frame: the time goes on */
void func_80043F84(void) {
    func_8004BA44();
    func_8004428C();
    D_8007A7A8->anim = D_8007A7A8->body->anim;
    D_8007A7A8->anim2 = D_8007A7A8->body->anim2;
    D_8007A7A8->time = D_800B7780;
    D_8007A7A8->frames = (D_8007A7A8->time << 12) / 136;
    runOut(&D_8007A7A8->wait);
    runOut(&D_8007A7A8->gunWait);
    runOut(&D_8007A7A8->parries);
    runOut(&D_8007A7A8->unk98);
    runOut(&D_8007A7A8->unk1EC);
    runOut(&D_8007A7A8->groans);
    runOut(&D_8007A7A8->jumpWait);
    runOut(&D_8007A7A8->unk9C);
    if (D_8007A7A8->shield != 0) {
        D_8007A7A8->shield -= D_800B7780;
        if (D_8007A7A8->shield <= 0) {
            D_8007A7A8->shield = 0;
            func_80022194(D_8007A7A8->body->halo);
            D_8007A7A8->body->halo = -1;
        }
    }
    func_80044394();
    func_800445E8();
    func_80044948();
    func_8004479C();
    func_80044888();
    func_8004E280(D_8007A7A8->weapon);
    if (D_8007A7A8->action != NULL) {
        D_8007A7A8->action();
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80044204);
#else
extern s32 D_800B6AE4; /* the player cannot die */
extern s32 D_800B6AD8; /* what becomes of the level (main.c) */
/* the first: is he dead? */
void func_80044204(void) {
    if (D_8007788C == 0 && D_80077890 == 0 && D_800B6AE4 != 1) {
        if ((u32)D_800B6AD8 >= 6) {
            func_8004ACF0(4);
        } else if (D_800B2F10->health <= 0) {
            func_8004ACF0(0);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_8004428C);
#else
#define ANIM_GESTURES 43 /* three */
s32 func_8002A1A0(Body* b, s32 n, s32 how); /* a second animation, with the first */
void func_8002B884(Body* b, s32 time, s32 fades); /* that goes */
/* he speaks: one gesture after the other, never twice the same, until nothing is to be heard any more */
void func_8004428C(void) {
    if (!D_8007A7A8->speaks || D_8007A7A8->action != NULL) {
        return;
    }
    if (D_8007A7A8->anim2 >= ANIM_GESTURES && D_8007A7A8->anim2 < ANIM_GESTURES + 3) {
        if (func_8004C3A4() != 1) {
            func_8002B884(D_8007A7A8->body, 0x333, 1);
            D_8007A7A8->body->anim2 = 0;
            D_8007A7A8->speaks = 0;
            D_8007A7A8->speech = 0;
        }
    } else {
        s32 gesture;
        do {
            gesture = (u32)rand() % 3;
        } while (gesture == D_8007A7A8->gesture);
        D_8007A7A8->gesture = gesture;
        func_8002A1A0(D_8007A7A8->body, gesture + ANIM_GESTURES, ANIM_BLENDS);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80044394);
#else
#define FACE_HURTS 0x400
extern s32 D_800B6AC8; /* how high the water is at the player */
extern s32 D_800B6AD0; /* (and where func_8005F838 looked the last time) */
extern struct {
    u32 color, unk4;
} D_800792FC[]; /* by level */
void func_800578F0(SVec* at, Hero* hero, u32 color); /* the light at a place */
void func_8002D58C(SVec* at, FaceHit* hit);          /* what is under it */
/* what he stands on: if that moves, he goes with it; it may hurt him */
void func_80044394(void) {
    SVec corner;
    s32 thing = D_8007A7A8->hero.under.thing;
    corner.x = D_8007A7A8->hero.under.corner.x;
    corner.y = D_8007A7A8->hero.under.corner.y;
    corner.z = D_8007A7A8->hero.under.corner.z;
    func_8005F838(&D_8007A7A8->at);
    D_800B6AC8 = D_800B6AD0;
    func_800578F0(&D_8007A7A8->at, &D_8007A7A8->hero, D_800792FC[D_800B6AD4].unk4);
    func_8002D58C(&D_8007A7A8->at, &D_8007A7A8->hero.under);
    if (D_8007A7A8->hero.under.thing != 0 && D_8007A7A8->hero.under.thing == thing) {
        SVec moved;
        moved.x = D_8007A7A8->hero.under.corner.x - corner.x;
        moved.y = D_8007A7A8->hero.under.corner.y - corner.y;
        moved.z = D_8007A7A8->hero.under.corner.z - corner.z;
        D_8007A7A8->at.x += moved.x;
        D_8007A7A8->at.y += moved.y;
        D_8007A7A8->at.z += moved.z;
        bodyTo(&D_8007A7A8->at);
    }
    if (D_8007A7A8->hero.under.face != 0 && (FACE_FLAGS(D_8007A7A8->hero.under.face) & FACE_HURTS) &&
        D_8007A7A8->hurt <= 0) {
        func_8004E200(3);
        D_800B88B0++;
        D_8007A7A8->hurt = 0x333;
        func_8002ECE8(SOUND_HURT, 0);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800445E8);
#else
/* he staggers: the further from its start the less */
void func_800445E8(void) {
    s32 angle;
    if (D_8007A7A8->hurt == 0) {
        return;
    }
    angle = D_8007A7A8->hurt * 853 >> 12;
    func_8002B840(D_8007A7A8->body, 3, D_8007A7A8->hurtFront < 0 ? angle : -angle);
    angle = D_8007A7A8->hurt * 568 >> 12;
    func_8002B7B4(D_8007A7A8->body, 0, (D_8007A7A8->hurtFront < 0) == (D_8007A7A8->hurtSide > 0) ? angle : -angle);
    D_8007A7A8->hurt -= D_8007A7A8->time;
    if (D_8007A7A8->hurt < 0) {
        D_8007A7A8->hurt = 0;
        func_8002B840(D_8007A7A8->body, D_8007A7A8->headBone, 0);
        func_8002B7B4(D_8007A7A8->body, D_8007A7A8->rootBone, 0);
    }
}
#endif
