#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002EFC0);
#else
/* What light swords leave behind: the last places of an edge on the screen, each darker than the one before. */
typedef struct {
    /* 0x00 */ u32* face; /* the edge's */
    /* 0x04 */ s32 seen;  /* in this frame */
    /* 0x08 */ u32 points[8][2];
    /* 0x48 */ s32 at, count;
} Streak; /* size = 0x50 */
SIZE(Streak, 0x50);
extern Streak D_800B75FC[4];
/* the edges that were drawn (func_800838E4) */
typedef struct {
    u32* face;
    u32* packet;
} StreakEdge;
extern StreakEdge D_800B75D8[4];
void func_8002EFC0(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        D_800B75FC[i].face = NULL;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002EFE8);
#else
#define COLOR_DARKER(C) ((((C) >> 3 & 0x1F1F1F) + ((C) >> 1 & 0x7F7F7F)) | ((C) & 0xFF000000))
void func_8002EFE8(void) {
    StreakEdge* e;
    s32 i, k;
    for (e = D_800B75D8; e != D_800B75D8 + 4 && e->face != NULL; e++) { /* (four: see EDGES_END in draw.c) */
        s32 n = -1;
        for (i = 0; i < 4 && n == -1; i++) {
            if (D_800B75FC[i].face == e->face) {
                n = i;
            }
        }
        for (i = 0; i < 4 && n == -1; i++) {
            if (D_800B75FC[i].face == NULL) {
                D_800B75FC[i].count = 0;
                D_800B75FC[i].face = e->face;
                n = i;
            }
        }
        if (n >= 0) {
            Streak* s = &D_800B75FC[n];
            u32* edge = e->packet;
            u32 color = e->face[-1];
            s32 at;
            s->seen = 1;
            if (s->count < 8) {
                s->count++;
            }
            s->at = (s->at + 1) % 8;
            s->points[s->at][0] = edge[5];
            s->points[s->at][1] = edge[7];
            at = s->at;
            for (k = 1; k < s->count; k++) {
                s32 before = (at + 7) % 8;
                u32* p = (u32*)D_80088A08;
                if ((u32)(D_80088A2C - (u8*)p) < 37) {
                    break;
                }
                D_80088A08 += 36;
                ((u8*)p)[3] = 8;
                ((u8*)p)[7] = 0x38;
                p[1] = color; /* (the code is in the face's color) */
                p[5] = color;
                p[2] = s->points[at][0];
                p[6] = s->points[at][1];
                p[4] = s->points[before][0];
                p[8] = s->points[before][1];
                color = COLOR_DARKER(color);
                p[3] = color;
                p[7] = color;
                p[0] = (p[0] & 0xFF000000) | (edge[0] & 0xFFFFFF);
                edge[0] = (edge[0] & 0xFF000000) | ((u32)p & 0xFFFFFF);
                at = before;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        D_800B75D8[i].face = NULL;
        if (D_800B75FC[i].seen) {
            D_800B75FC[i].seen = 0;
        } else {
            D_800B75FC[i].face = NULL;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002F340);
#else
void func_800214FC(Body* b);
void func_800201C4(SVec* at, s32 b, s32 c, s32 d, s32 e);
void func_8001FD00(s32 kind, SVec* at, s32 c, s32 d, s32 e, s32 f, s32 g, u32 color, u32 color2, s32 h);
/* A piece's place while it falls: the matrix's translation has the place (low) and the speed (high) of each axis; the
 * word that is over in the rotation, how it turns: three times 5 bits, or 0x8000 and what is left of a last turn. */
#define PIECE(SPEED, AT) ((SPEED) << 16 | ((AT) & 0xFFFF))
/* it comes apart (or is whole again) */
void func_8002F340(Skeleton* s) {
    Model* model = ADDR24(s->model);
    KEPT SVec v; /* (the sound follows it: it goes on after this) */
    s16 i;
    func_800214FC(s->body);
    v.x = s->bones[0].t[0];
    v.y = s->bones[0].t[1];
    v.z = s->bones[0].t[2] + 80;
    if (model->flags & 1) {
        func_800201C4(&v, 64, 0x640, 0, rand() & 1);
        func_8001FD00(6, &v, 18, 1, 0x100, 1, 1, 0x80FFD0, 0x40FFD0, 0x7D0);
        func_8002E49C(3, 0x1400);
        func_8002E49C(0, 255);
        func_8002E4F0(0, 0x8116, NULL, &v.x, 0x822);
    }
    if (s->flags >= 0) {
        for (i = 1; i < model->boneCount; i++) {
            if (model->bones[i].part >= 0) {
                Matrix* m = &s->bones[i];
                s32 x = (s16)m->t[0];
                s32 y = (s16)m->t[1];
                s32 z = (s16)m->t[2];
                s32 a, b;
                v.x = rand() >> 8;
                v.y = rand() >> 8;
                v.z = (rand() >> 9) + 0x180;
                if (v.z & 1) {
                    v.x = -v.x;
                }
                if (v.z & 2) {
                    v.y = -v.y;
                }
                m->t[0] = PIECE(v.x, x + (v.x >> 4));
                m->t[1] = PIECE(v.y, y + (v.y >> 4));
                m->t[2] = PIECE(v.z, z + (v.z >> 4));
                a = rand() * 64 >> 16;
                b = rand() * 64 >> 16;
                m->turn = a | b * 32 | (rand() * 64 >> 16) * 1024;
            }
        }
        s->flags |= SKEL_IN_PIECES | SKEL_FALLS;
    } else {
        s->flags &= ~(SKEL_IN_PIECES | SKEL_FALLS);
    }
    s->drawn = 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002F654);
#else
void func_80059AC8(Matrix* m, SVec* angles); /* a rotation */
void func_80059AD4(Matrix* m, SVec* angles, SVec* t);
void func_80059C04(Matrix* to, Matrix* a, Matrix* b); /* a * b */
#define SLOWER(V) ((V) - ((V) > 0 ? 5 : -5))
/* the pieces fall a frame long, on a floor at `at`'s height */
void func_8002F654(Skeleton* s, Matrix* at) {
    Model* model = ADDR24(s->model);
    s32 floor = at->t[2];
    s32 moves = 0;
    s16 i;
    if (s->flags & SKEL_FALLS) {
        for (i = 1; i < model->boneCount; i++) {
            Matrix turn;
            SVec angles, v, none;
            Matrix* m = &s->bones[i];
            s16 x, y, z, turning;
            if (model->bones[i].part < 0) {
                continue;
            }
            angles.y = m->turn;
            if (m->turn & 0x8000) {
                if (m->turn & 0x7FFF) {
                    angles.y -= 16;
                    m->turn = angles.y;
                }
                angles.x = 0;
                angles.z = 0;
                angles.y = (angles.y & 0x7FFF) >> 1;
            } else {
                u16 t = m->turn;
                angles.x = (s16)(t << 11) >> 7;
                angles.y = (s16)(t << 6) >> 7;
                angles.z = (s16)(t << 1) >> 7;
            }
            x = m->t[0];
            y = m->t[1];
            z = m->t[2];
            v.x = m->t[0] >> 16;
            v.y = m->t[1] >> 16;
            v.z = m->t[2] >> 16;
            v.x = ABS(v.x) - 5 <= 0 ? 0 : SLOWER(v.x);
            v.y = ABS(v.y) - 5 <= 0 ? 0 : SLOWER(v.y);
            v.z -= 40;
            if (z == floor) {
                v.z = 0;
            }
            z += v.z >> 4;
            x += v.x >> 4;
            y += v.y >> 4;
            if (floor >= z && v.z != 0) {
                /* it bounces, half as fast, */
                s32 up = -v.z >> 1;
                z = ((floor - z) >> 1) + floor;
                v.z = up;
                if (up == 0) {
                    z = floor;
                }
                if (!(m->turn & 0x8000)) {
                    /* and lies flat from now on */
                    angles.x = 0x400;
                    angles.y = 0;
                    angles.z = 0;
                    func_80059AC8(m, &angles);
                    angles.x = 0;
                    m->turn = (rand() >> 9) * 16 | 0x8000;
                }
            }
            none.x = 0;
            none.y = 0;
            none.z = 0;
            turning = m->turn;
            func_80059AD4(&turn, &angles, &none);
            func_80059C04(m, &turn, m);
            m->turn = turning;
            m->t[0] = PIECE(v.x, x);
            m->t[1] = PIECE(v.y, y);
            m->t[2] = PIECE(v.z, z);
            moves = (s16)(moves | v.x | v.y | v.z | (m->turn & 0x7FFF));
        }
    }
    if (moves == 0) {
        s->flags &= ~SKEL_FALLS;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002FA44);
#else
/* the rotation the other way round */
void func_8002FA44(Matrix* m) {
    Matrix n;
    n.m[0][0] = m->m[0][0];
    n.m[0][1] = m->m[1][0];
    n.m[0][2] = m->m[2][0];
    n.m[1][0] = m->m[0][1];
    n.m[1][1] = m->m[1][1];
    n.m[1][2] = m->m[2][1];
    n.m[2][0] = m->m[0][2];
    n.m[2][1] = m->m[1][2];
    n.m[2][2] = m->m[2][2];
    n.turn = m->turn;
    n.t[0] = m->t[0];
    n.t[1] = m->t[1];
    n.t[2] = m->t[2];
    *m = n;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002FB08);
#else
/* the inverse of a rotation and a move */
void func_8002FB08(Matrix* to, Matrix* m) {
    s32 x, y, z;
    to->m[0][1] = m->m[1][0];
    to->m[0][2] = m->m[2][0];
    to->m[1][2] = m->m[2][1];
    to->m[1][0] = m->m[0][1];
    to->m[2][0] = m->m[0][2];
    to->m[2][1] = m->m[1][2];
    to->m[0][0] = m->m[0][0];
    to->m[1][1] = m->m[1][1];
    to->m[2][2] = m->m[2][2];
    x = m->t[0];
    y = m->t[1];
    z = m->t[2];
    to->t[0] = (-x * m->m[0][0] - y * m->m[0][1] - z * m->m[0][2]) >> 12;
    to->t[1] = (-x * m->m[1][0] - y * m->m[1][1] - z * m->m[1][2]) >> 12;
    to->t[2] = (-x * m->m[2][0] - y * m->m[2][1] - z * m->m[2][2]) >> 12;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002FC50);
#else
void func_8002FE68(AnimState* anim, s32 n);
static void anim_init(AnimState* anim, Skeleton* s) {
    u32 i;
    anim->paused = 0;
    anim->skeleton = s;
    for (i = 0; i < 4; i++) {
        anim->tracks[i].time = 0;
        anim->tracks[i].last = 0;
        func_8002FE68(anim, i);
    }
}
AnimState* func_8002FC50(Skeleton* s) {
    AnimState* anim = func_80011CB4(sizeof(AnimState));
    if (anim == NULL) {
        return NULL;
    }
    anim_init(anim, s);
    return anim;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002FCDC);
#else
s32 func_8002FCDC(AnimState* anim, Skeleton* s) {
    anim_init(anim, s);
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002FD44);
#else
void func_8003039C(AnimState* anim, s32 n);
/* an animation on a track that is free, or fades out: which one (-1: none) */
s32 func_8002FD44(AnimState* anim, AnimSeq* seq, s32 a, s32 b) {
    AnimTrack* track;
    u32 i;
    for (i = 0; i < 4; i++) {
        if (anim->tracks[i].flags == 0) {
            break;
        }
    }
    if (i >= 4) {
        for (i = 0; i < 4; i++) {
            if ((anim->tracks[i].flags & TRACK_FADES_OUT) && !(anim->tracks[i].flags & (TRACK_KEPT | TRACK_STAYS))) {
                func_8002FE68(anim, i);
                break;
            }
        }
        if (i >= 4) {
            return -1;
        }
    }
    track = &anim->tracks[i];
    track->anim = seq;
    track->blend = 0;
    track->unk2 = a;
    track->unk3 = b;
    track->speed = seq->speed;
    track->flags |= TRACK_PLAYS;
    func_8003039C(anim, i);
    return i;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002FE68);
#else
void func_8002FE68(AnimState* anim, s32 n) {
    anim->tracks[n].flags = 0;
    anim->tracks[n].anim = NULL;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002FE94);
#else
/* blended in, or out, in that time */
void func_8002FE94(AnimState* anim, s32 n, s32 time) {
    AnimTrack* track = &anim->tracks[n];
    track->flags = (track->flags & ~TRACK_FADES_OUT) | TRACK_SHOWS | TRACK_FADES_IN;
    track->blendSpeed = time > 0 ? 0x100000 / time : 0x1000;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002FF10);
#else
void func_8002FF10(AnimState* anim, s32 n, s32 time) {
    AnimTrack* track = &anim->tracks[n];
    track->flags &= ~TRACK_FADES_IN;
    if (track->anim != NULL) {
        track->flags |= TRACK_FADES_OUT;
        track->blendSpeed = time > 0 ? 0x100000 / time : 0x1000;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002FF9C);
#else
s32 func_8002FF9C(AnimState* anim, s32 n, s32 flags) {
    anim->tracks[n].flags |= flags;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8002FFC8);
#else
void func_8002FFC8(AnimState* anim, s32 n) {
    AnimTrack* track = &anim->tracks[n];
    track->blend = 0x1000;
    track->flags = (track->flags | TRACK_SHOWS) & ~TRACK_STOPS;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_80030004);
#else
void func_8002FF10(AnimState* anim, s32 n, s32 time);
/* a track's time goes on; at the animation's end it stops, starts again or is over */
void func_80030004(AnimState* anim, s32 n, s32 step) {
    AnimTrack* track = &anim->tracks[n];
    AnimSeq* seq;
    s32 over = 0;
    if (track->anim == NULL || step == 0) {
        return;
    }
    track->time = track->last + step;
    if (track->marks & MARK_KEY) {
        s32 key = track->key << 12;
        if (track->last < key && track->time >= key) {
            track->marks |= MARK_PASSED;
        }
    }
    seq = track->anim;
    if (track->time >= seq->length << 12) {
        s32 again = -1;
        track->marks |= MARK_ENDED;
        if (track->flags & TRACK_ENDS) {
            over = 1;
        } else if (track->marks & MARK_HOLD) {
        } else if (track->marks & MARK_STOP) {
            track->flags |= TRACK_STOPS;
        } else if (track->marks & MARK_FROM) {
            again = track->from << 12;
        } else if (track->flags & TRACK_STAYS) {
            track->flags |= TRACK_STOPS;
        } else if (track->flags & TRACK_FADES_AT_END) {
            track->time = seq->length << 12;
            func_8002FF10(anim, n, 0x400);
            track->flags |= TRACK_STOPS;
        } else if (!(track->flags & TRACK_HOLDS)) {
            again = track->time - seq->length * (track->time / seq->length & ~0xFFF);
        }
        if (again == -1) {
            track->time = seq->length << 12;
        } else {
            track->time = again;
            if (anim->skeleton != NULL) {
                func_8008470C(track->state, 0, sizeof(track->state));
            }
        }
    }
    if (over) {
        func_8002FE68(anim, n);
    } else {
        track->last = track->time;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_80030228);
#else
void func_80030004(AnimState* anim, s32 n, s32 step);
void func_8002FE68(AnimState* anim, s32 n);
/* one of an animation's tracks goes on by a frame's time, and blends in or out; the step it made */
s32 func_80030228(AnimState* anim, s32 time, s32 n, s32 step) {
    AnimTrack* track = &anim->tracks[n];
    if (anim->paused || track->flags == 0) {
        return 0;
    }
    if (!(track->flags & 0x10)) {
        if (step == 0) {
            step = time * track->speed * 2;
        }
        func_80030004(anim, n, step);
    }
    if (track->flags & 4) {
        track->blend += (time * track->blendSpeed) >> 8;
        if (track->blend >= 0x1000) {
            track->blend = 0x1000;
            track->flags &= ~4;
        }
    } else if (track->flags & 8) {
        track->blend -= (time * track->blendSpeed) >> 8;
        if (track->blend <= 0) {
            if (track->flags & 0x100) {
                track->flags = (track->flags & ~8) | 0x10;
            } else {
                func_8002FE68(anim, n);
            }
        }
    }
    return step;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8003039C);
#else
void func_8003039C(AnimState* anim, s32 n) {
    AnimTrack* track = &anim->tracks[n];
    func_8008470C(track->state, 0, sizeof(track->state));
    track->marks &= ~(MARK_ENDED | MARK_PASSED);
    track->time = 0;
    track->last = 0;
    track->flags = TRACK_PLAYS | TRACK_SHOWS;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_80030400);
#else
AnimState* func_8002FC50(Skeleton* s);
#define SKEL_HAS_BONES(S) (((u8*)&(S)->model)[3])
Skeleton* func_80030400(Body* body) {
    Skeleton* s = func_80011CB4(sizeof(Skeleton));
    if (s == NULL) {
        return NULL;
    }
    s->anim = func_8002FC50(s);
    if (s->anim == NULL) {
        func_80011DC4(s);
        return NULL;
    }
    SKEL_HAS_BONES(s) = 0;
    s->body = body;
    s->scale = 0x1000;
    return s;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_80030474);
#else
s32 func_80030474(Skeleton* s, Model* model) {
    SKEL_HAS_BONES(s) = 1;
    s->model = (s->model & 0xFF000000) | ((u32)model & 0xFFFFFF);
    s->bones = func_80011CFC(model->boneCount * sizeof(Matrix));
    s->unkC = func_80011CB4(model->boneCount * 8);
    if (s->bones == NULL || s->unkC == NULL) {
        return 0;
    }
    s->flags = 0;
    s->hidden = 0;
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_80030514);
#else
void func_8002FA44(Matrix* m);
void func_8002FB08(Matrix* to, Matrix* m);
extern Matrix D_800B3F44; /* the camera's, for the models */
void func_80030514(Matrix* m) {
    func_8002FB08(&D_800B3F44, m);
    func_8002FA44(&D_800B3F44);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_8003054C);
#else
void func_80030580(Skeleton* s);
void func_8003054C(Skeleton* s) {
    if (s != NULL) {
        func_80030580(s);
        func_80011DC4(s);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_80030580);
#else
void func_80030580(Skeleton* s) {
    if (SKEL_HAS_BONES(s) == 1) {
        if (s->bones != NULL) {
            func_80011DC4(s->bones);
        }
        if (s->unkC != NULL) {
            func_80011DC4(s->unkC);
        }
    }
    if (s->anim != NULL) {
        func_80011DC4(s->anim);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/anim", func_800305F8);
#else
extern s32 D_8007788C, D_80077890;
extern s32 D_800B7788; /* vertical blanks since the last frame, */
extern s32 D_80077914; /* and if that is not to be counted */
/* the time a frame stands for */
void func_800305F8(void) {
    s32 blanks;
    if (D_8007788C == 0 && D_80077890 == 0) {
        blanks = D_80077914;
    } else {
        blanks = D_800B7788;
    }
    D_800B7780 = (blanks << 12) / 60;
    D_8009A9A0->time += D_800B7780;
}
#endif
