#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_80038BB4);
#else
#include "actor.h"
#include "shot.h"

s32 ratan2(s32 y, s32 x);
s32 func_80028858(s32 from, s32 to);           /* how far an angle is from another: -2048..2048 */
void func_8002D58C(SVec* at, FaceHit* hit);    /* what is under a place, or above */
s32 func_8002D788(SVec* a, SVec* b);           /* is there a face between the two (0: no), any one, */
s32 func_8002D878(SVec* a, SVec* b);           /* or one that stops an actor */
/* a ball on its way between two places, `up` higher: does it hit the level? (not: faces with one of these flags) */
s32 func_80057418(SVec* from, SVec* to, s32 up, s32 radius, s32 not, s32 how, s32 all);
SVec* func_8005740C(void);                     /* the face hit last: its first corner, */
void func_800573D8(SVec* unused, SVec* normal); /* and where it faces */
s32 func_80057A48(SVec* from, SVec* to, s32 unused, s32 unused2); /* along it instead: `to`; 0: not possible */
s32 func_8002B8FC(Body* b, s32 what);          /* which of its animations is for that? 0: none */
#define ANIM_FALLS 4
AnimTrack* func_8002A510(Body* b, s32 second); /* the track it is on */
Body* func_80042E0C(void);                     /* the player; NULL: he is not there */
void func_80041C2C(Actor* actor, s32 point);   /* it is at a point of its way */
/* a way round what is so far away: `to` is a place on it then; 0: there is none */
s32 func_80041E60(Actor* actor, SVec* from, SVec* to, s32 distance, s32 tries);
s32 func_8003A5EC(Actor* actor, SVec* at, s32 whom);
s32 func_8003AB6C(SVec* from, SVec* to);
s32 func_8003ABD8(Actor* actor, s16* at, s32 near);
s32 func_80039C9C(Actor* actor, s32 to);
extern s32 D_800B780C; /* somebody has looked for a way in this frame (that takes long: only one does) */
#define FACE_THROUGH 2 /* (FACE_FLAGS) actors go through it */
/* An s16 that is a structure of its own, by value: the original has it in the register's upper half */
#define ALONE(X) ((X) << 16)
#define OF_ALONE(X) ((X) >> 16)
/* where it goes (STEP_GO) */
enum {
    GOAL_HOME,        /* where it came from */
    GOAL_WAY,         /* the next point of its way, */
    GOAL_WAY_NEAREST, /* or the nearest one */
    GOAL_PLAYER,
    GOAL_ENEMY,       /* (WHOM_2) */
    GOAL_POINT,       /* and the next three: spawn->points: one of its way */
    GOAL_OTHER = 9,   /* and the next eleven: spawn->others: who has come from there */
    GOALS_END = 21
};
/* how far a place is from it (squared) */
static inline s32 distanceTo(Actor* actor, s32 x, s32 y, s32 z) {
    s32 dx = actor->at.x - x;
    s32 dy = actor->at.y - y;
    s32 dz = actor->at.z - z;
    return dx * dx + dy * dy + dz * dz;
}
/* faster in a direction */
static inline void speedUp(Actor* actor, s32 angle, s32 speed) {
    s32 sine = func_80084ADC(angle);
    s32 cosine = func_80084AD8(angle);
    actor->v.x += speed * -sine >> 12;
    actor->v.y += speed * cosine >> 12;
}
/* STEP_GO: it goes somewhere (GOAL_). 1: it is there (up to `near`), or there is no such place */
s32 func_80038BB4(Actor* actor, s32 whom, s32 anim, s32 near) {
    SVec to;
    s32 goal = OF_ALONE(whom);
    s32 speed, angle, arrived;
    actor->body->bumps = 1;
    speed = actor->speed;
    if (actor->flags & (ACTOR_WAY_ROUND | ACTOR_WAY_FREE)) {
        to.x = actor->to.x;
        to.y = actor->to.y;
        to.z = actor->to.z;
    } else {
        if (func_8003A5EC(actor, &to, whom) == 0) {
            return 1;
        }
        if (actor->flags & ACTOR_LOOKS) {
            if (func_8003AB6C(&actor->at, &to) == 0) {
                if (goal < 8 && goal != GOAL_ENEMY && goal != GOAL_PLAYER) { /* (these move) */
                    actor->flags |= ACTOR_WAY_FREE;
                }
            } else {
                SVec* corner = func_8005740C();
                s32 distance = SquareRoot0(distanceTo(actor, corner->x, corner->y, corner->z));
                if (D_800B780C) {
                    return 0;
                }
                D_800B780C = 1;
                if (func_80041E60(actor, &actor->at, &to, distance, 2)) {
                    actor->flags = (actor->flags & ~ACTOR_WAY_FREE) | ACTOR_WAY_ROUND;
                }
            }
        }
        actor->to.x = to.x;
        actor->to.y = to.y;
        actor->to.z = to.z;
    }
    actor->animNext = anim;
    arrived = func_8003ABD8(actor, &to.x, near);
    if (arrived > 0) {
        speed = 0;
        actor->goesRound = 0;
        actor->stuck = 0;
        actor->flags &= ~ACTOR_WAY_FREE;
        if (actor->flags & ACTOR_WAY_ROUND) {
            actor->flags &= ~ACTOR_WAY_ROUND;
            return 0;
        }
        if (goal == GOAL_WAY) {
            func_80041C2C(actor, actor->place + 1);
        }
    }
    if (actor->goesRound && ++actor->stuck > 10) {
        actor->flags &= ~ACTOR_WAY_FREE;
        if (func_8003AB6C(&actor->at, &to) == 0) {
            actor->goesRound = 0;
            actor->stuck = 5;
            actor->flags &= ~ACTOR_WAY_ROUND;
        }
    }
    if (actor->goesRound) {
        angle = actor->angle;
    } else {
        angle = ratan2(actor->at.x - to.x, to.y - actor->at.y);
    }
    if (actor->speed < 0) {
        angle += 2048; /* (backwards) */
    }
    speedUp(actor, func_80039C9C(actor, angle), speed);
    actor->angleTo = angle;
    return arrived > 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_80038FD4);
#else
/* is there ground where it goes? */
s32 func_80038FD4(Actor* actor, SVec* to) {
    FaceHit under = actor->under;
    func_8002D58C(to, &under);
    if (!(actor->flags & (ACTOR_PUSHED | ACTOR_FLIES))) {
        if (under.distance == FAR_AWAY || under.distance < -768) {
            return 0;
        }
        if (under.face == 0 || (FACE_FLAGS(under.face) & FACE_THROUGH)) {
            return 0;
        }
    }
    return under.distance == FAR_AWAY || under.distance <= 128;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_800390B4);
#else
s32 func_8005F838(SVec* at); /* how far the water's surface is above; FAR_AWAY: no water */
static inline s32 meetsWall(Actor* actor, SVec* to) {
    return func_80057418(&actor->at, to, 102, actor->body->radius, 3, 2, 1);
}
/* Does it walk into a wall? 1: it does, and goes along it (`to`), if it can (body->bumps then) */
s32 func_800390B4(Actor* actor, SVec* to) {
    Body* body = actor->body;
    s32 touches = 0;
    if (actor->moves >= 6) { /* it swims */
        if (meetsWall(actor, to)) {
            touches = 1;
            actor->unkE4++;
            if (func_80057A48(&actor->at, to, 0, 0) == 0 || meetsWall(actor, to)) {
                body->bumps = 0;
            }
        } else {
            actor->unkE4 = 0;
        }
        if (body->bumps) {
            /* it stays in the water, and under it: else it can only go down */
            s32 depth = func_8005F838(&actor->at);
            if (depth == FAR_AWAY || (depth < actor->body->height && to->z >= actor->at.z)) {
                body->bumps = 0;
            }
        }
    } else if (meetsWall(actor, to)) {
        touches = 1;
        if ((actor->flags & ACTOR_PUSHED) || actor->state == ACTOR_THROWN || func_80057A48(&actor->at, to, 0, 0) == 0) {
            body->bumps = 0;
        } else {
            actor->unkE4++;
            if (meetsWall(actor, to)) {
                body->bumps = 0;
            }
        }
    } else {
        actor->unkE4 = 0;
    }
    return touches;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_800392CC);
#else
/* one that flies, or swims: how high it is then (to->z), on its way to `goal` */
void func_800392CC(Actor* actor, SVec* to, SVec* goal) {
    s32 step = actor->speed * D_800B7780 >> 12;
    if (!(actor->moves & 1) && actor->under.distance >= 0 && actor->under.distance != FAR_AWAY) {
        /* the ground is there, or above */
        to->z = actor->at.z + actor->under.distance;
        actor->lean.x = 0;
        if (to->z < goal->z) {
            to->z += step;
        }
        return;
    }
    to->z = actor->at.z;
    if (actor->moves >= 4) {
        /* it turns up and down */
        s32 dz = goal->z - actor->at.z;
        s32 more = ABS(goal->x - actor->at.x);
        s32 less = ABS(goal->y - actor->at.y);
        s32 angle, sine;
        if (more < less) {
            s32 was = more;
            more = less;
            less = was;
        }
        angle = ratan2(dz, more + (less * 13 >> 5));
        angle = (actor->lean.x * 3 >> 2) + (angle * 1024 >> 12);
        actor->lean.x = angle;
        sine = func_80084ADC(angle);
        func_80084AD8(angle); /* (nobody needs it) */
        if (!(actor->flags & ACTOR_STIFF)) {
            s32 turn = func_80028858(actor->angleTo, actor->angle);
            if (actor->weight >= 128) {
                turn /= actor->weight >> 7;
            }
            actor->lean.z = (actor->lean.z * 3 >> 2) + (turn * 1024 >> 12);
        }
        to->z += step * sine >> 12;
    } else {
        if (goal->z < actor->at.z) {
            to->z = actor->at.z - step;
        }
        if (to->z < goal->z) {
            to->z += step;
        }
    }
}
#endif

void func_80039534(void) {
}

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003953C);
#else
/* an actor that walks: it is on the ground (`at`), or falls */
void func_8003953C(Actor* actor, SVec* at) {
    s32 distance;
    if (actor->moves >= 2 || actor->state == ACTOR_DEAD) {
        return;
    }
    distance = actor->under.distance;
    if (distance == FAR_AWAY || distance < -89) {
        actor->state = ACTOR_FALLS;
        actor->v.z = 0;
        actor->time = 0;
    } else if (distance != 0) {
        at->z += distance;
        actor->flags &= ~ACTOR_STANDS;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_800395C4);
#else
#define FALL_MOST 2303 /* so fast it falls, */
#define FALL_MORE 230  /* and so much faster in each frame */
#define WALL_STEEP 1228 /* a normal's z less than that */
/* it falls (thrown: with the animation it has), and slides down along steep walls. 1: it is on the ground now */
s32 func_800395C4(Actor* actor, s32 thrown) {
    actor->body->bumps = 1;
    if (actor->under.face == 0 || !(FACE_FLAGS(actor->under.face) & FACE_THROUGH)) {
        s32 distance = actor->under.nearest;
        if (distance > -102 && distance != FAR_AWAY && actor->v.z <= 0) {
            actor->v.z = 0;
            actor->at.z += distance;
            actor->flags &= ~(ACTOR_FALLING | ACTOR_STANDS);
            return 1;
        }
    }
    if (func_80057418(&actor->at, &actor->at, 76, actor->body->radius, 19, 2, 0)) {
        SVec normal;
        func_800573D8(&normal, &normal);
        if (normal.z < WALL_STEEP) {
            s32 speed = actor->v.z;
            actor->v.x -= speed * (normal.x * 7 >> 5) >> 12;
            actor->v.y -= speed * (normal.y * 7 >> 5) >> 12;
        }
    }
    if (!thrown) {
        actor->animNext = func_8002B8FC(actor->body, ANIM_FALLS);
        actor->flags |= ACTOR_FALLING;
    }
    if (actor->v.z >= -FALL_MOST) {
        actor->v.z -= FALL_MORE;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_80039798);
#else
#define JUMP_KEYS 3
/* STEP_JUMP: it jumps, as it stands: so fast forwards (0: as it walks), and up until the animation has come to its key
 * (or to the third one); then it falls. 1: it is on the ground again */
s32 func_80039798(Actor* actor, s32 anim, s32 speed, s32 up) {
    s32 landed;
    if (speed == 0) {
        speed = actor->speed;
    }
    if (!(actor->flags & ACTOR_JUMPING)) {
        actor->animNext = anim;
        actor->flags |= ACTOR_JUMPING;
        speedUp(actor, actor->lean.y, speed);
    }
    if (!(actor->flags & ACTOR_FALLING)) {
        s32 rises = 1;
        if (actor->anim == anim) {
            Body* body = actor->body;
            AnimTrack* track = func_8002A510(body, 0);
            s32 keys = track->time / 2 >> 12;
            if (body->skeleton->anim->tracks[body->track].marks & MARK_KEY) {
                if (track->marks & MARK_PASSED) {
                    track->marks &= ~MARK_PASSED;
                    rises = 0;
                }
            } else if (keys >= JUMP_KEYS) {
                rises = 0;
            }
            if (track->marks & MARK_ENDED) {
                s32 falls;
                track->marks &= ~MARK_ENDED;
                rises = 0;
                falls = func_8002B8FC(actor->body, ANIM_FALLS);
                if (falls != 0) {
                    actor->animNext = falls;
                }
            }
        }
        if (rises) {
            actor->v.z += (up << 12) / (actor->weight * 12);
        } else {
            actor->flags |= ACTOR_FALLING;
        }
    }
    landed = func_800395C4(actor, 1);
    if (landed) {
        actor->flags &= ~ACTOR_JUMPING;
    }
    return landed;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_80039B80);
#else
/* STEP_SIDESTEP: it goes to one side (speed: less than 0: to the other; 0: as it walks) until the animation is over: 1 */
s32 func_80039B80(Actor* actor, s32 anim, s32 speed) {
    AnimTrack* track;
    s32 angle;
    actor->animNext = anim;
    if (actor->anim != actor->animNext) {
        return 0;
    }
    track = func_8002A510(actor->body, 0);
    if (track->marks & MARK_ENDED) {
        track->marks &= ~MARK_ENDED;
        return 1;
    }
    actor->body->bumps = 1;
    if (speed == 0) {
        speed = actor->speed;
    }
    angle = actor->lean.y + 1024;
    if (speed < 0) {
        angle = actor->lean.y - 1024;
        speed = -speed;
    }
    speedUp(actor, angle, speed);
    if (actor->moves >= 2) {
        actor->to.z = actor->at.z;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_80039C9C);
#else
#define TURNS_MOST 4
/* Its angle in this frame, on the way to another: it turns faster in each frame, up to four times its turnSpeed, and
 * slower again when it is nearly there */
s32 func_80039C9C(Actor* actor, s32 to) {
    s32 off = func_80028858(actor->angle, to);
    s32 turns, by;
    if (ABS(off) <= actor->turnSpeed) {
        actor->turns = 0;
        return to;
    }
    turns = actor->turns;
    if (off < 0) {
        if (turns > -TURNS_MOST) {
            actor->turns = --turns;
        }
        by = turns * (actor->turnSpeed << 12) >> 12;
        if (by * 8192 >> 12 < off) {
            by = (by + off) * 2048 >> 12;
            actor->turns = turns + 2;
        }
    } else {
        if (turns < TURNS_MOST) {
            actor->turns = ++turns;
        }
        by = turns * (actor->turnSpeed << 12) >> 12;
        if (by * 8192 >> 12 > off) {
            by = (by + off) * 2048 >> 12;
            actor->turns = turns - 2;
        }
    }
    return actor->angle + by;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_80039DF0);
#else
/* where the one from spawn n is, and his body (if `b` is not NULL); not 0: he is not there, or goes (stateBefore) */
s32 func_80039DF0(s32 n, SVec* at, Body** b) {
    Spawn* s;
    Actor* actor;
    if (n < 0 || n >= D_8009A9A0->spawnCount) {
        return 1;
    }
    s = D_8009A9A0->spawns[n];
    if (s->made != 1 || s->actor == NULL) {
        return 1;
    }
    actor = s->actor;
    if (b != NULL) {
        *b = actor->body;
    }
    at->x = actor->at.x;
    at->y = actor->at.y;
    at->z = actor->at.z;
    return actor->stateBefore;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_80039E94);
#else
void* func_8004E4F8(List* list); /* from the first one on: */
void* func_8004E50C(List* list); /* the next one */
List* func_8004E44C(List* list, List* copy); /* to go through a list while somebody else does */
void func_8004E424(List* list);
extern List* D_8007A144;  /* the actors */
/* whom somebody looks for (`whom`) */
enum {
    WHOM_PLAYER,
    WHOM_1,     /* the nearest one that is 1 or 9 (Actor, what), or the player, if he is nearer; */
    WHOM_2,     /* that is 2, */
    WHOM_3,     /* or 3 */
    WHOM_OTHER  /* and on: spawn->others: who has come from there */
};
/* the one that was found last, for this actor, in this frame (func_8003409C forgets him) */
extern s32 D_8007A1B8;    /* WHOM_1 to WHOM_3; -1: nobody yet */
extern Body* D_8007A1BC;
extern SVec D_800B7810;   /* where he is, */
extern s32 D_800B8208;    /* and how far (distanceTo) */
/* The nearest one that is `what` (or what2): where he is, his body (b: NULL: nobody asks), how far. If there is none
 * that is FAR_AWAY, `at` is the place found before (the original does not set it, and what the stack has there goes to
 * D_800B7810: include/target.h), and the body is the one found before. */
static inline s32 findNearest(Actor* actor, SVec* at, Body** b, s32 whom, s32 what, s32 what2) {
    List copy;
    List* list;
    Actor* other;
    s32 nearest;
    if (D_8007A1B8 == whom) {
        at->x = D_800B7810.x;
        at->y = D_800B7810.y;
        at->z = D_800B7810.z;
        if (b != NULL) {
            *b = D_8007A1BC;
        }
        return D_800B8208;
    }
    at->x = D_800B7810.x;
    at->y = D_800B7810.y;
    at->z = D_800B7810.z;
    list = func_8004E44C(D_8007A144, &copy);
    func_8004E4F8(list);
    nearest = FAR_AWAY;
    while ((other = func_8004E50C(list)) != NULL) {
        s32 distance;
        if (other == actor || other->state != ACTOR_ACTS || other->stateBefore != 0 || other->health <= 0 ||
            (other->what != what && other->what != what2)) {
            continue;
        }
        distance = distanceTo(actor, other->at.x, other->at.y, other->at.z);
        if (distance < nearest) {
            at->x = other->at.x;
            at->y = other->at.y;
            at->z = other->at.z;
            D_8007A1BC = other->body;
            nearest = distance;
        }
    }
    func_8004E424(list);
    D_8007A1B8 = whom;
    D_800B7810.x = at->x;
    D_800B7810.y = at->y;
    D_800B7810.z = at->z;
    D_800B8208 = nearest;
    if (b != NULL) {
        *b = D_8007A1BC;
    }
    return nearest;
}
/* where he is (WHOM_); 0: he is not there. (actor->target: his body) */
s32 func_80039E94(Actor* actor, SVec* at, s32 whom) {
    Body* target = NULL;
    Body* player;
    s32 found = 0;
    whom = OF_ALONE(whom);
    if (whom >= WHOM_OTHER) {
        found = func_80039DF0(actor->spawn->others[whom - WHOM_OTHER], at, &target) == 0;
    } else {
        switch (whom) {
        case WHOM_PLAYER:
            target = func_80042E0C();
            if (target != NULL) {
                at->x = target->x;
                at->y = target->y;
                at->z = target->z;
                found = 1;
            }
            break;
        case WHOM_1: {
            s32 distance = FAR_AWAY;
            player = func_80042E0C();
            if (player != NULL) {
                distance = distanceTo(actor, player->x, player->y, player->z);
            }
            target = player;
            if (distance < findNearest(actor, at, &target, WHOM_1, BODY_PLAYER, 9)) {
                target = player;
                at->x = player->x;
                at->y = player->y;
                at->z = player->z;
            }
            found = target != NULL;
            break;
        }
        case WHOM_2:
        case WHOM_3:
            found = findNearest(actor, at, &target, whom, whom, -1) != FAR_AWAY;
            break;
        }
    }
    actor->target = target;
    return found;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003A5EC);
#else
/* a point of its way (the one after the last is the first) */
static inline void pointAt(Actor* actor, s32 point, SVec* at) {
    Spawn* s = actor->spawn;
    if (point == s->wayCount) {
        point = 0;
    }
    if (point <= s->wayCount) {
        at->x = s->way[point].x;
        at->y = s->way[point].y;
        at->z = s->way[point].z;
    }
}
/* where it is to go (GOAL_); if that is not there (1): where it is. 0: no such goal */
s32 func_8003A5EC(Actor* actor, SVec* at, s32 whom) {
    SVec place;
    Body* player;
    s32 goal = OF_ALONE(whom);
    s32 i, nearest, found;
    at->x = actor->at.x;
    at->y = actor->at.y;
    at->z = actor->at.z;
    if (goal >= GOAL_POINT) {
        if (goal < GOAL_OTHER) {
            pointAt(actor, actor->spawn->others[SPAWN_POINTS + goal - GOAL_POINT], at);
            return 1;
        }
        if (goal < GOALS_END) {
            func_80039DF0(actor->spawn->others[goal - GOAL_OTHER], at, NULL);
            return 1;
        }
        return 0;
    }
    switch (goal) {
    case GOAL_HOME:
        at->x = actor->spawn->x;
        at->y = actor->spawn->y;
        at->z = actor->spawn->z;
        return 1;
    case GOAL_WAY:
        pointAt(actor, actor->place + 1, at);
        return 1;
    case GOAL_WAY_NEAREST:
        found = -1;
        nearest = FAR_AWAY;
        for (i = 0; i < actor->spawn->wayCount; i++) {
            SVec* point = &actor->spawn->way[i];
            s16 dx = actor->at.x - point->x;
            s16 dy = actor->at.y - point->y;
            s16 dz = actor->at.z - point->z;
            s32 distance = (dx * dx >> 12) + (dy * dy >> 12) + (dz * dz >> 12);
            if (distance < nearest) {
                place.x = point->x;
                place.y = point->y;
                place.z = point->z;
                nearest = distance;
                found = i;
            }
        }
        if (found < 0) {
            return 0;
        }
        actor->place = found;
        break;
    case GOAL_PLAYER:
        player = func_80042E0C();
        if (player != NULL) {
            at->x = player->x;
            at->y = player->y;
            at->z = player->z;
        }
        actor->target = player;
        return player != NULL;
    case GOAL_ENEMY:
        if (findNearest(actor, &place, NULL, WHOM_2, WHOM_2, -1) == FAR_AWAY) {
            return 0;
        }
        break;
    default:
        return 0;
    }
    at->x = place.x;
    at->y = place.y;
    at->z = place.z;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003AB6C);
#else
/* is a wall between two places (a bit above the ground)? 0: no */
s32 func_8003AB6C(SVec* from, SVec* to) {
    SVec a, b;
    a.x = from->x;
    a.y = from->y;
    a.z = from->z + 51;
    b.x = to->x;
    b.y = to->y;
    b.z = to->z + 51;
    return func_8002D878(&a, &b);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003ABD8);
#else
/* 1: it is as near as that (up and down: twice as much); less than 0: it is not */
s32 func_8003ABD8(Actor* actor, s16* at, s32 near) {
    if (ABS(actor->at.x - at[0]) > near) {
        return -1;
    }
    if (ABS(actor->at.y - at[1]) > near) {
        return -2;
    }
    if (ABS(actor->at.z - at[2]) > near * 2) {
        return -3;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003ACA4);
#else
s32 func_8002B7B4(Body* b, u32 bone, s32 angle); /* a bone turns */
s32 func_80039E94(Actor* actor, SVec* at, s32 whom);
#define SEES_SHOT 4 /* (whom) a shot, not one of its side's; after that: the others, one further than WHOM_ */
#define DIRECTION_LEVEL 0x8000 /* the direction is the level's, not from where it looks */
/* STEP_SEES: is somebody in that direction, up to `width` / 2 beside it (0: as wide as it sees)? If so one of its bones
 * (its head) turns to him. */
s32 func_8003ACA4(Actor* actor, s32 whom, s32 direction, s32 width) {
    SVec at;
    s32 towards, off;
    s32 sees = 0;
    s32 angle = OF_ALONE(direction) & 0xFFF;
    if (!(OF_ALONE(direction) & DIRECTION_LEVEL)) {
        angle += actor->angle;
    }
    whom = OF_ALONE(whom);
    width = OF_ALONE(width);
    if (width == 0) {
        width = actor->sight;
    }
    width >>= 1;
    if (whom == SEES_SHOT) {
        Shot* shot;
        for (shot = D_800B6DDC; shot != NULL; shot = shot->next) {
            s32 side = shot->body->side;
            if (side == actor->what || side == 0) {
                continue;
            }
            towards = ratan2(actor->at.x - shot->at.x, shot->at.y - actor->at.y);
            off = func_80028858(towards, angle);
            if (ABS(off) < width) {
                sees = 1;
                break;
            }
        }
    } else {
        if (whom > SEES_SHOT) {
            whom--;
        }
        if (func_80039E94(actor, &at, ALONE(whom)) == 0) {
            return 0;
        }
        towards = ratan2(actor->at.x - at.x, at.y - actor->at.y);
        off = func_80028858(towards, angle);
        if (ABS(off) < width) {
            sees = 1;
        }
    }
    if (sees && actor->bones[1] != 0) {
        off = func_80028858(towards, actor->angle);
        if (ABS(off) < actor->sight >> 1) {
            func_8002B7B4(actor->body, actor->bones[1], -off);
        }
    }
    return sees;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003B5F4);
#else
/* STEP_FREE_LINE: is nothing between it and him (a bit above them)? */
s32 func_8003B5F4(Actor* actor, s32 whom) {
    SVec at, from, to;
    if (func_80039E94(actor, &at, whom) == 0) {
        return 0;
    }
    from.x = actor->at.x;
    from.y = actor->at.y;
    from.z = actor->at.z + 128;
    to.x = at.x;
    to.y = at.y;
    to.z = at.z + 128;
    return func_8002D788(&from, &to) == 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003BDDC);
#else
#include "actor.h"
#include "shot.h"
s32 ratan2(s32 y, s32 x);
s32 rand(void);
s32 func_80028858(s32 from, s32 to);                /* how far an angle is from another: -2048..2048 */
s32 func_80039E94(Actor* actor, SVec* at, s32 whom); /* where he is (actor->target); 0: he is not there */
AnimTrack* func_8002A510(Body* b, s32 second);      /* the track its animation is on, or the one over it */
void func_8002A814(Body* b, Body* target);          /* whom a shot, or a blow, is meant for */
s32 func_8002ABD8(Body* b, s32 kind);               /* the bone of a kind, */
s32 func_8002B5F0(Body* b, s32 bone, SVec* at);     /* and where it is; */
s32 func_8002B7B4(Body* b, u32 bone, s32 angle);    /* it is turned: to a side, */
s32 func_8002B840(Body* b, u32 bone, s32 angle);    /* and up or down */
void func_8004217C(Actor* actor, SVec* at, s32 bone, s32 kind); /* where a bone is (0: the one of that kind) */
/* and it is turned to a place: where it is itself, and the angles from there (up or down, around) */
void func_800421D0(Actor* actor, SVec* angles, SVec* at, SVec* target, s32 bone, s32 kind);
/* Nothing is left of these three, but they are still called: */
void func_80023680(Shot* s, s32 time);
void func_80023688(Shot* s, Shot** by);
void func_80023690(Shot* s, SVec* at, s32 up, s32 around);
/* (bones, by their kinds: hands, or what is in them) */
#define BONE_THROWS 3
#define BONE_GUN 26   /* a gun on each side: */
#define BONE_GUN_2 27
#define BONE_BIG_GUN 28 /* a tank's */
#define BONE_SHOOTS 30
#define WHAT_TANK 8 /* (spawn->what) */
#define WEAPONS_FROM 41 /* (Body) */
/* about how far away something is on the ground (for the angle up or down to it) */
static inline s32 distanceOnGround(s32 x, s32 y) {
    x = ABS(x);
    y = ABS(y);
    return x < y ? y + (x * 13 >> 5) : x + (y * 13 >> 5);
}
/* The actor turns to a place: a bone (its head, its upper body) as far as that goes, and itself for the rest. 0: it does not
 * see the place, or does not look there yet (width: so far off is all right; 0: that is not asked) */
static inline s32 turnTo(Actor* actor, SVec* to, SVec* angles, s32 width) {
    s32 up = 0;
    s32 around = ratan2(actor->at.x - to->x, to->y - actor->at.y);
    s32 off = func_80028858(around, actor->lean.y);
    s32 z;
    if (ABS(off) > 512) {
        actor->angleTo = around;
    }
    if (ABS(off) > actor->sight >> 1 || (width > 0 && ABS(off) > width)) {
        return 0;
    }
    z = to->z - actor->at.z;
    if (ABS(z) > 64) {
        up = ratan2(z, distanceOnGround(to->x - actor->at.x, to->y - actor->at.y));
    }
    if (actor->bones[0] != 0 && !(actor->flags & ACTOR_STIFF)) {
        if (actor->turnSpeed > 0 && ABS(off) > 341) {
            off = off < 0 ? -341 : 341;
            actor->angleTo = around + off;
        }
        func_8002B7B4(actor->body, actor->bones[0], -off);
        func_8002B840(actor->body, actor->bones[0], -func_80028858(up, actor->lean.x));
    } else {
        actor->angleTo = around;
    }
    angles->x = up;
    angles->y = around;
    angles->z = 0;
    return 1;
}
/* a shot goes a little astray: an angle of 0 up to nearly that */
static inline s32 astray(s32 most) {
    return (rand() & 0xFFF) * most >> 12;
}
/* A tank's big gun: the turret turns to whom it shoots at, the gun goes up or down, and it fires each three seconds */
static inline void shootBigGun(Actor* actor, s32 kind, s32 width, s32 whom) {
    SVec target, from, at, angles;
    s32 around, off, z;
    s32 up = 0;
    s32 gun = actor->bones[2];
    if (!func_80039E94(actor, &target, whom)) {
        return;
    }
    around = ratan2(actor->at.x - target.x, target.y - actor->at.y);
    off = func_80028858(around, actor->lean.y);
    if (ABS(off) > actor->sight >> 1 || (width > 0 && ABS(off) > width)) {
        return;
    }
    if (actor->bones[0] != 0) {
        func_8002B5F0(actor->body, actor->bones[0], &from);
        around = ratan2(from.x - target.x, target.y - from.y);
        func_8002B7B4(actor->body, actor->bones[0], -func_80028858(around, actor->lean.y));
    } else {
        actor->angleTo = around;
    }
    if (actor->bones[1] > 0) {
        func_8002B5F0(actor->body, actor->bones[1], &from);
        z = target.z - from.z;
        if (ABS(z) > 64) {
            s32 turn;
            up = ratan2(z, distanceOnGround(target.x - from.x, target.y - from.y));
            turn = func_80028858(up, actor->lean.x);
            if (turn > 193) {
                turn = 193;
            }
            if (turn < -91) {
                turn = -91;
            }
            func_8002B840(actor->body, actor->bones[1], -turn);
        }
    }
    if ((u32)actor->time < 0x3000) {
        return;
    }
    func_8004217C(actor, &at, gun, BONE_BIG_GUN);
    angles.x = up + 56 - astray(113);
    angles.y = around + 22 - astray(45);
    actor->shot = func_80024D1C(kind, &at, angles.x, angles.y, actor->what);
    if (actor->shot != NULL) {
        func_8002A814(actor->shot->body, actor->target);
        func_80023688(actor->shot, &actor->shot);
    }
    actor->time = 0;
}
/* two guns, one on each side: they are turned to the target, and fire if they are to */
static inline void shootTwoGuns(Actor* actor, s32 kind, SVec* target, SVec* angles, s32 fires, s32 side) {
    s32 bone;
    for (bone = BONE_GUN_2; bone >= BONE_GUN; bone--) {
        SVec at, aim;
        Shot* s;
        func_800421D0(actor, angles, &at, target, 0, bone);
        if (!fires) {
            continue;
        }
        aim.x = angles->x + 34 - astray(68);
        aim.y = angles->y + (bone == BONE_GUN_2 ? -astray(34) : astray(34));
        s = func_80024D1C(kind, &at, aim.x, aim.y, side);
        if (bone == BONE_GUN_2) {
            actor->shot = s;
        }
        if (s != NULL) {
            func_8002A814(s->body, actor->target);
        }
    }
}
/* a tank's small guns; the tank itself turns */
static inline void shootSmallGuns(Actor* actor, s32 kind, s32 width, s32 whom) {
    SVec target, angles;
    s32 around, off;
    s32 fires = 0;
    if (!func_80039E94(actor, &target, whom)) {
        return;
    }
    around = ratan2(actor->at.x - target.x, target.y - actor->at.y);
    off = func_80028858(around, actor->lean.y);
    actor->angleTo = around;
    width <<= 12; /* (an angle is not that large: it is never asked how far it is off) */
    if (ABS(off) > actor->sight >> 1 || (width > 0 && ABS(off) > width)) {
        return;
    }
    angles.x = 0;
    angles.y = around;
    angles.z = 0;
    if ((u32)actor->time >= 1229) {
        fires = 1;
        actor->time = 0;
    }
    shootTwoGuns(actor, kind, &target, &angles, fires, actor->what);
}
/* STEP_SHOOT: with animation `anim`, at `whom` (actor1.c, in the upper half), if it looks there (width, in the upper
 * half: so far off is all right; 0: anywhere it sees). kind: SHOT_, or from 8 on one of the spawn's own. In each frame
 * it turns to whom it shoots at; it fires at the animation's mark (or its key 2, or 3), or after some time */
void func_8003BDDC(Actor* actor, s32 kind, s32 width, s32 whom, s32 anim) {
    SVec target, angles, at;
    s32 side, key, hasMark, fires, bone;
    u32 since;
    if (actor->spawn->what == WHAT_TANK) {
        if (kind >= 8) {
            kind = actor->spawn->shots[kind - 8];
        }
        if (kind == SHOT_TANK) {
            shootBigGun(actor, kind, (width >> 16) & 0xFFF, whom);
        } else {
            shootSmallGuns(actor, kind, width >> 16, whom);
        }
        return;
    }
    if (!func_80039E94(actor, &target, whom) || !turnTo(actor, &target, &angles, (width >> 16) & 0xFFF)) {
        return;
    }
    if (actor->animNext != anim) {
        actor->animNext = anim;
        return;
    }
    side = actor->what;
    if (actor->flags & ACTOR_SHOCK) {
        side = 3;
    }
    key = func_8002A510(actor->body, 0)->time / 2 >> 12;
    hasMark = func_8002A510(actor->body, 0)->marks & MARK_KEY;
    fires = func_8002A510(actor->body, 0)->marks & MARK_PASSED;
    if (kind == SHOT_DEST) { /* (a destroyer droid) */
        if (!hasMark) {
            fires = key == 3;
        }
        func_8002A510(actor->body, 0)->marks &= ~MARK_PASSED;
        shootTwoGuns(actor, kind, &target, &angles, fires, side);
        return;
    }
    if (kind >= 8) {
        kind = actor->spawn->shots[kind - 8];
    }
    if (kind == 4) { /* (one shot that was to go on and be turned; there is no such kind any longer) */
        if (actor->shot != NULL) {
            func_800421D0(actor, &angles, &at, &target, actor->bones[2], BONE_SHOOTS);
            func_80023680(actor->shot, 2048);
            func_80023690(actor->shot, &at, angles.x, angles.y);
            return;
        }
        /* (the original does not set `at`; there is one such step, in a script of level 2, that never gets there) */
        at.x = at.y = at.z = 0;
        actor->shot = func_80024D1C(kind, &at, angles.x, angles.y, side);
        if (actor->shot != NULL) {
            func_8002A814(actor->shot->body, actor->target);
            func_80023688(actor->shot, &actor->shot);
        }
        return;
    }
    since = actor->time; /* (unsigned: it is less than 0 for the pause after a shot, and that is as if it were long ago) */
    if (!hasMark) {
        fires = key == 0 ? since >= 2457 : key == 2;
    }
    if (kind == 3 && since >= 205) {
        fires = 1;
    } else if (since < 1228) {
        fires = 0;
    }
    if (kind == 5 || kind == SHOT_BALL || kind == SHOT_THERMAL) { /* thrown: */
        /* higher, the further it is (but then it is aimed anew, and that is lost) */
        angles.x += SquareRoot0((actor->at.x - target.x) * (actor->at.x - target.x) +
                                (actor->at.y - target.y) * (actor->at.y - target.y) +
                                (actor->at.z - target.z) * (actor->at.z - target.z)) << 13;
        bone = actor->bones[3];
    } else if (kind == SHOT_EVIL_FORCE || kind == 24) {
        bone = func_8002ABD8(actor->body, BONE_THROWS);
    } else {
        bone = actor->bones[2];
    }
    func_800421D0(actor, &angles, &at, &target, bone, BONE_SHOOTS);
    if (!fires) {
        return;
    }
    func_8002A510(actor->body, 0)->marks &= ~MARK_PASSED;
    if (kind != SHOT_FORCE && kind != 24) {
        angles.x -= astray(113);
        if (kind != SHOT_STAKE) {
            angles.x += 56;
        }
        angles.y += 56 - astray(113);
    }
    actor->shot = func_80024D1C(kind, &at, angles.x, angles.y, side);
    if (actor->shot != NULL) {
        if (kind != SHOT_EVIL_FORCE) {
            func_8002A814(actor->shot->body, actor->target);
        }
        func_80023688(actor->shot, &actor->shot);
    }
    actor->time = -(actor->spawn->unk1A * (rand() & 0xFFF) >> 12);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003E5EC);
#else
/* its body hits nobody (any longer) */
void func_8003E5EC(Actor* actor) {
    actor->body->part = 0;
    actor->body->partWhat = 0;
    actor->body->reach = 0;
    actor->body->weapon = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003E61C);
#else
/* STEP_STRIKE, STEP_STRIKE_2: a blow at `whom` with animation `anim`; 1: it is over. weapon: its line in D_8007AC4C
 * (level.c), bone: what it strikes with: that hits whom it touches for as long as the animation plays, or only in the
 * frames it is marked */
s32 func_8003E61C(Actor* actor, s32 whom, s32 anim, s32 weapon, s32 bone) {
    SVec target, angles;
    if (actor->time < actor->pause || !func_80039E94(actor, &target, whom) || !turnTo(actor, &target, &angles, 0)) {
        return 0;
    }
    func_8002A814(actor->body, actor->target);
    if (actor->frames < 2 || actor->animNext != anim) {
        actor->animNext = anim;
        return 0;
    }
    if ((func_8002A510(actor->body, 0)->marks & (MARK_KEY | MARK_PASSED)) == MARK_KEY) {
        func_8003E5EC(actor);
    } else {
        actor->body->part = bone;
        actor->body->partWhat = weapon >= 20 ? TOUCH_BLOW_2 : TOUCH_BLOW;
        actor->body->weapon = weapon + WEAPONS_FROM;
        actor->body->reach = 0;
    }
    if (!(func_8002A510(actor->body, 0)->marks & MARK_ENDED)) {
        return 0;
    }
    func_8002A510(actor->body, 0)->marks &= ~MARK_ENDED;
    func_8003E5EC(actor);
    actor->time = 0;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003F164);
#else
s32 func_80041DEC(s32 a, s32 how, s32 b); /* compares: 0 ==, 1 >=, 2 <=, 3 !=, 4 >, 5 < */
/* STEP_SHOT_NEAR: is one of the others' shots (BODY_SHOT) so near (how: 0, 2, 5), or are they all so far away (1, 3, 4)? */
s32 func_8003F164(Actor* actor, s32 how, s32 distance) {
    s32 all = 0; /* (the original leaves it unset if `how` is none of these; there is no such script) */
    Shot* s;
    switch (how) {
    case 0:
    case 2:
    case 5:
        all = 0;
        break;
    case 1:
    case 3:
    case 4:
        all = 1;
        break;
    }
    for (s = D_800B6DDC; s != NULL; s = s->next) {
        if (s->body->side != actor->what && s->body->side != 0 && s->what == BODY_SHOT) {
            s32 far = (s->at.x - actor->at.x) * (s->at.x - actor->at.x) + (s->at.y - actor->at.y) * (s->at.y - actor->at.y) +
                      (s->at.z - actor->at.z) * (s->at.z - actor->at.z);
            if ((func_80041DEC(far, how, distance * distance) != 0) != all) {
                return !all;
            }
        }
    }
    return all;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003F310);
#else
void func_80038B38(Actor* actor);              /* it has no such animation */
Body* func_8002A574(Body* from, s32 what, s32 angle, s32 width, s32 range, s32 how); /* the nearest one (body.c); */
#define FIND_NEAR 1
#define FIND_AIMED 3 /* that is meant for it */
s32 func_8002A1A0(Body* b, s32 anim, s32 how); /* an animation over the one that plays */
#define ANIM_BLENDS 4
/* Its lightsaber is held against `by`. 0: where he is (`angle`), and how far that is from where the actor looks (`off`);
 * 1: it does so already (it turns, if he is behind it) */
s32 func_80041C64(Actor* actor, Body* by, s32* angle, s32* off);
/* an animation over the one that plays, if it has that one */
static inline void animOver(Actor* actor, s32 anim) {
    if (actor->body->kind->animCount < anim) {
        func_80038B38(actor);
        anim = 0;
    }
    func_8002A1A0(actor->body, anim, ANIM_BLENDS);
}
/* STEP_DEFEND: against a shot that is meant for it, or else one that is very near. There are ten animations for that,
 * from `anim` on: five for where it comes from, from one side over the front to the other, and five others for the
 * same. 0: there is no shot, or it comes from behind */
s32 func_8003F310(Actor* actor, s32 anim) {
    s32 angle, off;
    s32 done = 1;
    Body* by = func_8002A574(actor->body, 0, actor->angle, 2048, 0xF00, FIND_AIMED);
    if (by == NULL) {
        by = func_8002A574(actor->body, BODY_SHOT, actor->angle, 1024, 0x200, FIND_NEAR);
    }
    if (by == NULL) {
        return 0;
    }
    if (func_80041C64(actor, by, &angle, &off)) {
        return 1;
    }
    if (ABS(off) > 1024) { /* from behind: it turns */
        actor->angleTo = angle;
        done = 0;
    } else if (off != 56 && off != -56) { /* (these two: `anim`) */
        s32 bone = actor->bones[0];
        if (off > -56 && off < 56) {
            anim += 2;
        } else if (off >= 228) {
            if (off >= 342) {
                func_8002B7B4(actor->body, bone, off - 227);
            }
        } else if (off > 56) {
            anim += 1;
        } else if (off < -170) {
            if (off < -341) {
                func_8002B7B4(actor->body, bone, off + 227);
            }
            anim += 4;
        } else {
            anim += 3;
        }
        if ((rand() & 0xFFF) > 2048) {
            anim += 5;
        }
    }
    animOver(actor, anim);
    actor->flags |= ACTOR_DEFENDS;
    return done;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003F5B0);
#else
/* STEP_DEFEND: against a blow of `whom`, if it looks at him (width: so far off is all right; 0: a quarter turn; both in the
 * upper half). The animation is `anim` for the first kind of blow, the one after it for the second..., or the next one to
 * that. 0: there is no blow */
s32 func_8003F5B0(Actor* actor, s32 width, s32 whom, s32 anim) {
    SVec at;
    s32 angle, off;
    Body* by;
    width = (width >> 16) & 0xFFF;
    if (width == 0) {
        width = 1024;
    }
    if (!func_80039E94(actor, &at, whom)) {
        return 0;
    }
    angle = ratan2(actor->at.x - at.x, at.y - actor->at.y);
    off = func_80028858(angle, actor->lean.y);
    if (ABS(off) > width) {
        return 0;
    }
    by = actor->target;
    if (by->unk3C == 0) {
        return 0;
    }
    if (func_80041C64(actor, by, &angle, &off)) {
        return 1;
    }
    anim += (rand() & 1) + by->unk3C - 1;
    animOver(actor, anim);
    actor->flags |= ACTOR_DEFENDS;
    if (ABS(off) > 682) {
        actor->angleTo = angle;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003FE58);
#else
/* ACTOR_DEFENDS: until the animation is over, or it is hit */
void func_8003FE58(Actor* actor) {
    if (!(func_8002A510(actor->body, 1)->marks & MARK_ENDED) && !actor->unk11C) {
        return;
    }
    func_8002B7B4(actor->body, actor->bones[0], 0);
    func_8003E5EC(actor);
    func_8002A510(actor->body, 1)->marks &= ~MARK_ENDED;
    actor->flags &= ~ACTOR_DEFENDS;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor3", func_8003FF14);
#else
void func_8004EB80(s32 unused, s32 x, s32 y, s32 z, s32 what); /* sparks */
extern s32 D_800B77F0; /* until then there is no other such sound (the level's time) */
/* its lightsaber stops something (what: 0: a shot, 2: a blow, 1: TOUCH_BLOW_2): sparks and a sound, one of three */
void func_8003FF14(Actor* actor, s32 what) {
    KEPT SVec at; /* (the sound's channel keeps the address) */
    s32 sound;
    if (D_8009A9A0->time < D_800B77F0) {
        return;
    }
    sound = 0x8128;
    if (what == 1) {
        sound = 0x8131;
    } else if (what == 2) {
        sound = 0x812E;
    }
    D_800B77F0 = D_8009A9A0->time + 819;
    func_8002B5F0(actor->body, actor->bones[2], &at);
    func_8002E49C(3, 0xA00);
    func_8002E49C(0, 255);
    func_8002E4F0(0, sound + (u32)rand() % 3, NULL, &at.x, 0x1826);
    func_8004EB80(0, at.x, at.y, at.z, 1);
}
#endif
