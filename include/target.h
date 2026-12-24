#ifndef TARGET_H
#define TARGET_H

#include "common.h"
#include "game.h"
#include "actor.h"

/* Whom an actor means. The scripts say it with a number: the player, the nearest one of a kind, or one of those that
 * the actor's spawn names. (In the original this is inlined nine times over, in actor3.c and actor4.c; func_80039E94 is
 * it alone.) */
#define WHO_PLAYER 0
#define WHO_NEAREST_1 1 /* the nearest of the player's side, he himself, too */
#define WHO_NEAREST_2 2
#define WHO_NEAREST_3 3
#define WHO_OTHERS 4    /* from here on: spawn->others */
/* A structure with one s16 in it is passed by value like this: the register's upper half has it. */
#define BY_VALUE(WORD) ((s16)((WORD) >> 16))
#define SQUARE(X) ((X) * (X))
#define SQUARE_DISTANCE(A, B) (SQUARE((A).x - (B).x) + SQUARE((A).y - (B).y) + SQUARE((A).z - (B).z))

extern List* D_8007A144;   /* the actors */
extern s32 D_8007A1B8;     /* the nearest of this kind (WHO_) was looked for in this frame of the actor's; -1: none yet: */
extern Body* D_8007A1BC;   /* he, */
extern s32 D_800B8208;     /* how far away, squared (FAR_AWAY: there is none), */
extern SVec D_800B7810;    /* and where */
List* func_8004E44C(List* list, List* copy); /* to go through a list while somebody else does */
void func_8004E424(List* list);
void* func_8004E4F8(List* list);
void* func_8004E50C(List* list);
Body* func_80042E0C(void); /* the player; NULL: he is not to be found now */

/* an actor by his spawn's number; not 0: he is not there, or about to go */
static inline s32 targetSpawned(s32 n, SVec* at, Body** body) {
    if (n >= 0 && n < D_8009A9A0->spawnCount) {
        Spawn* s = D_8009A9A0->spawns[n];
        if (s->made == 1) {
            Actor* other = s->actor;
            if (other != NULL) {
                *body = other->body;
                at->x = other->at.x;
                at->y = other->at.y;
                at->z = other->at.z;
                return other->stateBefore;
            }
        }
    }
    return 1;
}

/* The nearest one that is `what`, or this other thing: how far away he is, squared. If there is none, `body` is whoever was
 * found last, for this actor in this frame. (The original does not set `at` then: it is what the stack has there, and that
 * goes into D_800B7810. It matters for WHO_NEAREST_1 if the player is not to be found either, as he is dying, but somebody
 * of another kind was. In most scripts his place is still there; that is what `at` always is here. Only in level QUEEN's
 * script 17, step 8, the original aims at whatever the actor before has left on the stack.) */
static inline s32 targetNearest(Actor* a, s32 what, s32 orWhat, SVec* at, Body** body) {
    List copy;
    List* list;
    Actor* other;
    s32 nearest;
    if (D_8007A1B8 == what) {
        at->x = D_800B7810.x;
        at->y = D_800B7810.y;
        at->z = D_800B7810.z;
        *body = D_8007A1BC;
        return D_800B8208;
    }
    at->x = D_800B7810.x;
    at->y = D_800B7810.y;
    at->z = D_800B7810.z;
    list = func_8004E44C(D_8007A144, &copy);
    func_8004E4F8(list);
    nearest = FAR_AWAY;
    while ((other = func_8004E50C(list)) != NULL) {
        if (other != a && other->state == ACTOR_ACTS && other->stateBefore == 0 && other->health > 0 &&
            (other->what == what || other->what == orWhat)) {
            s32 far = SQUARE_DISTANCE(a->at, other->at);
            if (far < nearest) {
                at->x = other->at.x;
                at->y = other->at.y;
                at->z = other->at.z;
                D_8007A1BC = other->body;
                nearest = far;
            }
        }
    }
    func_8004E424(list);
    D_8007A1B8 = what;
    D_800B8208 = nearest;
    D_800B7810.x = at->x;
    D_800B7810.y = at->y;
    D_800B7810.z = at->z;
    if (body != NULL) {
        *body = D_8007A1BC;
    }
    return nearest;
}

/* where he is; a->target is his body. 0: there is nobody */
static inline s32 targetFind(Actor* a, s32 who, SVec* at) {
    Body* body = NULL;
    s32 found = 0;
    if (who >= WHO_OTHERS) {
        if (targetSpawned(a->spawn->others[who - WHO_OTHERS], at, &body) == 0) {
            found = 1;
        }
    } else {
        switch (who) {
        case WHO_PLAYER:
            body = func_80042E0C();
            if (body != NULL) {
                at->x = body->x;
                at->y = body->y;
                at->z = body->z;
                found = 1;
            }
            break;
        case WHO_NEAREST_1: {
            Body* other;
            s32 player = FAR_AWAY;
            body = func_80042E0C();
            if (body != NULL) {
                player = SQUARE(a->at.x - body->x) + SQUARE(a->at.y - body->y) + SQUARE(a->at.z - body->z);
            }
            other = body;
            if (player < targetNearest(a, WHO_NEAREST_1, 9, at, &other)) {
                at->x = body->x;
                at->y = body->y;
                at->z = body->z;
            } else {
                body = other;
            }
            if (body != NULL) {
                found = 1;
            }
            break;
        }
        case WHO_NEAREST_2:
            if (targetNearest(a, WHO_NEAREST_2, -1, at, &body) < FAR_AWAY) {
                found = 1;
            }
            break;
        case WHO_NEAREST_3:
            if (targetNearest(a, WHO_NEAREST_3, -1, at, &body) < FAR_AWAY) {
                found = 1;
            }
            break;
        }
    }
    a->target = body;
    return found;
}

#endif
