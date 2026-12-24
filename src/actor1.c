#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_800311A0);
#else
#include "actor.h"
#include "shot.h"
#include "task.h"

#define ACTORS_VERSION 7
/* the game's flags, a bit each: what was done, and what one has (menu2.c); */
#define FLAGS 10000
typedef struct {
    u8 bits[FLAGS / 8];
} GameFlags;
SIZE(GameFlags, 1250);
extern GameFlags D_800B7D0C;
extern GameFlags D_800B7828; /* and as they were when the level began */
extern List* D_8007A144;     /* the actors */
/* four numbers of the scripts' that can be something else for a while (func_80040A90): what they are, until when, what
 * they were */
extern s32 D_800B81F8[4], D_800B8214[4], D_800B8224[4];
/* The enemies in a saved game: this, the flags (twice), each enemy with what its body looks like, each spawn */
typedef struct {
    /* 0x00 */ s32 count, spawnCount;
    /* 0x08 */ s32 numbers[4], before[4], until[4];
} SavedActors; /* size = 0x38 */
SIZE(SavedActors, 0x38);
typedef struct {
    /* 0x00 */ s16 number, state;
    /* 0x04 */ s32 flags;
    /* 0x08 */ s16 health, scriptNumber, stepNumber, unk30;
    /* 0x10 */ s16 vars[5];
    /* 0x1A */ s16 text;
    /* 0x1C */ s32 timer, unk44;
    /* 0x24 */ s16 label, labels[3];
    /* 0x2C */ s8 stateBefore;
    /* 0x2D */ u8 unk11C, unk11D, unk11F;
    /* 0x30 */ u8 walks;
    /* 0x31 */ s8 moves;
    /* 0x32 */ s16 speed, angle, angleTo, turns;
    /* 0x3A */ u16 what;
    /* 0x3C */ SVec to, lean, at, v; /* (their pads are not set, */
    /* 0x5C */ s16 anim, animNext;
    /* 0x60 */ s32 unk60;            /* nor this) */
    /* 0x64 */ s32 time;
    /* 0x68 */ s16 weight, turnSpeed, sight;
    /* 0x6E */ s16 lookSize;         /* what follows; 0: nothing */
    /* 0x70 */ s32 halo;             /* less than 0: none */
    /* 0x74 */ u32 haloColor;
    /* 0x78 */ s32 haloSize;
    /* 0x7C */ s16 frames, unk7E;    /* (nor this) */
} SavedActor; /* size = 0x80 */
AT(SavedActor, stateBefore, 0x2C);
AT(SavedActor, to, 0x3C);
AT(SavedActor, time, 0x64);
AT(SavedActor, halo, 0x70);
AT(SavedActor, frames, 0x7C);
SIZE(SavedActor, 0x80);
typedef struct {
    u16 made, flags;
} SavedSpawn;
#define SAVED_FIRST ((s32)(sizeof(SavedActors) + 2 * sizeof(GameFlags)))
void* func_8004E4F8(List* list); /* from the first one on: */
void* func_8004E50C(List* list); /* the next one */
s32 func_80051DA4(Task* task, s32 size, s32 version); /* the head of a part's data into the saved game, */
s32 func_80051E0C(void* data, s32 size);              /* and data */
s32 func_80051E84(void* to, s32 size);                /* data from there; 0: there is no more */
s32 func_8002BA78(Body* b, void** save);              /* what a body looks like (body.c): the size; where it is */
s32 func_8002BC08(Body* b, void* save);
u32 func_8002212C(s32 halo);
s32 func_80022150(s32 halo);
/* they are saved */
s32 func_800311A0(Task* task) {
    SavedActors head;
    SavedActor saved;
    SavedSpawn savedSpawn;
    void* look;
    Actor* actor;
    s32 i, count, size, spawnCount;
    /* Those that are only seen do not set these three: they get what the one before them had, and the first of them all
     * this. (In the original it is what was on the stack, an address, and as such less than 0: no halo. They are read.) */
    saved.halo = -1;
    saved.haloColor = 0;
    saved.haloSize = 0;
    size = SAVED_FIRST;
    count = 0;
    func_8004E4F8(D_8007A144);
    while ((actor = func_8004E50C(D_8007A144)) != NULL) {
        count++;
        size += sizeof(SavedActor);
        if (actor->state != ACTOR_NO_BODY && !(actor->flags & ACTOR_PICTURE)) {
            size += func_8002BA78(actor->body, &look);
        }
    }
    spawnCount = D_8009A9A0->spawnCount;
    func_80051DA4(task, size + spawnCount * sizeof(SavedSpawn), ACTORS_VERSION);
    head.count = count;
    head.spawnCount = spawnCount;
    for (i = 0; i < 4; i++) {
        head.numbers[i] = D_800B81F8[i];
        head.before[i] = D_800B8224[i];
        head.until[i] = D_800B8214[i];
    }
    func_80051E0C(&head, sizeof(head));
    func_80051E0C(&D_800B7D0C, sizeof(D_800B7D0C));
    func_80051E0C(&D_800B7828, sizeof(D_800B7828));
    func_8004E4F8(D_8007A144);
    while ((actor = func_8004E50C(D_8007A144)) != NULL) {
        saved.number = actor->number;
        saved.scriptNumber = actor->scriptNumber;
        saved.state = actor->state;
        saved.flags = actor->flags;
        saved.stateBefore = actor->stateBefore;
        saved.health = actor->health;
        saved.stepNumber = actor->stepNumber;
        saved.unk30 = actor->place;
        for (i = 0; i < 5; i++) {
            saved.vars[i] = actor->vars[i];
        }
        saved.timer = actor->timer;
        saved.unk44 = actor->unk44;
        saved.text = actor->text;
        saved.label = actor->label;
        saved.labels[0] = actor->labels[0];
        saved.labels[1] = actor->labels[1];
        saved.labels[2] = actor->labels[2];
        saved.moves = actor->moves;
        saved.speed = actor->speed;
        saved.angle = actor->angle;
        saved.angleTo = actor->angleTo;
        saved.turns = actor->turns;
        saved.walks = actor->walks;
        saved.to.x = actor->to.x;
        saved.to.y = actor->to.y;
        saved.to.z = actor->to.z;
        saved.lean.x = actor->lean.x;
        saved.lean.y = actor->lean.y;
        saved.lean.z = actor->lean.z;
        saved.at.x = actor->at.x;
        saved.at.y = actor->at.y;
        saved.at.z = actor->at.z;
        saved.v.x = actor->v.x;
        saved.v.y = actor->v.y;
        saved.v.z = actor->v.z;
        saved.anim = actor->anim;
        saved.animNext = actor->animNext;
        saved.time = actor->time;
        saved.weight = actor->weight;
        saved.turnSpeed = actor->turnSpeed;
        saved.sight = actor->sight;
        saved.what = actor->what;
        saved.frames = actor->frames;
        saved.unk11C = actor->unk11C;
        saved.unk11D = actor->unk11D;
        saved.unk11F = actor->unk11F;
        saved.lookSize = 0;
        if (actor->state != ACTOR_NO_BODY && !(actor->flags & ACTOR_PICTURE)) {
            Body* body = OR_RAM(actor->body); /* (always there, as far as one can see) */
            saved.halo = body->halo;
            if (saved.halo >= 0) {
                saved.haloColor = func_8002212C(saved.halo);
                saved.haloSize = func_80022150(saved.halo);
            }
            saved.lookSize = func_8002BA78(actor->body, &look);
        }
        func_80051E0C(&saved, sizeof(saved));
        if (saved.lookSize != 0) {
            func_80051E0C(look, saved.lookSize);
        }
    }
    for (i = 0; i < spawnCount; i++) {
        Spawn* s = D_8009A9A0->spawns[i];
        savedSpawn.made = s->made;
        savedSpawn.flags = s->flags;
        func_80051E0C(&savedSpawn, sizeof(savedSpawn));
    }
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_80031658);
#else
s32 func_80031100(void);                              /* all actors go */
Actor* func_80037F94(Spawn* s, s32 number, s32 script); /* one is made (script -1: the spawn's); NULL: it cannot be */
s32 func_80021C70(Body* b, void* owner);                /* a halo */
void func_800220E8(s32 halo, u32 color);
void func_80022108(s32 halo, s32 size);
void func_800385A8(Actor* actor);                       /* ACTOR_PLAYER: it gets the player's body */
/* An actor goes, and so does its body (why 14: it stays and lies there; 3, and ACTOR_PLAYER: the body stays). Its spawn
 * makes no other one if it is dead (1, 14) */
void func_80038790(Actor* actor, s32 why);
/* the actor's body where it is, */
static inline void moveBody(Body* b, Actor* actor) {
    b->lastX = b->x;
    b->lastY = b->y;
    b->lastZ = b->z;
    b->x = actor->at.x;
    b->y = actor->at.y;
    b->z = actor->at.z;
}
/* and as it stands */
static inline void turnBody(Body* b, Actor* actor) {
    b->lastAngles.x = b->angles.x;
    b->lastAngles.y = b->angles.y;
    b->lastAngles.z = b->angles.z;
    b->angles.x = actor->lean.x;
    b->angles.y = actor->lean.y;
    b->angles.z = actor->lean.z;
}
/* and they come back from a saved game */
s32 func_80031658(s32 version) {
    SavedActors head;
    SavedActor saved;
    SavedSpawn savedSpawn;
    s32 look[26]; /* (as much as the original has; body.c's is 28 bytes) */
    s32 i, spawnCount;
    s32 answer = TASK_DONE;
    if (version != ACTORS_VERSION) {
        return TASK_FAILED;
    }
    func_80031100();
    if (func_80051E84(&head, sizeof(head)) == 0) {
        return TASK_FAILED;
    }
    for (i = 0; i < 4; i++) {
        D_800B8214[i] = head.until[i];
        D_800B8224[i] = head.before[i];
        D_800B81F8[i] = head.numbers[i];
    }
    if (func_80051E84(&D_800B7D0C, sizeof(D_800B7D0C)) == 0 || func_80051E84(&D_800B7828, sizeof(D_800B7828)) == 0) {
        return TASK_FAILED;
    }
    for (i = 0; i < head.count; i++) {
        Spawn* s;
        Actor* actor;
        s32 k;
        if (func_80051E84(&saved, sizeof(saved)) == 0) {
            return TASK_FAILED;
        }
        s = D_8009A9A0->spawns[saved.number];
        if (saved.what == 16) { /* (a crate) */
            s->x = saved.at.x;
            s->y = saved.at.y;
            s->z = saved.at.z;
        }
        actor = func_80037F94(s, saved.number, saved.scriptNumber);
        if (actor == NULL) {
            return TASK_FAILED;
        }
        s->made = 1;
        actor->number = saved.number;
        actor->state = saved.state;
        actor->flags = saved.flags;
        actor->stateBefore = saved.stateBefore;
        actor->health = saved.health;
        actor->stepNumber = saved.stepNumber;
        actor->place = saved.unk30;
        for (k = 0; k < 5; k++) {
            actor->vars[k] = saved.vars[k];
        }
        actor->timer = saved.timer;
        actor->unk44 = saved.unk44;
        actor->text = saved.text;
        actor->label = saved.label;
        actor->labels[0] = saved.labels[0];
        actor->labels[1] = saved.labels[1];
        actor->labels[2] = saved.labels[2];
        actor->moves = saved.moves;
        actor->speed = saved.speed;
        actor->angle = saved.angle;
        actor->angleTo = saved.angleTo;
        actor->turns = saved.turns;
        actor->walks = saved.walks;
        actor->to.x = saved.to.x;
        actor->to.y = saved.to.y;
        actor->to.z = saved.to.z;
        actor->lean.x = saved.lean.x;
        actor->lean.y = saved.lean.y;
        actor->lean.z = saved.lean.z;
        actor->at.x = saved.at.x;
        actor->at.y = saved.at.y;
        actor->at.z = saved.at.z;
        actor->v.x = saved.v.x;
        actor->v.y = saved.v.y;
        actor->v.z = saved.v.z;
        actor->anim = saved.anim;
        actor->animNext = saved.animNext;
        actor->time = saved.time;
        actor->weight = saved.weight;
        actor->turnSpeed = saved.turnSpeed;
        actor->sight = saved.sight;
        actor->frames = saved.frames;
        actor->unk11C = saved.unk11C;
        actor->unk11D = saved.unk11D;
        actor->unk11F = saved.unk11F;
        actor->until = 0;
        if (actor->state != ACTOR_NO_BODY) {
            Body* body = OR_RAM(actor->body); /* (none: ACTOR_PLAYER, before func_800385A8) */
            moveBody(body, actor);
            turnBody(body, actor);
            body->weight = actor->weight;
            if (saved.halo >= 0) {
                body->halo = func_80021C70(actor->body, actor);
                func_800220E8(body->halo, saved.haloColor);
                func_80022108(body->halo, saved.haloSize);
            }
            if (saved.what != 0) {
                actor->what = saved.what;
                body->what = actor->what;
            }
            if (actor->flags & ACTOR_PLAYER) {
                func_800385A8(actor);
            }
        }
        if (saved.lookSize > 0) {
            if (func_80051E84(look, saved.lookSize) == 0) {
                return TASK_FAILED;
            }
            func_8002BC08(actor->body, look);
        }
        if (actor->state == ACTOR_DEAD) {
            func_80038790(actor, 1);
        }
    }
    spawnCount = head.spawnCount;
    if (D_8009A9A0->spawnCount < spawnCount) {
        spawnCount = D_8009A9A0->spawnCount;
        answer = TASK_FAILED;
    }
    for (i = 0; i < spawnCount; i++) {
        Spawn* s = D_8009A9A0->spawns[i];
        if (func_80051E84(&savedSpawn, sizeof(savedSpawn)) == 0) {
            return TASK_FAILED;
        }
        s->made = savedSpawn.made;
        s->flags = (s->flags & 0xFFFF0000) | savedSpawn.flags;
    }
    return answer;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_80031CF4);
#else
/* a saved game was loaded: those that stand still (a gun the player is at: func_80030FA8) are where they were */
s32 func_80031CF4(void) {
    Actor* actor;
    func_8004E4F8(D_8007A144);
    while ((actor = func_8004E50C(D_8007A144)) != NULL) {
        if (actor->state == ACTOR_HALTED) {
            turnBody(actor->body, actor);
            moveBody(actor->body, actor);
        }
    }
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_80031E2C);
#else
extern s32 D_800B7804;             /* they stand still */
extern s32 D_800B8210, D_800B820C; /* how many there are in this frame, and the most there have been */
extern s32 D_8007A1C0;             /* so many frames yet (func_80030F8C) */
extern s32 D_8007A148;
Body* func_80042E0C(void);         /* the player; NULL: he is not there */
void func_80037E0C(void);          /* those come that are to be there */
s32 func_8002B8FC(Body* b, s32 what);          /* which of its animations is for that? 0: none */
#define ANIM_DIES 1
#define ANIM_HIT 2
#define ANIM_THROWN 3
#define ANIM_LANDS 5
AnimTrack* func_8002A510(Body* b, s32 second); /* the track it is on */
s32 func_8002138C(Body* b);                    /* lightning is all over it */
void func_80028E78(FaceHit* under, SVec* at, s32 angle, s32 turns); /* (the player's camera wants to know) */
void func_8003289C(Actor* actor);
void func_8003409C(Actor* actor);
void func_8003462C(Actor* actor);
s32 func_800326B8(Actor* actor);
void func_80038928(void);
void func_80038960(Actor* actor);
void func_80038A6C(void);
void func_80038B38(Actor* actor);
void func_80038B4C(void);
s32 func_800395C4(Actor* actor, s32 thrown); /* it falls: 1: it is down */
void func_8003E5EC(Actor* actor);            /* its body hits nobody */
void func_80040AF4(void);
void func_800417F4(Actor* actor);
void func_80041818(Actor* actor);
s32 func_8004BB0C(void);                     /* the player can act */
void func_8004BECC(SVec* at, s32 angle);     /* the player's place */
/* has its animation come to its end? */
static inline s32 animEnded(Actor* actor) {
    return func_8002A510(actor->body, 0)->marks & MARK_ENDED;
}
/* the process: all of them, in each frame */
s32 func_80031E2C(void) {
    Body* player;
    Actor* actor;
    s32 anim;
    if (!D_800B7790->started) {
        D_800B7790->touched = FN(80035048);
        D_800B7790->started = 1;
    }
    if (D_800B7804) {
        return D_8007A148;
    }
    player = func_80042E0C();
    func_80038928();
    func_80040AF4();
    func_80037E0C();
    func_8004E4F8(D_8007A144);
    D_800B8210 = 0;
    while ((actor = func_8004E50C(D_8007A144)) != NULL) {
        D_800B8210++;
        if (actor->state == ACTOR_HALTED) {
            continue;
        }
        if (actor->flags & ACTOR_PLAYER) {
            if (func_8004BB0C()) {
                func_800385A8(actor);
                actor->state = ACTOR_ACTS;
            } else if (actor->state == ACTOR_NO_BODY) {
                continue;
            }
            func_8004BECC(&actor->at, actor->angle);
        }
        if (actor->flags & 0x8000) {
            func_80038B38(actor);
        }
        func_8003409C(actor);
        switch (actor->state) {
        case ACTOR_ACTS:
            func_8003289C(actor);
            break;
        case ACTOR_HIT:
        case ACTOR_HIT_10:
            if ((actor->flags & ACTOR_KNOWS_HIT) || actor->health <= 0) {
                actor->state = ACTOR_ACTS;
                break;
            }
            anim = func_8002B8FC(actor->body, ANIM_HIT);
            if (anim == 0) {
                actor->state = ACTOR_DAZED;
            } else if (actor->anim != anim) {
                actor->animNext = anim;
            } else if (animEnded(actor)) {
                actor->until = 0;
                func_8002A510(actor->body, 0)->marks &= ~MARK_ENDED;
                actor->state = ACTOR_ACTS;
            }
            break;
        case ACTOR_DAZED:
            if (actor->until < D_8009A9A0->time || actor->health <= 0) {
                actor->state = ACTOR_ACTS;
            }
            break;
        case ACTOR_THROWN:
            if (func_800326B8(actor) == 0) {
                actor->state = ACTOR_THROWN_7;
                actor->flags &= ~ACTOR_FLIES;
                actor->v.z -= 2;
                if (actor->moves >= 2 || actor->health <= 0) {
                    actor->state = ACTOR_ACTS;
                }
            }
            break;
        case ACTOR_THROWN_7:
            if (actor->under.distance == FAR_AWAY || actor->under.distance < -384) {
                actor->time = 0;
                actor->state = ACTOR_FALLS;
            }
            if (func_800395C4(actor, 1)) {
                actor->state = ACTOR_LANDS;
                if (actor->flags & ACTOR_KNOWS_FORCE) {
                    actor->state = ACTOR_ACTS;
                }
            }
            break;
        case ACTOR_FALLS:
            actor->flags &= ~ACTOR_STANDS;
            if (func_800395C4(actor, 0)) {
                actor->state = ACTOR_LANDS;
                if (actor->health <= 0) {
                    actor->state = (actor->flags & ACTOR_KNOWS_DEATH) ? ACTOR_ACTS : ACTOR_GOES_13;
                }
            } else {
                if (actor->v.z < -2303 && (u32)actor->time < 4096) {
                    actor->time = 4505;
                }
                if ((u32)actor->time > 6144) {
                    actor->health = 0;
                    actor->state = ACTOR_ACTS;
                }
            }
            if (actor->state == ACTOR_ACTS && (actor->flags & ACTOR_SHOCK)) {
                actor->health = 0;
            }
            break;
        case ACTOR_LANDS:
            actor->animNext = func_8002B8FC(actor->body, ANIM_LANDS);
            if (actor->animNext == 0 || (actor->anim == actor->animNext && animEnded(actor))) {
                actor->state = ACTOR_ACTS;
            }
            break;
        case ACTOR_DIES:
            actor->body->what = 0;
            actor->body->flags &= ~2;
            func_8003E5EC(actor);
            actor->animNext = func_8002B8FC(actor->body, ANIM_DIES);
            if (actor->anim == actor->animNext) {
                actor->body->skeleton->anim->tracks[actor->body->track].marks |= MARK_HOLD;
            }
            if (actor->animNext <= 0 || (actor->anim == actor->animNext && animEnded(actor))) {
                func_8002A510(actor->body, 0)->marks &= ~MARK_ENDED;
                actor->state = ACTOR_DEAD;
            }
            break;
        case ACTOR_DEAD:
            actor->body->what = 0;
            actor->body->flags &= ~2;
            if ((u32)actor->time <= 0xB4000) {
                break;
            } /* and after a while it goes: */
        case ACTOR_GOES:
        case ACTOR_GOES_13:
            actor->stateBefore = 1;
            break;
        case ACTOR_SHOCKED:
            if (func_8002138C(actor->body) == 0) {
                func_800417F4(actor);
            } else {
                func_80041818(actor);
            }
            break;
        }
        func_8003462C(actor);
        func_80038960(actor);
        if (actor->flags & ACTOR_PLAYER) {
            func_80028E78(&actor->under, &actor->at, actor->angle, actor->turns << 12);
        }
        if (actor->stateBefore == 7) {
            func_80038790(actor, 3);
        } else if (actor->stateBefore != 0) {
            func_80038790(actor, 1);
        } else {
            s32 far = actor->spawn->unk16;
            if (far != 0 && player != NULL && actor->state != ACTOR_CRATE) {
                s32 dx = actor->at.x - player->x;
                s32 dy = actor->at.y - player->y;
                s32 dz = actor->at.z - player->z;
                if ((dx * dx + dy * dy + dz * dz) >> 12 >= (far * far) >> 12) {
                    func_80038790(actor, 0);
                }
            }
        }
    }
    if (D_8007A1C0 != 0) {
        D_8007A1C0--;
    }
    func_80038B4C();
    func_80038A6C();
    if (D_800B820C < D_800B8210) {
        D_800B820C = D_800B8210;
    }
    return D_8007A148;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_8003251C);
#else
/* a new game: nothing was done yet */
void func_8003251C(void) {
    func_8008470C(&D_800B7D0C, 0, sizeof(D_800B7D0C));
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_80032548);
#else
/* a level begins, */
s32 func_80032548(void) {
    D_800B7828 = D_800B7D0C;
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_80032600);
#else
/* and begins again: what was done in it is not */
s32 func_80032600(void) {
    D_800B7D0C = D_800B7828;
    return TASK_DONE;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_800326B8);
#else
/* ACTOR_THROWN: it slows down, 15% in each frame; 0: it does not fly any longer */
s32 func_800326B8(Actor* actor) {
    s32 flies = actor->health > 0;
    SVec push = actor->body->push;
    s32 anim;
    actor->v.x += push.x;
    actor->v.y += push.y;
    actor->v.z += push.z;
    if (actor->under.distance == FAR_AWAY) {
        flies = 0;
    }
    push.x = push.x * 3481 >> 12;
    push.y = push.y * 3481 >> 12;
    push.z = push.z * 3481 >> 12;
    anim = func_8002B8FC(actor->body, ANIM_THROWN);
    if (anim != 0 && actor->anim == anim && animEnded(actor)) {
        flies = 0;
    }
    if ((push.x * push.x >> 12) + (push.y * push.y >> 12) + (push.z * push.z >> 12) < 20) {
        push.x = push.y = push.z = 0;
        if (anim == 0) {
            flies = 0;
        }
    }
    actor->body->push = push;
    return flies;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_8003289C);
#else
/* What the steps of a script are (what & 0x7F). Those that ask are marked ?: if the answer is no it goes on with `other`.
 * d: their data. `whom`: 0: the player, 1: the nearest enemy..., 4 and more: one of spawn->others. */
enum {
    STEP_LABEL = 1,        /* a label is here: its steps are those after it (nobody comes to it itself) */
    STEP_SET_LABEL,        /* the actor has another label from now on: d[0] */
    STEP_GO,               /* ? to whom d[0], with animation d[1], as near as d[2]; it is there */
    STEP_ANIM,             /* ? animation d[1], d[0]: an angle to turn by, 0x8000: to; it is over */
    STEP_NEAR,             /* ? the distance to whom d[0], compared (d[1]) with d[2] */
    STEP_SEES,             /* ? whom d[0], in direction d[1], so wide: d[2] */
    STEP_DEAD,             /* ? (once) */
    STEP_LABEL_BEFORE,     /* it gets the one back that it had before */
    STEP_TO_LABEL,         /* it goes on at its label */
    STEP_END,              /* (with STEP_SHORT) */
    STEP_NOTHING,
    STEP_SET,              /* variable d[0]: d[1] */
    STEP_LESS,
    STEP_MORE,
    STEP_COMPARE,          /* ? variable d[0], compared (d[1]) with d[2] */
    STEP_CHOOSE,           /* one of the STEP_CHOICEs that follow: the one with the value of variable d[0], */
    STEP_CHOICE,           /* or d[0] is CHOOSE_ */
    STEP_NUMBER,           /* the level's (func_80040A90) */
    STEP_NUMBER_IS,        /* ? */
    STEP_NUMBER_FOR,       /* for a time */
    STEP_SHOOT,
    STEP_STRIKE,           /* ? with one hand */
    STEP_STRIKE_2,         /* ? or with the other */
    STEP_DEFEND,
    STEP_SIDESTEP,         /* ? */
    STEP_JUMP,             /* ? */
    STEP_DIE,              /* d[0]: DIE_ */
    STEP_HIT,              /* ? d[0]: 1: by the Force, 2: lightning is all over it, else by anything */
    STEP_HEALTH,           /* ? compared (d[0]) with d[1] */
    STEP_FREE_LINE,        /* ? nothing is between it and whom d[0] */
    STEP_SHOT_NEAR,        /* ? */
    STEP_SPEED,
    STEP_MOVES,
    STEP_WEIGHT,
    STEP_SET_WHAT,         /* what spawn->others[d[0]] is: d[1] */
    STEP_WHAT,             /* ? */
    STEP_TURN_SPEED,
    STEP_ROUTE,            /* it is at a point of its way: d[0] */
    STEP_SET_HEALTH,
    STEP_SIZE,             /* its radius d[0] and height d[1]; 0: its kind's */
    STEP_BONE,             /* a bone is seen, or not */
    STEP_EFFECT,           /* d[0], where bone d[2] is */
    STEP_FLAG,             /* d[0]: which, d[1]: on or off */
    STEP_PART,             /* a bit for spawn->unk38[d[0]] in a table of the level's (as func_8002D400) */
    STEP_FACES,            /* and one for the level's faces of the number spawn->unk3C[d[0]]: d[1] */
    STEP_TRIGGER,
    STEP_EMITTER,
    STEP_TIMER,
    STEP_TIME,             /* ? the time since then, compared (d[0]) with d[1] */
    STEP_SOUND,            /* d[0]; d[1]: how near the camera should be, but it is not kept to (startSound) */
    STEP_CALCULATE,        /* variable d[0], d[1]: how (func_80040BE4), d[2]: with that */
    STEP_ANIM_2,           /* another animation at the same time: d[0]; */
    STEP_ANIM_2_OVER,      /* ? */
    STEP_SPECIAL,          /* ? something of this level's (func_8004D184) */
    STEP_TOUCH,            /* ? as if it had hit whom d[0] */
    STEP_TALK,             /* text d[2], and the player answers: each STEP_ANSWER that follows is one; */
    STEP_ANSWER,           /* it goes on after the one that he has chosen */
    STEP_TALK_END,
    STEP_SAY,              /* text d[1] */
    STEP_SET_DONE,         /* flag d[0] of the game's: d[1]; */
    STEP_DONE,             /* ? */
    STEP_CAMERA,           /* one of the level's: d[0]; less than 0: the player's */
    STEP_IS,               /* ? something: d[0] (func_8004164C) */
    STEP_CAMERA_SCENE,
    STEP_ACT,              /* the player does something where spawn->others[d[1]] is */
    STEP_MAKE,             /* spawn->others[d[0]] comes, with script d[1] */
    STEP_PART_ON,
    STEP_PART_OFF,
    STEP_FACES_ON,
    STEP_FACES_OFF,
    STEP_71,               /* (there is none) */
    STEP_DONE_ON,
    STEP_DONE_OFF,
    STEP_SIGHT
};
#define STEP(S) ((S)->what & 0x7F)
#define CHOOSE_ANY 5     /* any but the one before, */
#define CHOOSE_NEXT 6    /* or the one after it (`other` is its number) */
#define CHOOSE_NONE 999999
#define TALK_NONE 2      /* (what comes of STEP_TALK) */
enum { DIE_GOES, DIE_1, DIE_PIECES, DIE_SHOT_36, DIE_EXPLODES, DIE_LIES, DIE_PIECES_6, DIE_2 };
/* An s16 that is a structure of its own, by value: the original has it in the register's upper half */
#define ALONE(X) ((X) << 16)
#define OVER_PLAYS 2
extern s32 D_800B6AD8;   /* the game is over (main.c) */
extern s32 D_800B8234;   /* the actor's stepNumber before; nobody reads it, nor these: */
extern s32 D_800B7824;
extern s32 D_800B7800;   /* (func_80038960) how far the nearest one is, */
extern Actor* D_800B7820; /* and who */
extern s32 D_800B7818;   /* a script was not understood */
extern s16 D_800B77FC;   /* a sound's channel nobody asks for */
extern Body* D_800B84F4; /* who talks, */
extern s32 D_800B84F8;   /* if somebody does */
s32 ratan2(s32 y, s32 x);
s32 func_80028858(s32 from, s32 to); /* how far an angle is from another: -2048..2048 */
void func_8003500C(Actor* actor, s32 what, s32 unused, s32 bone);
/* the steps: the script's */
s32 func_80038BB4(Actor* actor, s32 whom, s32 anim, s32 near);
s32 func_80040934(Actor* actor, s32 goesOn);
s32 func_80040018(Actor* actor, s32 whom, s32 compare, s32 distance);
s32 func_8003ACA4(Actor* actor, s32 whom, s32 direction, s32 width);
s32 func_80039E94(Actor* actor, SVec* at, s32 whom); /* where he is; 0: he is not there */
s32 func_80040B70(s32 a, s32 how, s32 b);            /* compares, */
s32 func_80041DEC(s32 a, s32 how, s32 b);            /* the same, */
void func_80040BE4(s16* a, s32 how, s32 b);          /* and calculates */
void func_80040A44(s32 n, s32 number);
s32 func_80040A6C(s32 n, s32 number);
void func_80040A90(s32 n, s32 number, s32 time);
void func_8003BDDC(Actor* actor, s32 a, s32 b, s32 c, s32 d);
s32 func_8003E61C(Actor* actor, s32 whom, s32 b, s32 c, s32 bone);
void func_8003F5B0(Actor* actor, s32 a, s32 b, s32 c);
void func_8003F310(Actor* actor, s32 anim);
s32 func_80039B80(Actor* actor, s32 anim, s32 speed);
s32 func_80039798(Actor* actor, s32 anim, s32 speed, s32 a);
s32 func_8003B5F4(Actor* actor, s32 whom);
s32 func_8003F164(Actor* actor, s32 compare, s32 distance);
void func_80041C2C(Actor* actor, s32 point);
void func_80040D08(void);
s32 func_80040D10(Actor* actor, s32 whom, s32 a, s32 b, s32 c, s32 d);
s32 func_8004D184(Actor* actor, u32 what, s32 a, s32 b);
s32 func_8004164C(Actor* actor, s32 what, s32 a);
/* the level's */
Actor* func_80030FE0(s32 n);                     /* who has come from spawn n */
void func_80040800(Actor* actor, s32 on, s32 n);
void func_80040844(Actor* actor, s32 on, s32 n);
void func_80040888(Actor* actor, s32 on, s32 n);
void func_800408F0(Actor* actor, s32 on, s32 n);
s32 func_8003ABD8(Actor* actor, s16* at, s32 near); /* 1: it is near; else less than 0 */
s32 func_8002EEC4(s32 n);                        /* a sound that goes on (SND_...) */
void func_8002DFB0(s32 n, s16* owner, SVec* at); /* one of the level's sounds begins */
void func_80039DF0(s32 n, SVec* at, Body** b);   /* where the one from spawn n is */
void func_80042D40(s32 what, s16* at, s32 angle);
/* the body */
s32 func_80029FC4(Body* b, s32 anim, s32 how);   /* one of its animations begins, */
s32 func_8002A1A0(Body* b, s32 anim, s32 how);   /* another one over it */
#define ANIM_BLENDS 4
void func_8002C4E4(Body* b, s32 bone, s32 how);
void func_8002F340(Skeleton* s);                 /* it comes apart */
/* the camera, */
void func_8002995C(s32 n);
void func_80029974(void);
void func_8001185C(s32 a);
/* and talking (hud.c) */
s32 func_8004C640(s32 a);        /* somebody talks (as important as that) */
void func_8004C5D0(s32 a);
s32 func_8004C60C(s32 a);
s32 func_8004C3A4(void);
void func_8004CE50(void);
void func_8004C218(Body* b, s32 camera, s32 text, SVec* at);
void func_8004CDFC(s32 text);    /* an answer to choose, */
s32 func_8004CE70(s32 text);     /* and it was chosen */
void func_8004CEE4(Body* b);
s32 func_8004C360(void);         /* it still speaks */
s32 func_8004C658(Body* b, s32 a);
void func_8004C55C(Body* b);
/* where a step's `other` leads; NULL: nowhere */
static inline ScriptStep* otherStep(Actor* actor, ScriptStep* step) {
    s32 n = step->other;
    if (n == STEP_NONE || n == 0) {
        return NULL;
    }
    n += step - actor->script->steps;
    D_800B8234 = actor->stepNumber;
    actor->stepNumber = n;
    return &actor->script->steps[n];
}
/* it has another label (0 frames ago) */
static inline void setLabel(Actor* actor, s32 label) {
    if (actor->label != label) {
        actor->labels[2] = actor->labels[1];
        actor->labels[1] = actor->labels[0];
        actor->labels[0] = actor->label;
        actor->label = label;
        actor->flags &= ~(ACTOR_JUMPING | ACTOR_FALLING | ACTOR_WAY_ROUND);
    }
    actor->frames = 0;
}
/* STEP_CHOOSE: does it go on after one of the STEP_CHOICEs? */
static inline s32 choose(Actor* actor, ScriptStep* step, s32 how) {
    s32 value = CHOOSE_NONE;
    s32 n = CHOOSE_NONE;
    s32 count = 0;
    s32 i;
    ScriptStep* s;
    for (s = step + 1; s != NULL && STEP(s) == STEP_CHOICE; s = otherStep(actor, s)) {
        count++;
    }
    if (how < 5) {
        value = actor->vars[how];
        otherStep(actor, step);
    } else if (how == CHOOSE_ANY) {
        n = 0;
        if (count >= 2) {
            do {
                n = rand() % count;
            } while (n == step->other);
        }
        step->other = n;
    } else if (how == CHOOSE_NEXT) {
        n = step->other;
        if (n >= count) {
            n = 0;
        }
        step->other = n + 1;
    }
    s = step + 1;
    for (i = 0; i < count && s != NULL && STEP(s) == STEP_CHOICE && n >= 0; i++, n--) {
        if (s->data == value || n == 0) {
            actor->step = s;
            return 1;
        }
        s = otherStep(actor, s);
    }
    return 0;
}
/* is the player there to talk to: near, and do they look at each other? */
static inline s32 facesPlayer(Actor* actor) {
    SVec at;
    s32 angle, off;
    if (func_80039E94(actor, &at, ALONE(0)) == 0) {
        return 0;
    }
    angle = ratan2(actor->at.x - at.x, at.y - actor->at.y);
    off = func_80028858(angle, actor->lean.y);
    if (ABS(off) > actor->sight >> 1) {
        return 0;
    }
    off = func_80028858(angle + 2048, func_80042E0C()->angles.y);
    return ABS(off) < 399 && ABS(at.z - actor->at.z) <= 256 && ABS(at.x - actor->at.x) <= 512 &&
           ABS(at.y - actor->at.y) <= 512;
}
/* STEP_TALK: 1: an answer was chosen, 0: not yet, TALK_NONE: there are none */
static inline s32 talk(Actor* actor, ScriptStep* step, s16* d) {
    s32 answer = 0;
    s32 count = 0;
    ScriptStep* s;
    actor->text = d[2];
    func_8004C218(actor->body, d[0], d[2], &actor->at);
    for (s = step + 1; s != NULL && STEP(s) == STEP_ANSWER; s = otherStep(actor, s)) {
        count++;
        func_8004CDFC(s->data);
        if (func_8004CE70(s->data)) {
            func_8004CEE4(actor->body);
            actor->step = s;
            answer = 1;
        }
    }
    actor->animNext = d[1];
    if (func_8004C360() == 0) {
        actor->animNext = 0;
    }
    return count == 0 ? TALK_NONE : answer;
}
/* STEP_DIE */
static inline void die(Actor* actor, s32 how) {
    KEPT SVec at; /* (the sound's channel keeps the address, though it does not look again) */
    if (how != DIE_2) {
        actor->body->what = 0;
        actor->body->flags &= ~2;
    }
    func_8003E5EC(actor);
    switch (how) {
    case DIE_GOES:
        actor->state = ACTOR_GOES;
        break;
    case DIE_PIECES:
    case DIE_PIECES_6:
        func_8002F340(actor->body->skeleton);
        actor->state = ACTOR_DEAD;
        actor->time = 0xA0000;
        func_80038790(actor, 14);
        break;
    case DIE_SHOT_36:
        func_80024D1C(SHOT_36, &actor->at, 0, 0, actor->what);
        actor->state = ACTOR_GOES;
        break;
    case DIE_EXPLODES:
        at.x = actor->at.x;
        at.y = actor->at.y;
        at.z = actor->at.z + 51;
        at.z += (u32)((rand() & 0xFFF) * 51) >> 11;
        at.x += 25 - ((rand() & 0xFFF) * 51 >> 12);
        at.z += 25 - ((rand() & 0xFFF) * 51 >> 12); /* (and nothing to y) */
        func_80024D1C(SHOT_EXPLOSION_MIDDLE, &at, 384, 0, actor->what);
        actor->state = ACTOR_GOES;
        break;
    case DIE_LIES:
        actor->state = ACTOR_DEAD;
        actor->time = 0;
        func_80038790(actor, 14);
        break;
    case DIE_2:
        actor->stateBefore = 2;
        break;
    default:
        actor->stateBefore = 1;
        break;
    }
}
/* STEP_SOUND */
static inline void startSound(Actor* actor, s32 n, s32 near) {
    s16* owner = &D_800B77FC;
    if (n <= 0 || n >= D_8009A9A0->soundCount || (n == actor->soundNumber && actor->sound >= 0)) {
        return;
    }
    if (func_8003ABD8(actor, D_8007A08C->at, near) == 0) {
        return; /* (never: it is less than 0 if the camera is far) */
    }
    if (func_8002EEC4(n)) {
        if (actor->sound >= 0) {
            return;
        }
        owner = &actor->sound;
    }
    actor->soundNumber = n;
    func_8002DFB0(n, owner, &actor->at);
}
static inline void setActorFlag(Actor* actor, s32 flag, s32 on) {
    if (on) {
        actor->flags |= flag;
    } else {
        actor->flags &= ~flag;
    }
}
static inline void setDone(s32 n, s32 on) {
    if (on) {
        D_800B7D0C.bits[n >> 3] |= 1 << (n & 7);
    } else {
        D_800B7D0C.bits[n >> 3] &= ~(1 << (n & 7));
    }
}
/* An actor does what its script says: in each frame from the first step on (what it always looks for: is it dead?), then
 * from its label on (STEP_TO_LABEL), up to a step whose answer is no and that has no other one. So a step that takes time
 * comes in each of these frames, and asks if it is done. */
void func_8003289C(Actor* actor) {
    ScriptStep* step;
    if (actor->number == 79) {
        D_800B7824 = actor->number;
    }
    D_800B8234 = actor->stepNumber;
    actor->stepNumber = 0;
    step = actor->step = &actor->script->steps[1];
    while (step != NULL && step->what != (STEP_END | STEP_SHORT)) {
        s32 what = STEP(step);
        s16* d = (step->what & STEP_SHORT) ? &step->data : &actor->script->data[(u16)step->data];
        s32 answer = 1; /* 0: no; less than 0: it goes on at its label */
        Spawn* s;
        Actor* other;
        AnimTrack* track;
        s32 n;
        switch (what) {
        case STEP_SET_LABEL:
            setLabel(actor, d[0]);
            break;
        case STEP_GO:
            actor->walks = 1;
            answer = func_80038BB4(actor, ALONE(d[0]), d[1], d[2]);
            break;
        case STEP_ANIM:
            actor->animNext = d[1];
            if (actor->anim != actor->animNext) {
                if (d[0] & 0x8000) {
                    actor->angleTo = d[0] & 0xFFF;
                } else {
                    actor->angleTo += d[0] & 0xFFF;
                }
            }
            answer = func_80040934(actor, d[2]);
            break;
        case STEP_NEAR:
            answer = func_80040018(actor, ALONE(d[0]), d[1], d[2]);
            break;
        case STEP_SEES:
            answer = func_8003ACA4(actor, ALONE(d[0]), ALONE(d[1]), ALONE(d[2]));
            break;
        case STEP_DEAD:
            actor->flags |= ACTOR_KNOWS_DEATH;
            answer = 0;
            if (actor->health <= 0 && !actor->unk11F) {
                actor->unk11C = 0;
                actor->unk11D = 0;
                actor->unk11F = 1;
                answer = 1;
            }
            break;
        case STEP_LABEL_BEFORE:
            actor->label = actor->labels[0];
            actor->labels[0] = actor->labels[1];
            actor->labels[1] = actor->labels[2];
            actor->labels[2] = actor->spawn->unk4;
            break;
        case STEP_TO_LABEL:
            answer = -1;
            break;
        case STEP_NOTHING:
        case STEP_CHOICE:
        case STEP_ANSWER:
            break;
        case STEP_SET:
            if (d[0] < 5) {
                actor->vars[d[0]] = d[1];
            }
            break;
        case STEP_LESS:
            if (d[0] < 5 && actor->vars[d[0]] > 0) {
                actor->vars[d[0]]--;
            }
            break;
        case STEP_MORE:
            if (d[0] < 5) {
                actor->vars[d[0]]++;
            }
            break;
        case STEP_COMPARE:
            answer = 0;
            if (d[0] < 5) {
                answer = func_80040B70(actor->vars[d[0]], d[1], d[2]);
            }
            break;
        case STEP_CHOOSE:
            answer = choose(actor, step, d[0]);
            break;
        case STEP_NUMBER:
            func_80040A44(d[0], d[1]);
            break;
        case STEP_NUMBER_IS:
            answer = func_80040A6C(d[0], d[1]);
            break;
        case STEP_NUMBER_FOR:
            func_80040A90(d[0], d[1], d[2] << 6);
            break;
        case STEP_SHOOT:
            if (d[2] == 0 && func_8004C640(1)) {
                actor->animNext = 0;
                actor->frames = 0;
            } else {
                func_8003BDDC(actor, d[0], ALONE(d[1]), ALONE(d[2]), d[3]);
            }
            break;
        case STEP_STRIKE:
        case STEP_STRIKE_2:
            answer = 0;
            if (d[0] == 0 && func_8004C640(1)) {
                actor->animNext = 0;
                actor->frames = 0;
                break;
            }
            if (actor->unk11E) {
                actor->unk11E = 0;
                if (actor->frames >= 2) {
                    func_8003E5EC(actor);
                    setLabel(actor, d[3]);
                    break;
                }
            }
            actor->body->unk3C = d[4] + 1;
            answer = func_8003E61C(actor, ALONE(d[0]), d[1], d[2], actor->bones[what == STEP_STRIKE_2 ? 3 : 2]);
            break;
        case STEP_DEFEND:
            if (d[3] != 0) {
                func_8003F5B0(actor, ALONE(d[0]), ALONE(d[1]), d[2]);
            } else {
                func_8003F310(actor, d[2]);
            }
            break;
        case STEP_SIDESTEP:
            answer = func_80039B80(actor, d[0], d[1]);
            break;
        case STEP_JUMP:
            answer = func_80039798(actor, d[0], d[1], d[2]);
            break;
        case STEP_DIE:
            die(actor, d[0]);
            break;
        case STEP_HIT:
            answer = 0;
            if (d[0] == 1) {
                actor->flags |= ACTOR_KNOWS_FORCE;
                if (actor->unk11D == 1) {
                    actor->unk11D = 0;
                    answer = 1;
                }
            } else if (d[0] == 2) {
                answer = func_8002138C(actor->body) != 0;
            } else {
                actor->flags |= ACTOR_KNOWS_HIT;
                if (actor->unk11C) {
                    actor->unk11C = 0;
                    answer = 1;
                }
            }
            break;
        case STEP_HEALTH:
            actor->flags |= ACTOR_KNOWS_HIT;
            answer = func_80040B70(actor->health, d[0], d[1]);
            break;
        case STEP_FREE_LINE:
            answer = func_8003B5F4(actor, ALONE(d[0]));
            break;
        case STEP_SHOT_NEAR:
            answer = func_8003F164(actor, d[0], d[1]);
            break;
        case STEP_SPEED:
            actor->speed = d[0];
            break;
        case STEP_MOVES:
            actor->moves = d[0];
            if ((u16)actor->moves > 8) {
                actor->moves = 0;
            }
            break;
        case STEP_WEIGHT:
            actor->weight = d[0] != 0 ? d[0] : actor->spawn->unkA;
            if (actor->weight != 0) {
                actor->body->weight = actor->weight;
            }
            break;
        case STEP_SET_WHAT:
            other = func_80030FE0(actor->spawn->others[d[0]]);
            if (other != NULL) {
                other->body->what = d[1];
                other->what = d[1];
            }
            break;
        case STEP_WHAT:
            other = func_80030FE0(actor->spawn->others[d[0]]);
            answer = 0;
            if (other != NULL) {
                answer = func_80040B70(other->body->what, d[1], d[2]);
            }
            break;
        case STEP_TURN_SPEED:
            n = d[0] != 0 ? d[0] : actor->spawn->unkC;
            actor->turnSpeed = n * 3 >> 1;
            break;
        case STEP_ROUTE:
            func_80041C2C(actor, d[0] > 0 ? d[0] - 1 : 0);
            break;
        case STEP_SET_HEALTH:
            if (d[1] == 0) {
                actor->health = actor->spawn->unk6;
            } else {
                func_80040BE4(&actor->health, d[0], d[1]);
            }
            if (actor->health > actor->spawn->unk6) {
                actor->health = actor->spawn->unk6;
            }
            break;
        case STEP_SIZE:
            actor->body->radius = d[0] != 0 ? d[0] : actor->kind->radius;
            actor->body->height = d[1] != 0 ? d[1] : actor->kind->height;
            break;
        case STEP_BONE:
            if (d[1] == 3) {
                func_80040D08();
            } else {
                func_8002C4E4(actor->body, d[0] - 1, d[1]);
            }
            break;
        case STEP_EFFECT:
            func_8003500C(actor, d[0], d[1], d[2] - 1);
            break;
        case STEP_FLAG:
            switch (d[0]) {
            case 0:
                setActorFlag(actor, 0x20, d[1]);
                break;
            case 1:
                setActorFlag(actor, ACTOR_OPENS, d[1]);
                break;
            case 2:
                setActorFlag(actor, 0x1000, d[1]);
                break;
            case 3:
                setActorFlag(actor, ACTOR_NOT_ROUND, d[1]);
                break;
            }
            break;
        case STEP_PART:
            func_80040800(actor, d[1], ALONE(d[0]));
            break;
        case STEP_PART_ON:
            func_80040800(actor, 1, ALONE(d[0]));
            break;
        case STEP_PART_OFF:
            func_80040800(actor, 0, ALONE(d[0]));
            break;
        case STEP_FACES:
            func_80040844(actor, d[1], ALONE(d[0]));
            break;
        case STEP_FACES_ON:
            func_80040844(actor, 1, ALONE(d[0]));
            break;
        case STEP_FACES_OFF:
            func_80040844(actor, 0, ALONE(d[0]));
            break;
        case STEP_TRIGGER:
            func_80040888(actor, d[1], ALONE(d[0]));
            break;
        case STEP_EMITTER:
            func_800408F0(actor, d[1], ALONE(d[0]));
            break;
        case STEP_TIMER:
            actor->timer = D_8009A9A0->time;
            break;
        case STEP_TIME:
            answer = func_80041DEC(D_8009A9A0->time, d[0], actor->timer + (d[1] << 6));
            break;
        case STEP_SOUND:
            startSound(actor, d[0], d[1]);
            break;
        case STEP_CALCULATE:
            if (d[0] < 5) {
                func_80040BE4(&actor->vars[d[0]], d[1], d[2]);
            }
            break;
        case STEP_ANIM_2:
            if (actor->body->anim2 == d[0] && !(func_8002A510(actor->body, 1)->marks & MARK_ENDED)) {
                break;
            }
            n = d[0];
            if (actor->body->kind->animCount < n) {
                func_80038B38(actor);
                n = 0;
            }
            func_8002A1A0(actor->body, n, ANIM_BLENDS);
            break;
        case STEP_ANIM_2_OVER:
            track = func_8002A510(actor->body, 1);
            answer = track->marks & MARK_ENDED;
            track->marks &= ~MARK_ENDED;
            break;
        case STEP_SPECIAL:
            answer = func_8004D184(actor, d[0], d[1], d[2]);
            break;
        case STEP_TOUCH:
            answer = func_80040D10(actor, ALONE(d[0]), d[1], d[2], d[3], d[4]);
            break;
        case STEP_TALK:
            answer = 0;
            if (D_800B6AD8 != OVER_PLAYS || (D_800B84F8 != 0 && func_8004C640(1) && D_800B84F4 != actor->body)) {
                break;
            }
            if (!func_8004C640(1)) {
                if (!facesPlayer(actor)) {
                    break;
                }
                func_8004C5D0(1);
            }
            if (func_8004C3A4() || D_800B7804) {
                func_8004CE50();
            } else {
                answer = talk(actor, step, d);
            }
            if (answer == TALK_NONE) {
                answer = 0;
            } else if (answer == 0) {
                step = NULL; /* it waits for one */
            }
            break;
        case STEP_TALK_END:
            func_8004C55C(actor->body);
            actor->unk44 = D_8009A9A0->time;
            break;
        case STEP_SAY:
            if (func_8004C658(actor->body, d[0])) {
                actor->text = d[1];
                func_8004C218(actor->body, d[0] < 16 ? d[0] : -1, d[1], &actor->at);
            }
            break;
        case STEP_SET_DONE:
            setDone(d[0], d[1]);
            break;
        case STEP_DONE_ON:
            setDone(d[0], 1);
            break;
        case STEP_DONE_OFF:
            setDone(d[0], 0);
            break;
        case STEP_DONE:
            answer = D_800B7D0C.bits[d[0] >> 3] >> (d[0] & 7) & 1;
            break;
        case STEP_CAMERA:
            if (d[0] >= 0) {
                func_8002995C(d[0]);
            } else {
                func_80029974();
                func_8004C60C(99);
                func_8001185C(0);
            }
            break;
        case STEP_CAMERA_SCENE:
            func_8001185C(d[1]);
            if (d[0] >= 0) {
                func_8002995C(d[0]);
                func_8004C5D0(5);
            } else {
                func_80029974();
                func_8004C60C(5);
            }
            break;
        case STEP_IS:
            answer = func_8004164C(actor, d[0], d[1]);
            break;
        case STEP_ACT: {
            SVec at; /* (nobody looks at it) */
            n = actor->spawn->others[d[1]];
            func_80039DF0(n, &at, NULL);
            s = D_8009A9A0->spawns[n];
            func_80042D40(d[0], &s->x, s->around);
            break;
        }
        case STEP_MAKE:
            n = actor->spawn->others[d[0]];
            s = D_8009A9A0->spawns[n];
            if (func_80037F94(s, n, d[1]) != NULL && !(actor->flags & ACTOR_PLAYER)) {
                s->made = 1;
            }
            break;
        case STEP_SIGHT:
            actor->sight = d[0] != 0 ? d[0] : actor->spawn->unkE;
            break;
        default:
            D_800B7800 = 0;
            D_800B7820 = actor;
            D_800B7818 = 1;
            step = NULL;
            break;
        }
        if (step == NULL) {
            break;
        }
        if (answer < 0) {
            Script* script = actor->script;
            actor->step = NULL;
            if (script->labels != NULL) {
                actor->step = &script->steps[script->labels[actor->label] + 1];
            }
            step = actor->step;
        } else {
            step = answer != 0 ? actor->step + 1 : otherStep(actor, actor->step);
            if (step != NULL && step->what == (STEP_END | STEP_SHORT)) {
                step = NULL;
            }
            actor->step = step;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_8003409C);
#else
extern s32 D_8007A1B8;   /* whom it looks for: looked up in this frame already (func_80040018); -1: not yet */
extern Body* D_8007A1BC; /* and there he is */
extern s32 D_800B6AE8;   /* the level has just begun */
extern struct { u32 unk0, light; } D_800792FC[]; /* by level */
void func_800578F0(SVec* at, FaceHit* under, u32 light); /* (hand-written) the color where it is, more and more */
void func_8002D58C(SVec* at, FaceHit* hit); /* what is under a place, or above */
void func_8002D400(FaceHit* under);         /* (some faces open doors) */
void func_8003FE58(Actor* actor);           /* ACTOR_DEFENDS: is the blow over? */
void func_8002A814(Body* b, Body* target);
#define PUSH_LEFT 2730 /* of 4096, for a weight up to 256 */
/* a bone that was turned goes back, in each frame */
static inline s32 turnsBack(s32 angle, s32 most) {
    if (angle > 2048) {
        angle -= 4096;
    }
    if (angle > most) {
        return angle - most;
    }
    if (angle < -most) {
        return angle + most;
    }
    return angle * 2048 >> 12;
}
/* before an actor does anything: what it stands on, and how fast it still is */
void func_8003409C(Actor* actor) {
    SVec was, d;
    s32 i;
    D_8007A1B8 = -1;
    D_8007A1BC = NULL;
    actor->body->bumps = 1;
    actor->time += D_800B7780;
    actor->frames++;
    if (actor->flags & ACTOR_PICTURE) {
        return;
    }
    {
        Skeleton* skeleton = actor->body->skeleton;
        Model* model = ADDR24(skeleton->model);
        SVec* turns = skeleton->unkC;
        for (i = 0; i < model->boneCount; i++) {
            if (turns[i].y != 0) {
                turns[i].y = turnsBack(turns[i].y, actor->turnSpeed);
            }
            if (turns[i].x != 0) {
                turns[i].x = turnsBack(turns[i].x, actor->turnSpeed);
            }
        }
    }
    func_800578F0(&actor->at, &actor->under, D_800792FC[D_800B6AD4].light);
    if ((actor->moves < 2 || !(actor->moves & 1)) &&
        ((actor->under.face != 0 && (FACE_FLAGS(actor->under.face) & FACE_MOVES)) ||
         (actor->v.x | actor->v.y | actor->v.z) != 0 || D_800B6AE8 != 0 || !(actor->flags & ACTOR_STANDS))) {
        s32 thing = actor->under.thing;
        was.x = actor->under.corner.x;
        was.y = actor->under.corner.y;
        was.z = actor->under.corner.z;
        func_8002D58C(&actor->at, &actor->under);
        if (actor->under.thing != 0 && actor->under.thing == thing) {
            /* it goes with what it stands on */
            d.x = actor->under.corner.x - was.x;
            d.y = actor->under.corner.y - was.y;
            d.z = actor->under.corner.z - was.z;
            actor->at.x += d.x;
            actor->at.y += d.y;
            actor->at.z += d.z;
            moveBody(actor->body, actor);
        }
        actor->flags |= ACTOR_STANDS;
    }
    if (actor->flags & ACTOR_OPENS) {
        func_8002D400(&actor->under);
        actor->flags &= ~ACTOR_STANDS;
    }
    if (actor->flags & ACTOR_DEFENDS) {
        func_8003FE58(actor);
    }
    if (actor->flags & (ACTOR_PUSHED | ACTOR_SLIDES)) {
        s32 left = PUSH_LEFT;
        if (actor->weight > 256) {
            s32 weight = actor->weight * 3 << 12 >> 12;
            left = ((weight - 256) << 12) / weight;
        }
        actor->body->push = actor->v;
        actor->v.x = actor->v.x * left >> 12;
        actor->v.y = actor->v.y * left >> 12;
        actor->v.z = actor->v.z * left >> 12;
        if (actor->flags & ACTOR_PUSHED) {
            actor->flags &= ~ACTOR_PUSHED;
            if (actor->v.x * actor->v.x + actor->v.y * actor->v.y + actor->v.z * actor->v.z < 2) {
                actor->v.x = actor->v.y = actor->v.z = 0;
            }
        }
    } else if (actor->flags & (ACTOR_FALLING | ACTOR_JUMPING)) {
        actor->v.x = actor->v.x * 3891 >> 12;
        actor->v.y = actor->v.y * 3891 >> 12;
    } else {
        actor->v.x = actor->v.y = actor->v.z = 0;
    }
    actor->walks = 0;
    actor->body->unk3C = 0;
    func_8002A814(actor->body, NULL);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_8003462C);
#else
s32 func_8002BF64(Body* b, SVec* to);            /* does it walk into others (`bumps` then: 0: it cannot go there) */
s32 func_800390B4(Actor* actor, SVec* to);       /* or into walls? (the same) */
s32 func_80038FD4(Actor* actor, SVec* to);       /* is there ground? */
void func_800392CC(Actor* actor, SVec* to, SVec* goal); /* how high one that flies is */
void func_80039534(void);
void func_8003953C(Actor* actor, SVec* at);      /* it is on the ground, or falls */
s32 func_80039C9C(Actor* actor, s32 to);         /* its angle on the way to another */
#define ROUND_TRIES 9
/* It cannot go on: it tries other directions, each `roundStep` further. (to: where it is to be, its height) */
static inline void goRound(Actor* actor, SVec* to, s32 touches) {
    Body* body = actor->body;
    s32 angle = actor->roundAngle;
    if (touches || !body->bumps) {
        s32 turn = func_80028858(angle, actor->angle);
        if (ABS(turn) < 113) {
            s32 vx, vy, i;
            if (angle > 8192) {
                actor->roundStep = -512;
            } else if (angle < -8192) {
                actor->roundStep = 512;
            }
            for (i = 0; i < ROUND_TRIES; i++) {
                s32 x, y, z, sine, cosine;
                angle += actor->roundStep;
                sine = func_80084ADC(angle);
                cosine = func_80084AD8(angle);
                vx = actor->speed * -sine >> 12;
                vy = actor->speed * cosine >> 12;
                to->x = actor->at.x + (vx * D_800B7780 >> 12);
                to->y = actor->at.y + (vy * D_800B7780 >> 12);
                if (body->bumps && !(actor->flags & ACTOR_THROUGH)) {
                    func_8002BF64(body, to);
                }
                if (body->bumps) {
                    if (actor->unkE4 < 11) {
                        actor->at.x = to->x;
                        actor->at.y = to->y;
                        actor->at.z = to->z;
                        break;
                    }
                    actor->unkE4 = 0;
                    continue;
                }
                body->bumps = 1;
                x = actor->at.x;
                y = actor->at.y;
                z = actor->at.z;
                func_800390B4(actor, to);
                if (!body->bumps || !func_80038FD4(actor, to)) {
                    actor->at.x = x;
                    actor->at.y = y;
                    actor->at.z = z;
                    body->bumps = 0;
                }
            }
            actor->v.x = vx;
            actor->v.y = vy;
        }
        actor->roundAngle = angle;
    }
    actor->angleTo = angle;
}
/* after it has done what it does: where it is now */
static inline void moveActor(Actor* actor) {
    Body* body = actor->body;
    s32 touches = 0;
    SVec to, push;
    if (actor->state == ACTOR_DEAD) {
        func_80039534();
    }
    to.z = actor->at.z; /* (the original leaves it unset if there is no speed; but then nothing is in its way) */
    if ((actor->v.x | actor->v.y | actor->v.z) != 0) {
        if (actor->flags & (ACTOR_FALLING | ACTOR_JUMPING)) {
            /* (a frame of 1/30 s, however long it is) */
            to.x = actor->v.x * 17 >> 9;
            to.y = actor->v.y * 17 >> 9;
            to.z = actor->v.z * 17 >> 9;
        } else {
            to.x = actor->v.x * D_800B7780 >> 12;
            to.y = actor->v.y * D_800B7780 >> 12;
            to.z = actor->v.z * D_800B7780 >> 12;
        }
        to.x += actor->at.x;
        to.y += actor->at.y;
        to.z += actor->at.z;
        if (!(actor->moves & 1)) {
            s32 x, y, z;
            if (body->bumps) {
                if (!(actor->flags & (ACTOR_FALLING | ACTOR_JUMPING | ACTOR_THROUGH))) {
                    touches = func_8002BF64(body, &to);
                }
                if (actor->unkE4 >= 8) {
                    body->bumps = 0;
                }
            }
            x = actor->at.x;
            y = actor->at.y;
            z = actor->at.z;
            touches |= func_800390B4(actor, &to);
            if (body->bumps && actor->moves < 2 && !(actor->flags & ACTOR_JUMPING) &&
                func_80038FD4(actor, &to) == 0) {
                body->bumps = 0;
            }
            if (!body->bumps) {
                actor->at.x = x;
                actor->at.y = y;
                actor->at.z = z;
            }
        }
        if (actor->moves >= 2) {
            func_800392CC(actor, &to, &actor->to);
        }
        if ((actor->flags & ACTOR_FLIES) && (touches || !body->bumps)) {
            /* thrown against something: it bounces, and that hurts */
            s32 speed;
            push = body->push;
            speed = (push.x * push.x >> 12) + (push.y * push.y >> 12) + (push.z * push.z >> 12);
            if (speed >= 26) {
                actor->health--;
                if (speed >= 129) {
                    actor->health--;
                }
            }
            push.x = push.x * -3891 >> 12;
            push.y = push.y * -3891 >> 12;
            push.z = push.z * -3891 >> 12;
            body->push = push;
        }
        if (body->bumps) {
            actor->at.x = to.x;
            actor->at.y = to.y;
            actor->at.z = to.z;
        } else if (actor->state == ACTOR_FALLS) {
            actor->at.z = to.z;
            actor->v.x = -actor->v.x * 2048 >> 12;
            actor->v.y = -actor->v.y * 2048 >> 12;
        } else if (actor->walks && (actor->moves < 2 || actor->moves > 5) && !actor->goesRound &&
                   !(actor->flags & ACTOR_NOT_ROUND)) {
            if (++actor->stuck > 10) {
                actor->goesRound = 1;
                actor->stuck = 0;
                /* (as if it were 4096 times that: a multiple of whole turns, so the first way it tries is 512) */
                actor->roundAngle = (actor->angleTo << 12) / 512 >> 12 << 21;
                actor->roundStep = 512;
            }
        }
    }
    if (!actor->walks) {
        actor->flags &= ~(ACTOR_WAY_ROUND | ACTOR_WAY_FREE);
    }
    if (actor->goesRound) {
        goRound(actor, &to, touches);
    }
    if (!(actor->flags & (ACTOR_FALLING | ACTOR_JUMPING))) {
        func_8003953C(actor, &actor->at);
    }
}
void func_8003462C(Actor* actor) {
    if (!(actor->flags & ACTOR_PICTURE)) {
        moveActor(actor);
    }
    if (actor->anim != actor->animNext) {
        if (actor->body->kind->animCount < actor->animNext) {
            func_80038B38(actor);
            actor->animNext = 0;
        }
        func_80029FC4(actor->body, actor->animNext, ANIM_BLENDS);
        actor->anim = actor->animNext;
    }
    if (actor->angle != actor->angleTo) {
        actor->angle = func_80039C9C(actor, actor->angleTo);
        if (actor->animTurns != 0 && actor->body->anim == 0) {
            func_80029FC4(actor->body, actor->animTurns, ANIM_BLENDS);
        }
    } else if (actor->animTurns != 0 && actor->body->anim == actor->animTurns) {
        func_80029FC4(actor->body, 0, ANIM_BLENDS);
    }
    actor->lean.y = actor->angle;
    turnBody(actor->body, actor);
    moveBody(actor->body, actor);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor1", func_8003500C);
#else
s32 func_8002B5F0(Body* b, s32 bone, SVec* at); /* where a bone is */
void func_8004ED1C(SVec* at, s32 what);         /* an effect there */
/* something is seen (or heard) where a bone is */
void func_8003500C(Actor* actor, s32 what, s32 unused, s32 bone) {
    KEPT SVec at; /* (a sound follows it: func_8004ED1C's 20) */
    func_8002B5F0(actor->body, bone, &at);
    func_8004ED1C(&at, what);
}
#endif
