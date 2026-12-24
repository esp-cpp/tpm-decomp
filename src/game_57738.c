#include "common.h"
#include "game.h"
#include "faces.h"
#include "gte.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80057738);
#else
/* Numbers as the original has them: 4096 is 1, and a product is cut to that again (always down). What it does with the
 * GTE is plain arithmetic here: nobody looks at what is left in the GTE's registers (tools/gte_live.py). */
static inline s32 cut(s32 v) { /* to 16 bits, as the GTE does it: where it is not known that it is less */
    return v < -0x8000 ? -0x8000 : v > 0x7FFF ? 0x7FFF : v;
}
#define XY(V) (*(u32*)&(V)->x) /* x and y as one word: to compare, or to copy them */

s32 ratan2(s32 y, s32 x);
extern u32 D_80057734; /* the face that somebody holds on to (object2.c) */

/* Where does the way at -> to cross the edge from -> end, seen from above? How far on the way (4096: at its end), and
 * how far on the edge, *part; -1: it does not, or the edge is turned `off` or more from `around`. *angle: the
 * edge's. */
static s32 crosses(SVec* at, SVec* to, SVec* from, SVec* end, s32 around, s32 off, s32* part, s32* angle) {
    s16 wayX = to->x - at->x, wayY = to->y - at->y;
    s16 edgeX = end->x - from->x, edgeY = end->y - from->y;
    s16 x = at->x - from->x, y = at->y - from->y;
    s32 area = wayX * edgeY - edgeX * wayY;
    s32 onWay, onEdge, turned;
    if (area == 0) {
        return -1;
    }
    onWay = ((edgeX * y - x * edgeY) << 12) / area;
    onEdge = ((wayX * y - x * wayY) << 12) / area;
    if (onWay < 0 || onEdge < 0 || onWay > 4096 || onEdge > 4096) {
        return -1;
    }
    *angle = ratan2(-edgeX, edgeY) + 1024;
    turned = (*angle - around) << 20 >> 20;
    if (ABS(turned) >= off) {
        return -1;
    }
    *part = onEdge;
    return onWay;
}
/* The first edge on the way from one place to another that somebody can hold on to: where, and its angle (FAR_AWAY:
 * there is none). Its face is not more than `up` higher or lower than `to`. */
s32 func_80057738(SVec* at, SVec* to, SVec* edge, s32 radius, s32 up, s32 around, s32 off) {
    s32 nearest = FAR_AWAY;
    s32 angle = FAR_AWAY;
    s32 part = 0;
    FoundFace* f;
    SVec from, end;
    func_8005FE28(at, radius, FACES_NEAR, to, 4);
    while ((f = func_8005F880(FACE_HOLD, 1, 0)) != NULL) {
        s32 high = f->corners[0].z - to->z;
        SVec* last = &f->corners[3];
        s32 i;
        if (ABS(high) > up) {
            continue;
        }
        for (i = 0; i < 4; i++) {
            SVec* corner = &f->corners[i];
            s32 on, turned;
            s32 far;
            if (XY(corner) == XY(last)) {
                break; /* (it has only three) */
            }
            far = crosses(at, to, corner, last, around, off, &on, &turned);
            if (far >= 0 && far < nearest) {
                nearest = far;
                part = on;
                angle = turned;
                XY(&from) = XY(corner); /* (the next faces come to the same place) */
                XY(&end) = XY(last);
                edge->z = corner->z;
                D_80057734 = f->face;
            }
            last = corner;
        }
    }
    if (nearest != FAR_AWAY) {
        edge->x = from.x + ((end.x - from.x) * part >> 12);
        edge->y = from.y + ((end.y - from.y) * part >> 12);
    }
    return angle;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_800578F0);
#else
/* the light at a place: FaceHit and what is behind it */
typedef struct {
    /* 0x00 */ FaceHit under;
    /* 0x2C */ u32 from;  /* the color goes from this one (0: not set yet), */
    /* 0x30 */ u32 color; /* and is this now (the top byte: 256 steps, LIGHT_STEP a frame), */
    /* 0x34 */ u32 to;    /* the ground's; it goes to 9/16 of that and `light` */
    /* 0x38 */ SVec at;   /* and that is of this place */
} Lit;
AT(Lit, to, 0x34);
#define LIGHT_STEP 45
#define RED(C) ((C) << 4 & 0xFF0) /* a color's parts, as the GTE wants them */
#define GREEN(C) ((C) >> 4 & 0xFF0)
#define BLUE(C) ((C) >> 12 & 0xFF0)
s32 func_8005688C(SVec* at); /* the color of the ground there; -1: none, it stays as it was */
/* The color of who stands somewhere: 9/16 of the ground's and `light`; it changes a little in each frame. */
void func_800578F0(SVec* at, Lit* lit, u32 light) {
    s32 ground = func_8005688C(at);
    u32 now = lit->color;
    u32 from = lit->from;
    s32 step = (now >> 24) + LIGHT_STEP;
    u32 to;
    s32 moved = (XY(at) - XY(&lit->at)) | (at->z - lit->at.z);
    if (ground < 0) {
        ground = lit->to;
    }
    lit->to = ground;
    XY(&lit->at) = XY(at);
    lit->at.z = at->z;
    GTE_SET(GTE_IR0, 2304);
    GTE_SET(GTE_MAC1, RED(light));
    GTE_SET(GTE_MAC2, GREEN(light));
    GTE_SET(GTE_MAC3, BLUE(light));
    GTE_SET(GTE_IR1, RED(ground));
    GTE_SET(GTE_IR2, GREEN(ground));
    GTE_SET(GTE_IR3, BLUE(ground));
    GTE_GPL();
    to = GTE_GET(GTE_RGB2);
    if (moved) {
        lit->from = from = now;
        step = LIGHT_STEP - 1;
    }
    if (from == 0) {
        lit->from = from = to;
    }
    if (step > 256) {
        step = 256;
    }
    GTE_SET(GTE_RGBC, from);
    GTE_SET(GTE_IR0, step << 4);
    GTE_CSET(GTE_RFC, RED(to));
    GTE_CSET(GTE_GFC, GREEN(to));
    GTE_CSET(GTE_BFC, BLUE(to));
    GTE_DPCS();
    lit->color = (GTE_GET(GTE_RGB2) & 0xFFFFFF) | (step - 1) << 24;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80057A24);
#else
/* a color in some light: 0 to 31 for each of its parts, 5 bits each */
#define LIT_5(COLOR, LIGHT) ((COLOR) * ((LIGHT) & 31) >> 5)
u32 func_80057A24(u32 color, u32 light) {
    GTE_SET(GTE_RGBC, color); /* (func_800578F0 still finds it there) */
    return LIT_5(color & 0xFF, light) | LIT_5(color >> 8 & 0xFF, light >> 5) << 8 |
           LIT_5(color >> 16 & 0xFF, light >> 10) << 16 | (color & 0xFF000000);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80057A48);
#else
#define SIGN(V) ((V) > 0 ? 1 : (V) < 0 ? -1 : 0)
/* Where somebody goes on who has met a wall (func_80057418): along it, as far as the whole way goes in that direction
 * (not only what is left of it), and a little off it. `from` becomes the place where he touches the wall. 0: there is no such way (that never is) */
s32 func_80057A48(SVec* from, SVec* to, s32 unused, s32 unused2) {
    Search* s = SEARCH;
    s32 outX = s->bestHit[0], outY = s->bestHit[1];
    s32 x = outY, y = -outX; /* along the wall, one way or the other */
    s32 along = x * s->way[0] + y * s->way[1];
    from->x = s->bestAt[0];
    from->y = s->bestAt[1];
    if (along < 0) {
        x = -outY;
        y = outX;
        along = -along;
        if (along < 0) {
            XY(to) = XY(from);
            return 0;
        }
    }
    along = s->length * along >> 24;
    to->x = from->x + SIGN(x) + (along * x >> 12) + SIGN(outX) * 2;
    to->y = from->y + SIGN(y) + (along * y >> 12) + SIGN(outY) * 2;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80057BA4);
#else
/* (nobody calls it) the same, not on the ground only: `from` and `to` become the place where it touched the face; */
void func_80057BA4(SVec* from, SVec* to, s32 unused, s32 up) {
    Search* s = SEARCH;
    from->x = to->x = s->bestAt[0];
    from->y = to->y = s->bestAt[1];
    from->z = to->z = s->bestAt[2] - up;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80057BD8);
#else
/* and (nobody calls it, either; `from` was in registers, as func_80057BA4 leaves it) the way from there to `to` is
 * laid along the face, 1 off it */
void func_80057BD8(SVec* from, SVec* to) {
    Search* s = SEARCH;
    s32 x = (s16)(to->x - from->x), y = (s16)(to->y - from->y), z = (s16)(to->z - from->z);
    s32 off = 1 - cut((s->bestHit[0] * x + s->bestHit[1] * y + s->bestHit[2] * z) >> 12);
    to->x = x + cut(off * s->bestHit[0] >> 12);
    to->y = y + cut(off * s->bestHit[1] >> 12);
    to->z = z + cut(off * s->bestHit[2] >> 12);
}
#endif

/* tables between the functions (body.c, hand1.c, game_5D970.c use them by their names) */
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80057C80);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80058D28);
#else
/* is a ball (a place from the camera's, and its radius) out of sight? The renderer has the picture's four sides in the
 * GTE, where matrices for lights are else */
s32 func_80058D28(s32 x, s32 y, s32 z, s32 radius) {
    s32 one, two, three;
    GTE_SET(GTE_IR1, x);
    GTE_SET(GTE_IR2, y);
    GTE_SET(GTE_IR3, z);
    GTE_MVMVA(04BE012);
    one = GTE_GET(GTE_MAC1);
    two = GTE_GET(GTE_MAC2);
    three = GTE_GET(GTE_MAC3);
    if (one + radius < 0 || two + radius < 0 || three + radius < 0) {
        return 1;
    }
    GTE_SET(GTE_IR1, x);
    GTE_SET(GTE_IR2, y);
    GTE_SET(GTE_IR3, z);
    GTE_MVMVA(04DE012);
    return GTE_GET(GTE_MAC2) + radius < 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80058D98);
#else
extern Matrix D_800B7740;  /* the camera's */
extern s32 D_80059AC4;     /* so much higher it is taken (body.c); a word between the functions */
extern u16 D_800824A4[];   /* about a root / 8, by a line for each piece: its slope (6 bits), and where it begins */
/* Where in the list of what is drawn a place belongs: so far it is from the camera, nearer what is lower than that. */
void func_80058D98(s32* at) {
    s32 x = (s16)(at[0] - D_800B7740.t[0]);
    s32 y = (s16)(at[1] - D_800B7740.t[1]);
    s32 z = (s16)(at[2] + D_80059AC4 - D_800B7740.t[2]);
    u32 square = x * x + y * y + z * z;
    s32 depth = 1008;
    s32 down;
    if (square >> 26 == 0) {
        u32 root = D_800824A4[square >> 18];
        depth = ((root & 0x3F) * square >> 18) + (root >> 6);
    }
    down = (D_800B7740.m[1][0] * x + D_800B7740.m[1][1] * y + D_800B7740.m[1][2] * z) >> 12;
    *(s16*)SCRATCH(4) = depth - down / 13;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80058E78);
#else
/* a vector turned by a matrix (the other way round than the GTE does it) and moved */
#define TURNED(M, I, V) (((M)->m[0][I] * (V)->x + (M)->m[1][I] * (V)->y + (M)->m[2][I] * (V)->z) >> 12)
void func_80058E78(SVec* to, SVec* v, Matrix* m) {
    s32 x = TURNED(m, 0, v), y = TURNED(m, 1, v), z = TURNED(m, 2, v);
    to->x = cut(x);
    to->y = cut(y);
    to->z = cut(z);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80058E88);
#else
void func_80058E88(SVec* to, SVec* v, Matrix* m) {
    s32 x = TURNED(m, 0, v) + (s16)m->t[0], y = TURNED(m, 1, v) + (s16)m->t[1], z = TURNED(m, 2, v) + (s16)m->t[2];
    to->x = cut(x);
    to->y = cut(y);
    to->z = cut(z);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80058F38);
#else
void func_80059AC8(Matrix* m, SVec* angles);
void func_80059AD4(Matrix* m, SVec* angles, SVec* t);
void func_80059C04(Matrix* to, Matrix* a, Matrix* b);
/* A bone, and all that hangs on it, to their places in the world: each matrix is one from the bone before it (m) on.
 * Those in `loose` stay as they are, with what hangs on them. */
static void hang(Matrix* bones, ModelBone* model, s32 loose, s32 bone, Matrix* m) {
    s32 n = model[bone].children;
    s32 child = model[bone].child;
    func_80059C04(&bones[bone], m, &bones[bone]);
    for (; n != 0; n--) {
        if (!(1 << child & loose)) {
            hang(bones, model, loose, child, &bones[bone]);
        }
        child = model[child].next;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80059084);
#else
/* an animation that is seen */
typedef struct {
    AnimSeq* anim;
    u16* keys;     /* the next bone's */
    u8* passed;    /* by bone: how many keys */
    s32 time;
    s32 blend;
    s32 holds;
    s32 length;
    s32 groups, rank, rankOthers;
} Shown;
#define KEYS(ANIM, AT) ((AnimKey*)((u32*)(ANIM) + (AT)))
#define KEY_COUNT(KEYS) (((KEYS)[0].time & 0x7F) - 1) /* (without the first) */
#define KEY_BOTH(KEYS) (((KEYS)[1].time & (ANIM_PLACES | ANIM_ANGLES)) == (ANIM_PLACES | ANIM_ANGLES))
#define KEY(KEYS, N) (&(KEYS)[2 + ((N) << KEY_BOTH(KEYS))]) /* the N-th after the first */
#define BETWEEN(A, B, PART) ((A) + (((B) - (A)) * (PART) >> 12))
/* an angle between two (both 16 times that), the short way round */
static inline s32 between(s32 a, s32 b, s32 part) {
    s32 way = (b - a) * 16;
    if (way > 2048) {
        way -= 4096;
    }
    if (way < -2048) {
        way += 4096;
    }
    return a * 16 + (way * part >> 12);
}
/* What the animations make of a bone: its place and angles, from the ones it has when it stands still. Those that go
 * before all others count, each as much as it is blended in. */
static void pose(Shown* s, Shown* end, ModelBone* model, s32 bone, SVec* place, SVec* angles) {
    s32 x = 0, y = 0, z = 0, turnX = 0, turnY = 0, turnZ = 0;
    s32 blended = 0;
    s32 first = 0, second = 0; /* ranks */
    for (; s != end; s++) {
        s32 rank = s->groups & model->groups ? s->rank : s->rankOthers;
        s32 atX = 0, atY = 0, atZ = 0, toX = 0, toY = 0, toZ = 0;
        AnimKey* keys = NULL;
        if (1 << bone & s->anim->moves) {
            keys = KEYS(s->anim, *s->keys++);
        }
        if (second > rank || (first > rank && (blended & 0xF000))) {
            continue; /* (there is one before it, blended in to the end) */
        }
        if (keys != NULL) {
            AnimKey* p = &keys[0];
            AnimKey* a = &keys[1];
            s32 what = keys[1].time;
            s32 n = s->passed[bone];
            s32 count = KEY_COUNT(keys);
            if (n != 0) {
                AnimKey* key = KEY(keys, n - 1);
                if (what & ANIM_PLACES) {
                    p = key++;
                }
                if (what & ANIM_ANGLES) {
                    a = key;
                }
            }
            atX = p->x * 4;
            atY = p->y * 4;
            atZ = p->z * 4;
            if (count == 0 || (n == count && (s->holds || keys[0].time & ANIM_HOLDS))) {
                toX = a->x * 16;
                toY = a->y * 16;
                toZ = a->z * 16;
            } else {
                /* between that key and the next one, or the first again */
                AnimKey* p2 = &keys[0];
                AnimKey* a2 = &keys[1];
                s32 from = n != 0 ? KEY(keys, n - 1)->time : 0;
                s32 to = s->length;
                s32 part;
                if (n != count) {
                    AnimKey* key = KEY(keys, n);
                    to = key->time;
                    if (what & ANIM_PLACES) {
                        p2 = key++;
                    }
                    a2 = key;
                }
                part = (s16)((s->time - (from << 12)) / (to - from));
                if (what & ANIM_PLACES) {
                    atX = BETWEEN(atX, p2->x * 4, part);
                    atY = BETWEEN(atY, p2->y * 4, part);
                    atZ = BETWEEN(atZ, p2->z * 4, part);
                }
                if (what & ANIM_ANGLES) {
                    toX = between(a->x, a2->x, part);
                    toY = between(a->y, a2->y, part);
                    toZ = between(a->z, a2->z, part);
                } else {
                    toX = a->x * 16;
                    toY = a->y * 16;
                    toZ = a->z * 16;
                }
            }
            toX -= model->angles.x;
            toY -= model->angles.y;
            toZ -= model->angles.z;
            if (s->blend != 0x1000) {
                atX = atX * s->blend >> 12;
                atY = atY * s->blend >> 12;
                atZ = atZ * s->blend >> 12;
                toX = toX * s->blend >> 12;
                toY = toY * s->blend >> 12;
                toZ = toZ * s->blend >> 12;
            }
        }
        if (rank > first) {
            second = first;
            first = rank;
            x = atX;
            y = atY;
            z = atZ;
            turnX = toX;
            turnY = toY;
            turnZ = toZ;
            blended = s->blend;
        } else if (rank == first) {
            x += atX;
            y += atY;
            z += atZ;
            turnX += toX;
            turnY += toY;
            turnZ += toZ;
            blended += s->blend;
        } else {
            /* The original adds up those of the second rank, too, but does nothing with them. And what it takes for the
             * rank here is not that, but x and y: */
            s32 wrong = (x & 0xFFFF) | y << 16;
            if ((s8)second - wrong <= 0) {
                second = (u8)wrong;
            }
        }
    }
    place->x = x + model->place.x;
    place->y = y + model->place.y;
    place->z = z + model->place.z;
    angles->x = turnX + model->angles.x;
    angles->y = turnY + model->angles.y;
    angles->z = turnZ + model->angles.z;
}
/* All of a skeleton's bones as its animations have them now, on the matrix `at`. Nothing if they are paused. */
void func_80059084(Skeleton* s, Matrix* at) {
    Shown shown[4];
    Shown* end = shown;
    AnimState* state = s->anim;
    AnimTrack* track;
    Model* model;
    ModelBone* bone;
    SVec* turns = s->unkC;
    s32 i, k;
    if (state == NULL || state->paused) {
        return;
    }
    for (i = 0, track = state->tracks; i < 4; i++, track++) {
        AnimSeq* anim = track->anim;
        u8* passed = (u8*)track->state;
        u16* next = anim->keys;
        s32 now = (u32)track->time >> 12;
        if (track->flags == 0) {
            continue;
        }
        for (k = 0; k < anim->bones; k++) {
            if (1 << k & anim->moves) {
                AnimKey* keys = KEYS(anim, *next++);
                s32 count = KEY_COUNT(keys);
                s32 both = KEY_BOTH(keys);
                s32 n = passed[k];
                AnimKey* key = &keys[2 + (n << both)];
                while (n != count && key->time <= now) {
                    n++;
                    key += 1 + both;
                }
                passed[k] = n;
            }
        }
        if (track->flags & TRACK_SHOWS) {
            end->anim = anim;
            end->keys = anim->keys;
            end->passed = passed;
            end->time = track->time;
            end->blend = track->blend;
            end->holds = track->marks & MARK_HOLD;
            end->length = (u8)anim->length;
            end->groups = anim->groups;
            end->rank = track->unk3;
            end->rankOthers = track->unk2;
            end++;
        }
    }
    model = ADDR24(s->model);
    bone = model->bones;
    for (i = 0; i < model->boneCount; i++, bone++) {
        SVec place, angles;
        pose(shown, end, bone, i, &place, &angles);
        func_80059AD4(&s->bones[i], &angles, &place);
        if (turns[i].x != 0 || turns[i].y != 0) {
            /* turned by somebody (func_8002B7B4) */
            Matrix turn;
            func_80059AC8(&turn, &turns[i]);
            func_80059C04(&s->bones[i], &s->bones[i], &turn);
        }
    }
    hang(s->bones, model->bones, s->flags, 0, at);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80059AB0);
#else
void func_80059AB0(void) {
    GTE_CSET(GTE_ZSF3, 204);
    GTE_CSET(GTE_ZSF4, 153);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80059AC4);
#else
/* (a word where D_80059AC4 is kept, see func_80058D98) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80059AC8);
#else
/* a rotation: around x, then y, then z; and that at a place */
void func_80059AC8(Matrix* m, SVec* angles) {
    static const SVec none = {0};
    func_80059AD4(m, angles, (SVec*)&none);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80059AD4);
#else
typedef struct {
    s16 sin, cos;
} SinCos;
extern SinCos D_800828E4[]; /* of 1024 angles */
#define SINCOS(ANGLE) (&D_800828E4[((ANGLE) & 0xFFF) >> 2])
#define LAST(M) (*(s32*)&(M)->m[2][2]) /* (the last one is stored as a whole word: Matrix.turn is its sign) */
void func_80059AD4(Matrix* m, SVec* angles, SVec* t) {
    const SinCos* a = SINCOS(angles->x);
    const SinCos* b = SINCOS(angles->y);
    const SinCos* c = SINCOS(angles->z);
    s32 sinX = a->sin, cosX = a->cos, sinY = b->sin, cosY = b->cos, sinZ = c->sin, cosZ = c->cos;
    s32 cc = cosY * cosZ >> 12, cs = cosY * sinZ >> 12, sc = sinY * cosZ >> 12, ss = sinY * sinZ >> 12;
    m->t[0] = t->x;
    m->t[1] = t->y;
    m->t[2] = t->z;
    m->m[0][0] = cc - (sinX * ss >> 12);
    m->m[0][1] = sc + (sinX * cs >> 12);
    m->m[0][2] = -sinZ * cosX >> 12;
    m->m[1][0] = -cosX * sinY >> 12;
    m->m[1][1] = cosY * cosX >> 12;
    m->m[1][2] = sinX;
    m->m[2][0] = cs + (sinX * sc >> 12);
    m->m[2][1] = ss - (sinX * cc >> 12);
    m->m[2][2] = cosZ * cosX >> 12;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80059C04);
#else
/* What is `b` on `a`, in the world that `a` is in (`to` can be one of them). The rows are what is multiplied. */
void func_80059C04(Matrix* to, Matrix* a, Matrix* b) {
    s32 a00 = a->m[0][0], a01 = a->m[0][1], a02 = a->m[0][2];
    s32 a10 = a->m[1][0], a11 = a->m[1][1], a12 = a->m[1][2];
    s32 a20 = a->m[2][0], a21 = a->m[2][1], a22 = a->m[2][2];
    s32 x, y, z, i;
    for (i = 0; i < 2; i++) {
        x = b->m[i][0];
        y = b->m[i][1];
        z = b->m[i][2];
        to->m[i][0] = (a00 * x + a10 * y + a20 * z) >> 12;
        to->m[i][1] = (a01 * x + a11 * y + a21 * z) >> 12;
        to->m[i][2] = (a02 * x + a12 * y + a22 * z) >> 12;
    }
    x = b->m[2][0];
    y = b->m[2][1];
    z = b->m[2][2];
    to->m[2][0] = (a00 * x + a10 * y + a20 * z) >> 12;
    to->m[2][1] = (a01 * x + a11 * y + a21 * z) >> 12;
    LAST(to) = (a02 * x + a12 * y + a22 * z) >> 12;
    x = (s16)b->t[0];
    y = (s16)b->t[1];
    z = (s16)b->t[2];
    to->t[0] = ((a00 * x + a10 * y + a20 * z) >> 12) + a->t[0];
    to->t[1] = ((a01 * x + a11 * y + a21 * z) >> 12) + a->t[1];
    to->t[2] = ((a02 * x + a12 * y + a22 * z) >> 12) + a->t[2];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80059D6C);
#else
/* a matrix, larger or smaller in each direction (scale: 4096, and what is nearly that: as it is) */
#define NEARLY_1(V) ((V) >= 4090 && (V) < 4102)
void func_80059D6C(Matrix* m, s16* scale) {
    s32 x = scale[0], y = scale[1], z = scale[2];
    if (NEARLY_1(x) && NEARLY_1(y) && NEARLY_1(z)) {
        return;
    }
    m->m[0][0] = m->m[0][0] * x >> 12;
    m->m[1][0] = m->m[1][0] * x >> 12;
    m->m[2][0] = m->m[2][0] * x >> 12;
    m->m[0][1] = m->m[0][1] * y >> 12;
    m->m[1][1] = m->m[1][1] * y >> 12;
    m->m[2][1] = m->m[2][1] * y >> 12;
    m->m[0][2] = m->m[0][2] * z >> 12;
    m->m[1][2] = m->m[1][2] * z >> 12;
    LAST(m) = m->m[2][2] * z >> 12;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_80059E98);
#else
/* The camera's rotation: func_80059AC8's for x and y only, but the angles are not rounded to a multiple of 4: what is
 * between two sines of the table counts, too. */
static inline s32 finer(s32 a, s32 b, s32 angle) {
    return a + ((b - a) * ((angle & 3) << 10) >> 12);
}
void func_80059E98(Matrix* m, s16* angles) {
    const SinCos* a = SINCOS(angles[0]);
    const SinCos* a2 = SINCOS(angles[0] + 4);
    const SinCos* b = SINCOS(angles[1]);
    const SinCos* b2 = SINCOS(angles[1] + 4);
    s32 sinX = finer(a->sin, a2->sin, angles[0]), cosX = finer(a->cos, a2->cos, angles[0]);
    s32 sinY = finer(b->sin, b2->sin, angles[1]), cosY = finer(b->cos, b2->cos, angles[1]);
    m->m[0][0] = cosY;
    m->m[0][1] = sinY;
    m->m[0][2] = 0;
    m->m[1][0] = cosX * -sinY >> 12;
    m->m[1][1] = cosX * cosY >> 12;
    m->m[1][2] = sinX;
    m->m[2][0] = sinX * sinY >> 12;
    m->m[2][1] = -(sinX * cosY) >> 12;
    LAST(m) = cosX;
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_8005A09C);
#else
/* is a point outside of the edge between two corners, seen from above? (Its z does not count) */
#define OUTSIDE(A, B, P) (((B)->x - (A)->x) * ((P)->y - (A)->y) - ((B)->y - (A)->y) * ((P)->x - (A)->x) > 0)
s32 func_8005A09C(SVec* at, void* face) {
    Search* s = SEARCH;
    SVec* c = ((FoundFace*)face)->corners;
    XY(&s->from) = XY(at); /* (always: func_8005F880 looks for crates there) */
    s->from.z = at->z;
    if (OUTSIDE(&c[0], &c[1], at) || OUTSIDE(&c[1], &c[2], at) || OUTSIDE(&c[3], &c[0], at) ||
        (XY(&c[2]) != XY(&c[3]) && OUTSIDE(&c[2], &c[3], at))) {
        return 0;
    }
    /* what func_8005A1B0 wants to know of it: */
    s->corners[0].x = c->x;
    s->corners[0].y = c->y;
    s->corners[0].z = c->z;
    func_8005A510(c);
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_8005A1B0);
#else
/* and how much higher than the point the face is there (less than 0: it is under it) */
s32 func_8005A1B0(void) {
    Search* s = SEARCH;
    s32 up = s->normal.z;
    if (up > 16 && up < 4080) {
        s32 x = (s16)(s->from.x - s->corners[0].x);
        s32 y = (s16)(s->from.y - s->corners[0].y);
        s32 z = (s16)(s->from.z - s->corners[0].z);
        s32 off = (s->normal.x * x + s->normal.y * y + s->normal.z * z) >> 12;
        return -((s16)(0x200000 / up) * cut(off)) >> 9;
    }
    return s->corners[0].z - s->from.z; /* (it is level, or not to be stood on) */
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_8005A258);
#else
/* ---- does a ball touch a face? ---- */
s32 func_8006031C(s32 x, s32 y, s32 z, SVec* unit); /* a vector's length, and that vector 4096 long */
#define PART(V) ((s16)(V)) /* (what the GTE takes of a number) */
#define SET(V, X, Y, Z) ((V).x = (X), (V).y = (Y), (V).z = (Z))
static inline Vec3 vec(s32 x, s32 y, s32 z) {
    Vec3 v;
    SET(v, x, y, z);
    return v;
}
static inline Vec3 vec_of(const SVec* a) {
    return vec(a->x, a->y, a->z);
}
static inline s32 dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static inline Vec3 minus(const SVec* a, const SVec* b) {
    return vec(PART(a->x - b->x), PART(a->y - b->y), PART(a->z - b->z));
}
static inline Vec3 cross(Vec3 a, Vec3 b) {
    return vec(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static Vec3 unit(Vec3 v);
static u32 root(u32 n);

/* (nobody calls this one) A ball goes `length` from Search.from on: does it hit the face? Where it touches the
 * face's plane a circle and the face are compared, both in that plane (circle_touches). */
static s32 circle_touches(s32 radius, s32 x, s32 y, s32 (*c)[2]);
s32 func_8005A258(void* face, s32 radius, s32 length) {
    Search* s = SEARCH;
    SVec* c = ((FoundFace*)face)->corners;
    Vec3 way = vec(s->way[0], s->way[1], s->way[2]);
    Vec3 from = minus(&s->from, &c[0]);
    Vec3 n, right, up;
    SVec one;
    s32 flat[5][2];
    s32 closer, off, distance, i;
    func_8005A510(c);
    n = vec_of(&s->normal);
    closer = -cut(dot(way, n) >> 12);
    off = cut(dot(from, n) >> 12);
    if (closer <= 0 || off < 0 || off - radius >= length) {
        return 0;
    }
    off -= radius;
    distance = 0;
    if (off >= 0) {
        if (off >= cut(PART(closer) * PART(length) >> 12)) {
            return 0;
        }
        distance = (off << 12) / closer;
    }
    up = vec(c[0].x - c[1].x, c[0].y - c[1].y, c[0].z - c[1].z);
    func_8006031C(up.x, up.y, up.z, &one);
    up = vec_of(&one);
    right = cross(n, up);
    SET(right, right.x >> 12, right.y >> 12, right.z >> 12);
    s->at.x = s->from.x + (way.x * PART(distance) >> 12);
    s->at.y = s->from.y + (way.y * PART(distance) >> 12);
    s->at.z = s->from.z + (way.z * PART(distance) >> 12);
    for (i = 0; i < 4; i++) {
        flat[i][0] = cut(dot(right, vec_of(&c[i])) >> 12);
        flat[i][1] = cut(dot(up, vec_of(&c[i])) >> 12);
    }
    return circle_touches(radius, cut(dot(right, vec_of(&s->at)) >> 12), cut(dot(up, vec_of(&s->at)) >> 12), flat);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_8005A510);
#else
/* the way out of a face, from the turn its corners go round: to Search.normal */
void func_8005A510(SVec* c) {
    Vec3 n = cross(minus(&c[0], &c[1]), minus(&c[3], &c[1]));
    func_8006031C(n.x >> 8, n.y >> 8, n.z >> 8, &SEARCH->normal);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_8005A598);
#else
/* (only func_8005A258 calls it) does a circle touch a face with three corners (the last two are the same) or four? */
static s32 circle_touches(s32 radius, s32 x, s32 y, s32 (*c)[2]) {
    s32 i;
    s32 square = PART(radius) * PART(radius);
    s32* last = c[3];
    for (i = 0; i < 4; i++, last = c[i - 1]) {
        s32 sideX = c[i][0] - last[0], sideY = c[i][1] - last[1];
        /* so far it is outside of this side, times the side's length: */
        s32 out = -(sideX * (y - last[1]) - sideY * (x - last[0]));
        if (out > 0) {
            if (out >> 15 != 0 ||
                (PART(sideX) * PART(sideX) + PART(sideY) * PART(sideY)) * square - PART(out) * PART(out) < 0) {
                return 0;
            }
        }
        if (i < 3 && c[i][0] == c[i + 1][0] && c[i][1] == c[i + 1][1]) {
            break;
        }
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_8005A680);
#else
/* (part of func_80057738: crosses) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_8005A7E4);
#else
/* is the face all on one side of the box (Search.low, high)? */
#define ALL(C, TEST, OF) ((C)[0].OF TEST && (C)[1].OF TEST && (C)[2].OF TEST && (C)[3].OF TEST)
static inline s32 beside(Search* s, SVec* c) {
    s32 low = s->low[0], high = s->high[0];
    if (ALL(c, <= low, x) || ALL(c, >= high, x)) {
        return 1;
    }
    low = s->low[1];
    high = s->high[1];
    if (ALL(c, <= low, y) || ALL(c, >= high, y)) {
        return 1;
    }
    low = s->low[2];
    high = s->high[2];
    return ALL(c, <= low, z) || ALL(c, >= high, z);
}
static inline s32 corner_count(SVec* c) {
    return c[2].x == c[3].x && c[2].y == c[3].y && c[2].z == c[3].z ? 3 : 4;
}
static inline void swap(SVec* a, SVec* b) {
    SVec was = *a;
    *a = *b;
    *b = was;
}
static inline void put(s16* to, s32 x, s32 y, s32 z) {
    to[0] = x;
    to[1] = y;
    to[2] = z;
}

/* the ball is so far on its way when it touches the face or the edge: a bit less, 6, to stay off it */
#define KEEP_OFF(DISTANCE) ((DISTANCE) - 6 < 0 ? 0 : (DISTANCE) - 6)

/* the face itself is what it touches */
static s32 touches_face(Search* s) {
    put(s->hit, s->normal.x, s->normal.y, s->normal.z);
    s->kind = HITS_FACE;
    return 1;
}
/* an edge (from `from` on) is */
static s32 touches_edge(Search* s, Vec3 from, Vec3 side) {
    if (s->all != 0) {
        /* the way out is square to the edge */
        Vec3 v = vec(PART(from.x - s->at.x), PART(from.y - s->at.y), PART(from.z - s->at.z));
        v = unit(cross(side, unit(cross(side, v))));
        s->kind = HITS_EDGE;
        put(s->hit, v.x, v.y, v.z);
    }
    return 1;
}
/* Does it touch one of the edges on its way? Only those in `edges` (a bit for each, the first: from the last corner to
 * the first). */
static s32 meets_edges(Search* s, SVec* c, s32 count, s32 edges, s32 radius) {
    Vec3 way = vec(s->way[0], s->way[1], s->way[2]);
    s32 i;
    SVec* from = &c[count - 1];
    for (i = 0; i < count; from = &c[i], i++) {
        Vec3 edge, back, across, along;
        s32 apart, before, on;
        if (!(edges >> i & 1)) {
            continue;
        }
        edge = vec_of(&s->sides[i]);
        back = minus(from, &s->from);
        /* the distance of the two lines from each other */
        across = unit(cross(way, edge));
        apart = dot(across, back) >> 12;
        apart = ABS(apart);
        if (radius - apart <= 0) {
            continue;
        }
        /* where the ball's middle is that far from the edge, on its way */
        along = unit(cross(edge, across));
        before = cut(dot(along, back) >> 12) - root(s->radius2 - apart * apart);
        on = 0x1000000 / cut(dot(along, way) >> 12) * before;
        if (on < 0) {
            continue;
        }
        on = (on + 2048) >> 12;
        s->distance = on;
        if (on >= s->far) {
            continue;
        }
        on = PART(KEEP_OFF(on));
        {
            Vec3 at = vec(cut((way.x * on >> 12) - back.x), cut((way.y * on >> 12) - back.y),
                          cut((way.z * on >> 12) - back.z));
            SET(s->at, at.x + from->x, at.y + from->y, at.z + from->z);
            /* is that beside the edge, not before its begin? (Not behind its end is meant, too: but it compares with
             * its length times itself, not >> 12, which is always more) */
            on = dot(edge, at) >> 12;
            if (on >= 0 && on - dot(edge, edge) <= 0) {
                return touches_edge(s, vec_of(from), edge);
            }
        }
    }
    return 0;
}
/* The ball touches the face's plane already: does it touch the face? */
static s32 is_at(Search* s, SVec* c, s32 count, s32 radius, s32 off) {
    Vec3 n = vec_of(&s->normal);
    Vec3 way = vec(s->way[0], s->way[1], s->way[2]);
    /* the circle that the ball is in that plane (its radius times itself) */
    s32 circle = s->radius2 - off * off;
    s32 outside = 0;
    s32 touched = 0;
    s32 i;
    SVec* from = &c[count - 1];
    for (i = 0; i < count; from = &c[i], i++) {
        SVec* to = &c[i];
        Vec3 side = minus(to, from);
        Vec3 out = cross(side, n);
        Vec3 at = minus(&s->from, from);
        Vec3 there, k;
        s32 length = dot(side, side);
        s32 inside, on, end;
        SET(s->sides[i], side.x, side.y, side.z);
        SET(out, PART(out.x >> 12), PART(out.y >> 12), PART(out.z >> 12));
        inside = dot(out, at);
        if (inside >= 0) {
            continue;
        }
        if (length * circle - inside * inside <= 0) {
            outside |= 1 << i;
            continue;
        }
        /* The circle reaches over this side. Is it beside it, too, and not only near its line? (This is as the original
         * has it, with mistakes: z times z is there in the place of z, and what it compares with, `end`, is in a
         * register that is something else by then.) */
        SET(k, side.x, side.y, PART(side.z * side.z));
        there = minus(&s->from, to);
        on = dot(k, at);
        end = s->from.x - to->x;
        if (on < 0) {
            end = on * on - end;
            if (end >= 0) {
                outside |= 1 << i;
                continue;
            }
        }
        on = dot(k, there);
        if (on > 0 && on * on - end >= 0) {
            outside |= 1 << i;
            continue;
        }
        k = unit(cross(side, unit(cross(side, at))));
        if (dot(k, way) < 0) {
            return 0; /* (it goes away from it) */
        }
        put(s->edgeFrom, from->x, from->y, from->z);
        put(s->edge, side.x, side.y, side.z);
        touched++;
    }
    s->distance = 0;
    if (outside != 0) {
        return meets_edges(s, c, count, outside, radius);
    }
    if (touched == 0) {
        return touches_face(s);
    }
    return touches_edge(s, vec(s->edgeFrom[0], s->edgeFrom[1], s->edgeFrom[2]),
                        vec(s->edge[0], s->edge[1], s->edge[2]));
}
/* Does a ball on its way hit a face, not farther than `far`? What it touches of it (`kind`, `hit`: not set for an
 * edge if `all` is 0), where it is then, and how far that is: to Search. A face with FACE_TWO_SIDES is hit from
 * behind, too. */
s32 func_8005A7E4(void* face, s32 radius, s32 far) {
    Search* s = SEARCH;
    FoundFace* f = face;
    SVec* c = s->corners;
    Vec3 way;
    s32 count, turned, i;
    if (beside(s, f->corners)) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        SET(c[i], f->corners[i].x, f->corners[i].y, f->corners[i].z);
    }
    s->far = far;
    s->distance = far;
    way = vec(s->way[0], s->way[1], s->way[2]);
    for (turned = 0;; turned++) {
        Vec3 n;
        s32 closer, off, edges;
        func_8005A510(c);
        n = vec_of(&s->normal);
        closer = -cut(dot(n, way) >> 12);
        off = cut(dot(n, minus(&s->from, &c[0])) >> 12);
        if (off < 0 || closer <= 0) {
            /* it is behind it, or goes away from it: the same with the other side */
            if (turned || !(FACE_FLAGS(f->face) & FACE_TWO_SIDES)) {
                return 0;
            }
            swap(&c[0], &c[1]);
            swap(&c[2], &c[3]);
            continue;
        }
        count = corner_count(c);
        if (off < radius) {
            SET(s->at, s->from.x, s->from.y, s->from.z);
            return is_at(s, c, count, radius, off);
        }
        off -= radius;
        if (off > far || off > cut(PART(closer) * PART(far) >> 12)) {
            return 0;
        }
        s->distance = (off << 12) / closer;
        {
            s32 on = PART(KEEP_OFF(s->distance));
            SVec* from = &c[count - 1];
            SET(s->at, cut((way.x * on >> 12) + s->from.x), cut((way.y * on >> 12) + s->from.y),
                cut((way.z * on >> 12) + s->from.z));
            edges = 0;
            for (i = 0; i < count; from = &c[i], i++) {
                Vec3 side = minus(&c[i], from);
                Vec3 out = cross(side, n);
                SET(s->sides[i], side.x, side.y, side.z);
                SET(out, cut(out.x >> 12), cut(out.y >> 12), cut(out.z >> 12));
                if (dot(out, minus(&s->at, from)) < 0) {
                    if (radius == 0) {
                        return 0;
                    }
                    edges |= 1 << i;
                }
            }
        }
        /* (in the original it is at the beginning again if the distance is more than 0x7FFF; it is never over `far`) */
        if (edges == 0) {
            return touches_face(s);
        }
        return meets_edges(s, c, count, edges, radius);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_8005B204);
#else
/* the root of a number, rounded down */
static u32 root(u32 n) {
    u32 v = 0;
    u32 bit = 0x40000000;
    if ((s32)n >= 0) {
        GTE_SET(GTE_LZCS, n);
        bit >>= GTE_GET(GTE_LZCR) & 0x1C;
    }
    for (; bit != 0; bit >>= 2) {
        if (n >= v + bit) {
            n -= v + bit;
            v = (v >> 1) + bit;
        } else {
            v >>= 1;
        }
    }
    return v;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_8005B264);
#else
extern s16 D_80080424[]; /* 1 divided by roots */
/* a vector in the same direction, 4096 long (up if it is 0) */
static Vec3 unit(Vec3 v) {
    s32 zeros, square;
    s32 scale;
    GTE_SET(GTE_LZCS, ABS(v.x) | ABS(v.y) | ABS(v.z));
    zeros = 17 - GTE_GET(GTE_LZCR);
    if (zeros > 0) {
        SET(v, v.x >> zeros, v.y >> zeros, v.z >> zeros);
    }
    square = PART(v.x) * PART(v.x) + PART(v.y) * PART(v.y) + PART(v.z) * PART(v.z);
    GTE_SET(GTE_LZCS, square);
    zeros = GTE_GET(GTE_LZCR);
    if (square <= 0) {
        if (square == 0) {
            return vec(0, 0, 4096);
        }
        SET(v, v.x >> 1, v.y >> 1, v.z >> 1); /* (it does not fit into 31 bits) */
        square = (u32)square >> 2;
        zeros = 2;
    }
    zeros >>= 1;
    scale = D_80080424[zeros <= 10 ? (u32)square >> (10 - zeros) * 2 : (u32)square << (zeros - 10) * 2];
    return vec((v.x << zeros >> 4) * scale >> 12, (v.y << zeros >> 4) * scale >> 12,
               (v.z << zeros >> 4) * scale >> 12);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/game_57738", func_8005B3A0);
#else
/* Does a ball touch a face, that does not move? It is over the face, or not farther from an edge than its radius (4096
 * times less than that, in fact). Not looked at is how far it is from the face's plane, only the box. */
s32 func_8005B3A0(void* face, s32 radius) {
    Search* s = SEARCH;
    SVec* c = ((FoundFace*)face)->corners;
    SVec* from;
    Vec3 n;
    s32 i, count, touches = 1;
    if (beside(s, c)) {
        return 0;
    }
    func_8005A510(c);
    n = vec_of(&s->normal);
    count = corner_count(c);
    from = &c[count - 1];
    for (i = 0; i < count; from = &c[i], i++) {
        s32 inside = dot(unit(cross(minus(&c[i], from), n)), minus(&s->from, from));
        if (inside < 0) {
            touches = inside + radius > 0;
            break;
        }
    }
    put(s->bestNormal, s->normal.x, s->normal.y, s->normal.z);
    return touches;
}
#endif
