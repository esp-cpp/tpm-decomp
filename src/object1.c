#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "gte.h"
#include "shot.h"
#include "draw.h"
#include "task.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80024D1C);
#else
/* effects.c: a place where particles come from (0: there are too many), its end; */
struct ParticleKind;
#define PLACE_STAYS 2 /* until func_8002135C */
SVec* func_80021188(SVec* at, SVec* v, struct ParticleKind* kind, s32 how);
s32 func_8002135C(void* source);
/* sparks; an explosion; */
void func_8001FD00(s32 lists, SVec* at, s32 gravity, s32 narrow, s32 aging, s32 blend, s32 streak, u32 color,
                   u32 streakColor, s32 drag);
void func_800201C4(SVec* at, s32 size, s32 speed, s32 delay, s32 kind);
/* lightning all over somebody, and from one to another; what shines around a line; */
void func_800213E8(Body* b, u32 color, s32 life, s32 every, s32 value);
s32 func_800217C4(Body* from, Body* to, u32 color, u32 colorEnd, u32 color2, u32 colorEnd2, s32 life);
void func_80022704(SVec* from, SVec* to, s32 size, u32 color);
/* a picture that flies: its number (-1: there are too many), and its place */
s32 func_800230B0(s32 kind, SVec* at, u32 to, u32 from, s32 size, s32 sizeEnd, s32 angle, s32 angleEnd, SVec* v,
                  SVec* a, void* step);
SVec* func_80023070(s32 i);
/* body.c: a new body (with a skeleton?), its end; all that are so near are told that it touches them */
Body* func_80029F10(s32 skeleton);
void func_8002ADF0(Body* b);
void func_8002B950(Body* by, s32 radius);
void func_80059AD4(Matrix* m, SVec* angles, SVec* t);
void func_80058E78(SVec* to, SVec* v, Matrix* m); /* turned */
s32 func_8004C150(void); /* how strong the player's push is */
void func_80028238(s32 color, SVec* at);
extern Process* D_800B6AF0; /* what moves them */
extern s32 D_800BBCC0;      /* whose turn it is of these places: */
extern SVec D_80079EDC[6];
/* a sound at `at`, heard so far away */
#define SOUND_AT(SOUND, AT, RANGE) (func_8002E49C(3, RANGE), func_8002E4F0(0, SOUND, NULL, &(AT)->x, 0x822))
Shot* func_80024D1C(s32 kind, SVec* at, s32 up, s32 around, s32 side) {
    ShotKind* k;
    Body* b;
    Shot* s;
    SVec angles, offset, flash;
    s32 sound;
    if (at == NULL) {
        return NULL;
    }
    switch (kind) {
    case 0:
    case 1:
    case SHOT_DEST:
    case 5:
    case SHOT_SMALL:
    case SHOT_MISSILE:
    case SHOT_TANK:
    case SHOT_THERMAL:
    case SHOT_FORCE:
    case SHOT_BALL:
    case 13:
    case 14:
    case SHOT_THIN_LIGHTNING:
    case SHOT_STAKE:
    case SHOT_EVIL_FORCE:
    case SHOT_SPIN:
    case 22:
    case SHOT_MISSILE_2:
    case 24:
    case 25:
    case SHOT_SMALL_2:
    case SHOT_RING:
    case SHOT_SPHERE:
    case 32:
    case SHOT_FLARE:
    case SHOT_EXPLOSION:
    case SHOT_EXPLOSION_SMALL:
    case SHOT_EXPLOSION_MIDDLE:
    case SHOT_EXPLOSION_LARGE:
        break;
    default:
        kind = 0;
        break;
    }
    if (D_80079354[kind].flags & SHOT_UP) {
        up += 96;
    }
    if (kind == SHOT_MISSILE && side == 1) {
        kind = SHOT_MISSILE_2;
    }
    if (kind == SHOT_EXPLOSION || (kind >= SHOT_EXPLOSION_SMALL && kind <= SHOT_EXPLOSION_LARGE)) {
        b = func_80029F10(0);
        if (b != NULL) {
            b->lastX = b->x;
            b->lastY = b->y;
            b->lastZ = b->z;
            b->x = at->x;
            b->y = at->y;
            b->z = at->z;
            b->weapon = 53;
            func_8002B950(b, up);
            func_8002ADF0(b);
            func_80028238(3, at);
        }
        sound = D_80079354[kind].sound;
        switch (kind) {
        case SHOT_EXPLOSION_SMALL:
            func_800201C4(at, 128, 2800, 0, rand() & 1);
            break;
        case SHOT_EXPLOSION_MIDDLE:
            func_800201C4(at, 192, 3200, 0, rand() & 1);
            break;
        case SHOT_EXPLOSION_LARGE:
            func_800201C4(at, 244, 4200, 0, rand() & 1);
            break;
        default:
            sound = -1;
            break;
        }
        if (sound >= 0) {
            SOUND_AT(sound, at, 0xC00);
        }
        return NULL;
    }
    k = &D_80079354[kind];
    s = func_800247D0(kind);
    if (s == NULL) {
        return NULL;
    }
    s->body = func_80029F10(0);
    if (s->body == NULL) {
        D_800B6DDC = s->next;
        func_80011DC4(s);
        return NULL;
    }
    func_8008470C(s->body, 0, sizeof(Body));
    s->body->what = k->what;
    s->body->weapon = k->how;
    s->body->radius = k->radius;
    s->body->height = k->radius;
    s->body->side = side;
    s->body->process = D_800B6AF0;
    s->body->actor = (Actor*)s;
    s->body->flags |= 1;
    s->body->kind = BODY_BALL;
    s->body->angles.y = around;
    s->kind = kind;
    s->flags = k->flags;
    s->lives = k->lives;
    s->what = k->what;
    angles.x = up;
    angles.y = around;
    angles.z = 0;
    func_80059AD4(&s->matrix, &angles, at);
    s->speed.x = s->matrix.m[1][0] * k->speed >> 12;
    s->speed.y = s->matrix.m[1][1] * k->speed >> 12;
    s->speed.z = s->matrix.m[1][2] * k->speed >> 12;
    if ((s->flags & SHOT_IN_TURN) && side == 1) {
        func_80058E78(&offset, &D_80079EDC[D_800BBCC0], &s->matrix);
        if (++D_800BBCC0 >= 6) {
            D_800BBCC0 = 0;
        }
    } else {
        offset.x = offset.y = offset.z = 0;
    }
    if (kind == SHOT_MISSILE || kind == SHOT_MISSILE_2) { /* in front of who fires it */
        SVec front = {0, 128, 0, 0};
        SVec turned;
        func_80058E78(&turned, &front, &s->matrix);
        offset.x += turned.x;
        offset.y += turned.y;
        offset.z += turned.z;
    }
    s->at.x = at->x + offset.x;
    s->at.y = at->y + offset.y;
    s->at.z = at->z + offset.z;
    flash.x = s->at.x;
    flash.y = s->at.y;
    flash.z = s->at.z;
    s->from.x = s->at.x;
    s->from.y = s->at.y;
    s->from.z = s->at.z;
    s->body->x = s->at.x;
    s->body->y = s->at.y;
    s->body->z = s->at.z;
    s->body->lastX = s->at.x;
    s->body->lastY = s->at.y;
    s->body->lastZ = s->at.z;
    s->time = 0;
    s->age = 0;
    s->bounces = 0;
    if (s->flags & SHOT_LIGHT) {
        func_80028238(0, &s->at);
    }
    if (s->flags & SHOT_FLASH) {
        func_80024D1C(SHOT_FLARE, &flash, up, around, 0);
    }
    s->unk51 = 255;
    if (kind == SHOT_FORCE) {
        sound = func_8004C150() > 0x800 ? 0x8118 : 0x8119;
    } else {
        sound = k->sound;
        if (sound >= 0 && (s->flags & SHOT_OTHER_SOUND)) {
            sound++;
        }
    }
    if (sound >= 0) {
        SOUND_AT(sound, &s->at, 0x1000);
    }
    if (D_80079354[s->kind].act != NULL) {
        D_80079354[s->kind].act(s, ACT_START);
    }
    return s;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_800253D4);
#else
/* twice the area of a triangle on the screen; less than 0: it is seen from its front (NormalClip) */
s32 func_800253D4(u32 xy0, u32 xy1, u32 xy2) {
    GTE_SET(GTE_SXY0, xy0);
    GTE_SET(GTE_SXY1, xy1);
    GTE_SET(GTE_SXY2, xy2);
    GTE_NCLIP();
    return GTE_GET(GTE_MAC0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_800253F8);
#else
/* A thing of colored triangles. */
typedef struct {
    /* 0x00 */ s8 (*points)[4]; /* x, y, z */
    /* 0x04 */ s32 pointCount;
    /* 0x08 */ u32* colors; /* the points' */
    /* 0x0C */ s32* faces;  /* three points' numbers in 8 bits each; less than 0: to be seen from both sides */
    /* 0x10 */ s32 faceCount;
} SmallModel; /* size = 0x14 */
SIZE(SmallModel, 0x14);
/* points of something at m, to the screen (three at a time); how far away the last three are */
s32 func_800844BC(void* to, SVec* points, s32 n, Matrix* m);
/* the next packet, linked to what comes after it; */
#define PACKET(P, WORDS) ((P) = (u32*)D_80088A08, D_80088A08 += 4 + (WORDS) * 4, (P)[0] = TAG(WORDS, D_80088A08))
/* what it draws is added to what is there; */
#define PACKET_ADDS(P) (PACKET(P, 1), (P)[1] = 0xE1000220)
#define PACKET_LINE(P, COLOR, XY0, XY1) (PACKET(P, 3), (P)[1] = (COLOR), (P)[2] = (XY0), (P)[3] = (XY1))
#define PACKET_LINE_2(P, COLOR0, XY0, COLOR1, XY1) \
    (PACKET(P, 4), (P)[1] = (COLOR0), (P)[2] = (XY0), (P)[3] = (COLOR1), (P)[4] = (XY1))
/* and all from FIRST to the last, P, go into the list */
#define INTO_LIST(FIRST, P, WORDS, DEPTH) \
    ((P)[0] = D_80088A14[DEPTH] | (WORDS) << 24, D_80088A14[DEPTH] = TAG(0, FIRST))
#define IN_LIST(DEPTH) ((DEPTH) < 0 ? 0 : (DEPTH) < 1038 ? (DEPTH) : 1037)
/* A point's color. D_8007A044 has 15 points and 14 colors: the last one's is the word behind the table, the address of
 * the points. That is a color, too (0x079F80), and here it is the same one. */
static inline u32 pointColor(u32 color) {
#ifdef TPM_PORT
    if (color - (u32)g_ram < 0x200000) {
        color = color - (u32)g_ram + 0x80000000;
    }
#endif
    return color;
}
/* its matrix is there where it is */
#define TO_PLACE(S) \
    ((S)->matrix.t[0] = (S)->at.x, (S)->matrix.t[1] = (S)->at.y, (S)->matrix.t[2] = (S)->at.z)
void func_800253F8(SmallModel* model, Shot* s) {
    SVec* const points = SCRATCH(0);
    u32* const xy = SCRATCH(0);
    u32* first = (u32*)D_80088A08;
    u32* p = NULL;
    s32 i, depth;
    if ((u32)(D_80088A2C - D_80088A08) <= (u32)(model->faceCount * 28)) {
        return;
    }
    depth = func_800848A4(&s->at) - 8;
    if (depth <= 0 || depth >= 1038) {
        return;
    }
    depth -= 8;
    if (depth < 0) {
        depth = 0;
    }
    for (i = 0; i < model->pointCount; i++) {
        points[i].x = model->points[i][0];
        points[i].y = model->points[i][1];
        points[i].z = model->points[i][2];
    }
    TO_PLACE(s);
    func_800844BC(xy, points, model->pointCount, &s->matrix);
    for (i = 0; i < model->faceCount; i++) {
        s32 face = model->faces[i];
        s32 a = face & 0xFF;
        s32 b = face >> 8 & 0xFF;
        s32 c = face >> 16 & 0xFF;
        if (face < 0 || func_800253D4(xy[a], xy[b], xy[c]) < 0) {
            PACKET(p, 6);
            p[1] = pointColor(model->colors[a]) | 0x30000000;
            p[2] = xy[a];
            p[3] = pointColor(model->colors[b]);
            p[4] = xy[b];
            p[5] = pointColor(model->colors[c]);
            p[6] = xy[c];
        }
    }
    if (p != NULL) {
        INTO_LIST(first, p, 6, depth);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_800256A4);
#else
extern SmallModel D_80079F6C;
/* SHOT_STAKE */
s32 func_800256A4(Shot* s, s32 what) {
    switch (what) {
    case ACT_START:
        break;
    case ACT_FRAME:
        func_800253F8(&D_80079F6C, s);
        break;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_800256DC);
#else
void* func_8005DA94(void* packets, PacketList* list, SVec* from, SVec* to, u32 color, u32 color2); /* lightning */
void* func_8005DEE4(void* packets, PacketList* list, SVec* from, SVec* to, u32 color);             /* a thin one */
s32 func_8006031C(s32 x, s32 y, s32 z, void* to); /* the same direction, 4096 long; how long it was */
Body* func_80042E0C(void);                    /* the player's body */
#define PACKETS_INTO_LIST(LIST, DEPTH) \
    (*(u32*)ADDR24((LIST).last) |= D_80088A14[DEPTH], D_80088A14[DEPTH] = TAG(0, (LIST).first))
/* 24: lightning that goes after the player */
s32 func_800256DC(Shot* s, s32 what) {
    if (what == ACT_FRAME) {
        Body* player = func_80042E0C();
        PacketList list;
        if (player != NULL) {
            SVec d;
            d.x = player->x - s->from.x;
            d.y = player->y - s->from.y;
            d.z = player->z + player->height - 8 - s->from.z;
            func_8006031C(d.x, d.y, d.z, &s->speed);
        }
        func_80084368();
        D_80088A08 = func_8005DA94(D_80088A08, &list, &s->from, &s->at, 0x1F2F7F, 0x081030);
        func_80022704(&s->at, &s->from, 24, 0x101040);
        if (list.first != NULL) {
            s32 depth = func_800848A4(&s->at) - 32;
            depth = IN_LIST(depth);
            PACKETS_INTO_LIST(list, depth);
        }
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_8002585C);
#else
#define PICTURE_BALL 13 /* (4 frames) */
#define PICTURE_THERMAL 14
#define PICTURE_GRENADE 15
void func_80084B80(u32 xy, u32 zSize, u32 picture, u32 color); /* one: a Billboard's words */
/* how a shot looks that is only a picture, turning while it flies */
#define DRAW_PICTURE(S, SIZE, FRAME) \
    (func_80084368(), func_80084B80(*(u32*)&(S)->at.x, (u16)(S)->at.z | (SIZE) << 16, \
                                    (FRAME) << 12 | ((S)->age >> 1 & 0xFFF), 0x7F7F7F))
extern SVec D_800B6B7C; /* where what it has hit is turned to */
#define IS_FLOOR (D_800B6B7C.z >= 0xC00)
/* what bounces is slower then */
#define SLOWER(S) \
    ((S)->speed.x = (S)->speed.x * 925 >> 10, (S)->speed.y = (S)->speed.y * 925 >> 10, \
     (S)->speed.z = (S)->speed.z * 925 >> 10)
extern struct ParticleKind D_80078A64, D_80078ABC, D_80078B14;
extern SVec D_80079288;
/* 5: a grenade: it bounces from walls, and goes off where it falls on a floor, or on somebody */
s32 func_8002585C(Shot* s, s32 what) {
    SVec* const v = SCRATCH(0);
    s32 i;
    switch (what) {
    case ACT_BOUNCE:
        if (!IS_FLOOR && s->bounces < 8) {
            SLOWER(s);
            return 1;
        }
        /* fall through */
    case ACT_HIT:
        for (i = 0; i < 12; i++) {
            s32 size = (rand() & 31) + 32;
            s32 angle = rand() & 0x1FF;
            s32 n;
            v->x = (rand() - 0x4000) >> 5;
            v->y = (rand() - 0x4000) >> 5;
            v->z = (rand() >> 7) + 422;
            n = func_800230B0(9, &s->at, 0x7F7F7F, 0x7F7F7F, size, 8, angle, angle + 2048, v, &D_80079288, NULL);
            if (n != -1 && (i & 1)) {
                func_80021188(func_80023070(n), NULL, &D_80078B14, 0);
            }
        }
        func_8001FD00(4, &s->at, 128, 1, 256, 1, 1, 0xFFFFFF, 0x007FFF, 2048);
        return 0;
    case ACT_FRAME:
        DRAW_PICTURE(s, 0x4000, D_80078FEC[PICTURE_GRENADE].first);
        return 0;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80025AF8);
#else
/* SHOT_SPIN: it is here, one of eight places of its trail */
void func_80025AF8(Shot* s, s32 i) {
    s->own.trail.at[i].x = s->at.x;
    s->own.trail.at[i].y = s->at.y;
    s->own.trail.at[i].z = s->at.z;
    s->own.trail.at[i].pad = s->age;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80025B2C);
#else
extern Matrix D_8007A110; /* (nothing is turned or moved) */
#define MOVES(S) (*(s32*)&(S)->speed.x != 0 || (S)->speed.z != 0) /* (x and y) */
/* SHOT_SPIN: it bounces eight times, and has a trail from place to place, darker the older it is */
s32 func_80025B2C(Shot* s, s32 what) {
    SVec* const points = SCRATCH(0);
    u32* const xy = SCRATCH(0);
    u32* const colors = SCRATCH(0x320);
    s32 count, lines, i, k;
    switch (what) {
    case ACT_HIT:
        s->speed.x = s->speed.y = s->speed.z = 0;
        s->body->what = 0;
        s->body->side = 0;
        return 1;
    case ACT_BOUNCE:
        if (s->bounces < 8) {
            s32 angle;
            count = s->own.trail.count;
            angle = (rand() & 3) << 7;
            func_80025AF8(s, count & 7);
            s->own.trail.timer = 256;
            s->own.trail.count = count + 1;
            /* (after the eighth place that is behind the end of the trail, somewhere in the heap) */
            func_800230B0(6, &s->own.trail.at[count], 0, 0x7F7F7F, 32, 4, angle, angle + 2048, NULL, NULL, NULL);
            return 1;
        }
        s->speed.x = s->speed.y = s->speed.z = 0;
        return 1;
    case ACT_START:
        s->own.trail.count = 1;
        s->own.trail.timer = 256;
        func_80025AF8(s, 0);
        return 0;
    case ACT_FRAME:
        count = s->own.trail.count;
        lines = count < 8 ? count : 7;
        k = (count - lines) & 7;
        if ((u32)(D_80088A2C - D_80088A08) <= (u32)(lines * 108)) {
            return 0;
        }
        if (MOVES(s)) {
            func_80025AF8(s, count & 7);
        }
        for (i = 0; i <= lines; i++) {
            SVec* at = &s->own.trail.at[k];
            s32 fade = (s->age - at->pad) >> 2;
            if (fade < 0) {
                fade = 0;
            } else if (fade > 255) {
                fade = 255;
            }
            points[i].x = at->x;
            points[i].y = at->y;
            points[i].z = at->z;
            k = (k + 1) & 7;
            func_8005D970(0, 0x3FAF00, fade);
            colors[i] = func_8005DA3C();
        }
        func_800844BC(xy, points, lines + 1, &D_8007A110);
        for (i = 0; i < lines; i++) {
            if (colors[i] != 0 || colors[i + 1] != 0) {
                u32* first;
                u32* p;
                PACKET_ADDS(first);
                PACKET_LINE_2(p, colors[i] | 0x52000000, xy[i], colors[i + 1], xy[i + 1]);
                PACKET_LINE_2(p, colors[i] | 0x52000000, xy[i] + 1, colors[i + 1], xy[i + 1] + 1);
                PACKET_LINE_2(p, colors[i] | 0x52000000, xy[i] - 1, colors[i + 1], xy[i + 1] - 1);
                /* above and below without the blue */
                PACKET_LINE_2(p, (colors[i] | 0x52000000) & 0xFF00FFFF, xy[i] + 0x10000, colors[i + 1] & 0xFFFF,
                              xy[i + 1] + 0x10000);
                PACKET_LINE_2(p, (colors[i] | 0x52000000) & 0xFF00FFFF, xy[i] - 0x10000, colors[i + 1] & 0xFFFF,
                              xy[i + 1] - 0x10000);
                INTO_LIST(first, p, 4, 0);
            }
        }
        if (s->own.trail.timer < 0 && MOVES(s)) {
            s->own.trail.timer = 256;
            s->own.trail.count = count + 1;
        }
        s->own.trail.timer -= D_800B6B94;
        return 0;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80026074);
#else
typedef struct BodyNode {
    struct BodyNode* next;
    Body body;
} BodyNode;
typedef struct {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ BodyNode* first;
} BodyList;
extern BodyList* D_8007A094;             /* all bodies */
s32 func_800847F8(void* a, void* b);     /* how far they are from each other, squared, / 4096 */
/* SHOT_BALL: where it hits, lightning goes to all that are near */
s32 func_80026074(Shot* s, s32 what) {
    BodyNode* n;
    s32 side, sound;
    s32 hits = 0;
    switch (what) {
    case ACT_BOUNCE:
        if (!IS_FLOOR && s->bounces < 8) {
            return 1;
        }
        /* fall through */
    case ACT_HIT:
        func_8001FD00(6, &s->at, 32, 1, 192, 1, 1, 0x7F7F7F, 0x3F3F3F, 2048);
        s->speed.x = s->speed.y = s->speed.z = 0;
        side = s->body->side;
        for (n = D_8007A094->first; n != NULL; n = n->next) {
            Body* b = &n->body;
            if (b->what != 16 && b->what != side && b->what != 0 && b->skeleton != NULL && b->what < 4 &&
                b->what > 0 && func_800847F8(&b->x, &s->at) <= 64) {
                func_80028238(6, (SVec*)&s->body->x);
                func_800213E8(b, 0x6F2F1F, 0x5000, 0x800, 42);
                func_800217C4(s->body, b, 0xFF7F3F, 0, 0x7F3F1F, 0, 0xC00);
                hits = 1;
            }
        }
        /* it stays there for a while, and does no more */
        s->body->what = 0;
        s->speed.x = s->speed.y = s->speed.z = 0;
        s->time = 0;
        s->age = 0;
        s->from.x = s->at.x;
        s->from.y = s->at.y;
        s->from.z = s->at.z;
        if (hits) {
            s->lives = 2867;
            sound = 0x8112;
        } else {
            s->lives = 204;
            sound = 0x811B;
        }
        func_8002E49C(3, 0x1400);
        func_8002E49C(0, 255);
        func_8002E4F0(0, sound, NULL, &s->at.x, 0x1826);
        s->flags = (s->flags & ~(SHOT_FALLS | SHOT_BOUNCES)) | SHOT_NO_WALLS;
        return 1;
    case ACT_FRAME:
        DRAW_PICTURE(s, 0x3A98, D_80078FEC[PICTURE_BALL].first + (s->age >> 3 & 3));
        return 0;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80026358);
#else
/* SHOT_THERMAL: it bounces from walls, and goes off where it falls on a floor */
s32 func_80026358(Shot* s, s32 what) {
    switch (what) {
    case ACT_BOUNCE:
        if (IS_FLOOR || s->bounces >= 8) {
            return 0;
        }
        SLOWER(s);
        return 1;
    case ACT_FRAME:
        DRAW_PICTURE(s, 0x3E80, D_80078FEC[PICTURE_THERMAL].first);
        return 0;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80026498);
#else
/* lightning, from where it was fired to where it is */
s32 func_80026498(Shot* s, s32 what) {
    if (what == ACT_FRAME) {
        PacketList list;
        s32 depth = func_800848A4(&s->at) - 32;
        depth = IN_LIST(depth);
        func_80084368();
        if (s->kind == SHOT_THIN_LIGHTNING) {
            D_80088A08 = func_8005DEE4(D_80088A08, &list, &s->from, &s->at, 0xFF7F00);
        } else {
            D_80088A08 = func_8005DA94(D_80088A08, &list, &s->at, &s->from, 0xCF6F28, 0x2F180A);
        }
        func_80022704(&s->at, &s->from, 24, 0x2F0F1F);
        if (list.first != NULL) {
            PACKETS_INTO_LIST(list, depth);
        }
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_800265E0);
#else
extern SmallModel D_8007A044;
/* missiles: after a while they get faster, and smoke */
s32 func_800265E0(Shot* s, s32 what) {
    SVec* smoke;
    switch (what) {
    case ACT_TIME:
        s->own.smoke = func_80021188(&s->at, NULL, s->kind == SHOT_TANK ? &D_80078ABC : &D_80078A64, PLACE_STAYS);
        s->flags &= ~SHOT_ACTS;
        s->time = 0;
        s->from.x = s->at.x;
        s->from.y = s->at.y;
        s->from.z = s->at.z;
        break;
    case ACT_END:
        if (s->own.smoke != NULL) {
            func_8002135C(s->own.smoke);
        }
        break;
    case ACT_FRAME:
        smoke = OR_RAM(s->own.smoke); /* (none before ACT_TIME) */
        smoke->x = s->at.x;
        smoke->y = s->at.y;
        smoke->z = s->at.z;
        func_800253F8(&D_8007A044, s);
        break;
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_800266F0);
#else
void func_800843B8(void* points, void* to, s32 scale, s32 n); /* (4096: as they are) */
#define GREY(B) ((B) | (B) << 8 | (B) << 16)
/* a corner so far from the middle */
#define CORNER(X, Y) (((Y) + center[1]) << 16 | (((X) + center[0]) & 0xFFFF))
/* SHOT_SPHERE: an explosion: a dome of light that gets bright, and dark again (its lower half is as flat as the camera
 * sees the ground) */
s32 func_800266F0(Shot* s, s32 what) {
    if (what == ACT_START) {
        func_8001FD00(32, &s->at, 0, 3, 128, 1, 1, 0xFFFFFF, 0xFF7F00, 2350);
    } else if (what == ACT_FRAME) {
        s16* const center = SCRATCH(0);
        SVec points[3];
        Body* player;
        s32 bright, half, size, flat, z, time, x, y, i;
        u32* first;
        u32* p;
        func_8008470C(points, 0, sizeof(points));
        player = func_80042E0C();
        if ((u32)(D_80088A2C - D_80088A08) < 2057) {
            return 0;
        }
        bright = s->time;
        if (bright >= 0x1C00) {
            bright = (0x1FFF - bright) >> 2;
        } else if (bright >= 0x400) {
            bright = 255;
        } else {
            bright >>= 2;
        }
        half = bright >> 1;
        bright = GREY(bright);
        half = GREY(half);
        s->matrix.t[0] = s->at.x;
        s->matrix.t[1] = s->at.y;
        if (player != NULL) {
            s->matrix.t[2] = s->at.z < player->z ? s->at.z : player->z;
        } else {
            s->matrix.t[2] = s->at.z;
        }
        z = func_800844BC(SCRATCH(0), points, 3, &s->matrix);
        if (z < 17) {
            return 0;
        }
        time = s->time >> 2;
        if (time == 0) {
            time = 1;
        }
        size = ((0x7FFF - 0x400000 / time) * 16 + 256) / z;
        if (size < 512) {
            size = 512;
        }
        flat = size * (4096 - D_8007A08C->unk1C[0]) >> 10;
        PACKET_ADDS(first);
        x = func_80084ADC(0xF80) * size >> 16;
        y = func_80084AD8(0xF80) * flat >> 16;
        for (i = 0; i < 32; i++) {
            s32 height = i >= 8 && i < 24 ? size : flat;
            s32 x1 = func_80084ADC(i * 128) * size >> 16;
            s32 y1 = func_80084AD8(i * 128) * height >> 16;
            PACKET(p, 6); /* the inner half, */
            p[1] = bright | 0x32000000;
            p[2] = *(u32*)center;
            p[3] = half;
            p[4] = CORNER(x >> 1, y >> 1);
            p[5] = half;
            p[6] = CORNER(x1 >> 1, y1 >> 1);
            PACKET(p, 8); /* and the outer one */
            p[1] = half | 0x3A000000;
            p[2] = CORNER(x >> 1, y >> 1);
            p[3] = 0;
            p[4] = CORNER(x, y);
            p[5] = half;
            p[6] = CORNER(x1 >> 1, y1 >> 1);
            p[7] = 0;
            p[8] = CORNER(x1, y1);
            x = x1;
            y = y1;
        }
        INTO_LIST(first, p, 8, 0);
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80026B38);
#else
/* SHOT_RING: an explosion: a ring that grows, and gets darker; it is over everything */
s32 func_80026B38(Shot* s, s32 what) {
    if (what == ACT_FRAME) {
        SVec* const points = SCRATCH(0); /* 32 outside, 32 inside */
        u32* const xy = SCRATCH(0x200);
        u32* ot = D_80088A14;
        s32 i, bright, color;
        if ((u32)(D_80088A2C - D_80088A08) < 1281) {
            return 0;
        }
        for (i = 0; i < 32; i++) {
            s32 x = func_80084ADC(i * 128);
            s32 y = func_80084AD8(i * 128);
            points[i].x = x >> 4;
            points[i].y = y >> 4;
            points[i].z = 0;
            points[i + 32].x = (x - (x >> 2)) >> 4;
            points[i + 32].y = (y - (y >> 2)) >> 4;
            points[i + 32].z = 0;
        }
        func_800843B8(points, points, s->time * 8 + 512, 64);
        func_800844BC(xy, points, 64, &s->matrix);
        bright = (4000 - s->time) >> 6;
        if (bright <= 0) {
            return 0;
        }
        if (bright > 255) {
            bright = 255;
        }
        color = bright << 8 | bright << 16 | (bright + (bright >> 1)) >> 1;
        for (i = 0; i < 32; i++) {
            u32* p = (u32*)D_80088A08;
            s32 next = (i + 1) & 31;
            D_80088A08 += 40;
            p[0] = 9 << 24;
            p[1] = 0xE1000220;
            p[2] = color | 0x3A000000;
            p[3] = xy[i];
            p[4] = color;
            p[5] = xy[next];
            p[6] = 0;
            p[7] = xy[(i + 32) & 63];
            p[8] = 0;
            p[9] = xy[next + 32];
            AddPrim(ot, p);
        }
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80026D84);
#else
/* the flash where a shot is fired: seven lines from one place */
s32 func_80026D84(Shot* s, s32 what) {
    if (what == ACT_FRAME) {
        u32* const xy = SCRATCH(0);
        SVec points[9] = {{0, 64, 0, 0},    {20, 84, 20, 0},   {10, 84, 20, 0}, {-20, 84, 20, 0}, {-10, 84, 20, 0},
                          {20, 84, -13, 0}, {-20, 84, -13, 0}, {0, 84, 0, 0},   {0, 0, 0, 0}};
        s32 depth = func_800848A4(&s->at);
        s32 i;
        u32* first;
        u32* p;
        depth = IN_LIST(depth);
        TO_PLACE(s);
        func_800844BC(xy, points, 9, &s->matrix);
        if ((u32)(D_80088A2C - D_80088A08) < 169) {
            return 0;
        }
        PACKET_ADDS(first);
        for (i = 1; i < 8; i++) {
            PACKET_LINE_2(p, 0x52FFF07F, xy[0], 0, xy[i]);
        }
        INTO_LIST(first, p, 4, depth);
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80026F9C);
#else
void func_80026F9C(Shot* s, s32 size) {
    s = OR_RAM(s); /* (0: there was no room for it) */
    s->own.size = size;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80026FA4);
#else
#define WAVE_POINTS 9
#define WAVE_ROWS 4
extern s32 D_8007A07C; /* these are not made yet: */
extern SVec D_800B6B9C[WAVE_ROWS][WAVE_POINTS];
extern u32 D_800B6CBC[2][WAVE_ROWS * WAVE_POINTS]; /* the colors of the player's, and of the others' */
extern s32 D_8007A058[WAVE_POINTS];
void func_8005D9AC(u32* colors, void* to, s32 fade, s32 n); /* on their way to black (4096); three at a time */
/* SHOT_FORCE, SHOT_EVIL_FORCE: a wave, that grows and gets darker */
s32 func_80026FA4(Shot* s, s32 what) {
    u32* const xy = SCRATCH(0);
    u32* const colors = SCRATCH(0x200);
    s32 i, k;
    if (D_8007A07C) {
        for (i = 0; i < WAVE_ROWS; i++) {
            for (k = 0; k < WAVE_POINTS; k++) {
                D_800B6B9C[i][k].x = k * 64 - 256;
                D_800B6B9C[i][k].y = i * 64 - 256 + D_8007A058[k] * 6;
                D_800B6B9C[i][k].z = 0;
                D_800B6B9C[i][k].pad = 0;
            }
        }
        /* dark at the edges, brighter in its second half */
        func_8008470C(D_800B6CBC[0], 0, sizeof(D_800B6CBC[0]));
        for (i = 10; i < 17; i++) {
            D_800B6CBC[0][i] = 0x403020;
        }
        for (i = 20; i < 25; i++) {
            D_800B6CBC[0][i] = 0x706050;
        }
        for (i = 29; i < 34; i++) {
            D_800B6CBC[0][i] = 0;
        }
        D_800B6CBC[0][19] = 0x3F2F4F;
        D_800B6CBC[0][25] = 0x3F2F4F;
        for (i = 10; i < 17; i++) {
            D_800B6CBC[1][i] = 0x102030;
        }
        for (i = 20; i < 25; i++) {
            D_800B6CBC[1][i] = 0x304080;
        }
        for (i = 29; i < 34; i++) {
            D_800B6CBC[1][i] = 0;
        }
        D_800B6CBC[1][19] = 0x1F2F6F;
        D_800B6CBC[1][25] = 0x1F2F6F;
        D_8007A07C = 0;
    }
    if (what == ACT_START) {
        if (s->kind == SHOT_EVIL_FORCE) {
            s->own.size = 0x1000;
        }
    } else if (what == ACT_FRAME) {
        s32 depth = func_800848A4(&s->at) - 32;
        s32 size = s->own.size * (s->age + 128);
        s32 left = 0;
        s32 fade;
        u32* first;
        u32* p;
        depth = IN_LIST(depth);
        if ((u32)(D_80088A2C - D_80088A08) < 873) {
            return 0;
        }
        fade = 4095 - s->own.size / 2;
        func_8005D9AC(D_800B6CBC[s->kind != SHOT_FORCE], colors, fade <= 3700 ? fade : 3700, WAVE_ROWS * WAVE_POINTS);
        s->width = size >> 14;
        s->body->radius = s->width / 2;
        s->body->height = s->width / 2;
        func_800843B8(D_800B6B9C, SCRATCH(0), size >> 10, WAVE_ROWS * WAVE_POINTS);
        TO_PLACE(s);
        func_800844BC(xy, SCRATCH(0), WAVE_ROWS * WAVE_POINTS, &s->matrix);
        PACKET_ADDS(first);
        for (i = 0; i < (WAVE_ROWS - 1) * WAVE_POINTS; i += WAVE_POINTS) {
            for (k = 0; k < WAVE_POINTS - 1; k++) {
                /* (each is cut in two triangles, one like this, the next like that) */
                s32 a = i + k + left;
                s32 b = i + k + 1 - left;
                PACKET(p, 8);
                p[1] = colors[a] | 0x3A000000;
                p[2] = xy[a];
                p[3] = colors[b];
                p[4] = xy[b];
                p[5] = colors[a + WAVE_POINTS];
                p[6] = xy[a + WAVE_POINTS];
                p[7] = colors[b + WAVE_POINTS];
                p[8] = xy[b + WAVE_POINTS];
                left = 1 - left;
            }
            left = 1 - left;
        }
        INTO_LIST(first, p, 8, depth);
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80027480);
#else
/* A bolt: a line from the first point to the second (`color` in the middle), and one from there to the third, that ends
 * dark. func_8005D9AC has put the colors into the scratchpad (the first is not used), func_800844BC the points. */
void func_80027480(Shot* s, s32 depth, u32 color) {
    u32* const xy = SCRATCH(0);
    u32* const colors = SCRATCH(0x320);
    u32* first;
    u32* p;
    PACKET_ADDS(first);
    if (s->kind == SHOT_SMALL || s->kind == SHOT_DEST) {
        PACKET_LINE(p, color | 0x42000000, xy[0], xy[1]);
    } else {
        PACKET_LINE(p, color | 0x42000000, xy[0], xy[1]);
        PACKET_LINE(p, colors[1] | 0x42000000, xy[0] + 1, xy[1] + 1);
        PACKET_LINE(p, colors[1] | 0x42000000, xy[0] - 1, xy[1] - 1);
        PACKET_LINE(p, colors[1] | 0x42000000, xy[0] + 0x10000, xy[1] + 0x10000);
        PACKET_LINE(p, colors[1] | 0x42000000, xy[0] - 0x10000, xy[1] - 0x10000);
    }
    if (s->kind == SHOT_SMALL || s->kind == SHOT_DEST) {
        PACKET_LINE_2(p, colors[2] | 0x52000000, xy[1], 0, xy[2]);
    } else {
        PACKET_LINE_2(p, colors[2] | 0x52000000, xy[1], 0, xy[2]);
        PACKET_LINE_2(p, colors[2] | 0x52000000, xy[1] + 1, 0, xy[2]);
        PACKET_LINE_2(p, colors[2] | 0x52000000, xy[1] - 1, 0, xy[2]);
        PACKET_LINE_2(p, colors[2] | 0x52000000, xy[1] + 0x10000, 0, xy[2]);
        PACKET_LINE_2(p, colors[2] | 0x52000000, xy[1] - 0x10000, 0, xy[2]);
    }
    INTO_LIST(first, p, 4, depth);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_8002788C);
#else
/* a bolt reaches half as far behind the shot as that has flown, but no further than that */
#define BOLT_LENGTH(S, POINT, MOST) \
    (POINT).y = -(S)->time * (D_80079354[(S)->kind].speed >> 8) >> 5; \
    if ((POINT).y < (MOST)) { \
        (POINT).y = (MOST); \
    }
/* smaller in its first moment (16 of 4096 parts of a second) */
#define YOUNG_IS_SMALL(S, POINTS) \
    if ((S)->age * 256 < 4096) { \
        func_800843B8(POINTS, POINTS, (S)->age * 256, 3); \
    }
#define TOO_NEAR(Z) ((u32)(((Z) >> 2) - 16) >= 0xFFF0)
/* 13, 25: two bolts side by side */
s32 func_8002788C(Shot* s, s32 what) {
    if (what == ACT_FRAME) {
        SVec points[3];
        u32 colors[4];
        s32 depth, grey, i, side;
        func_8008470C(points, 0, sizeof(points));
        points[1].y = -70;
        points[2].y = -56;
        depth = func_800848A4(&s->at);
        if ((u32)(D_80088A2C - D_80088A08) < 377 || depth <= 0 || depth >= 1023) {
            return 0;
        }
        grey = (1023 - depth) >> 3;
        grey = GREY(grey);
        colors[0] = 0x7F0000;
        colors[1] = 0xBF2000;
        colors[2] = 0x602000;
        colors[3] = 0x100000;
        depth -= 16;
        if (depth < 0) {
            depth = 0;
        }
        BOLT_LENGTH(s, points[2], -260);
        YOUNG_IS_SMALL(s, points);
        TO_PLACE(s);
        func_8005D9AC(colors, SCRATCH(0x320), depth * 8, 3);
        for (side = 16; side >= -16; side -= 32) {
            for (i = 0; i < 3; i++) {
                points[i].x = side;
            }
            if (TOO_NEAR(func_800844BC(SCRATCH(0), points, 3, &s->matrix))) {
                return 0;
            }
            func_80027480(s, depth, grey);
        }
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80027AC0);
#else
/* a bolt */
s32 func_80027AC0(Shot* s, s32 what) {
    if (what == ACT_FRAME) {
        SVec points[3];
        u32 colors[4];
        s32 depth, grey, longest;
        func_8008470C(points, 0, sizeof(points));
        points[1].y = -70;
        points[2].y = -56;
        depth = func_800848A4(&s->at);
        if ((u32)(D_80088A2C - D_80088A08) < 189 || depth < 8 || depth >= 1023) {
            return 0;
        }
        grey = (1023 - depth) >> 3;
        grey = GREY(grey);
        colors[0] = 0; /* (the original leaves it as it is: func_80027480 does not use it) */
        colors[3] = 0;
        longest = -260;
        switch (s->kind) {
        case 1:
        case SHOT_SMALL_2: /* red, */
            colors[1] = 0x2020FF;
            colors[2] = 0x201030;
            depth -= 16;
            break;
        case SHOT_DEST:
            colors[1] = 0x1FF01F;
            colors[2] = 0x806030;
            depth -= 16;
            break;
        case SHOT_SMALL: /* white, */
            colors[1] = 0xFFFFFF;
            colors[2] = 0xF0B070;
            points[1].y = -64;
            longest = -400;
            depth -= 32;
            break;
        default: /* green */
            colors[1] = 0x1FF01F;
            colors[2] = 0x104008;
            depth -= 16;
            break;
        }
        if (depth < 0) {
            depth = 0;
        }
        BOLT_LENGTH(s, points[2], longest);
        YOUNG_IS_SMALL(s, points);
        TO_PLACE(s);
        if (TOO_NEAR(func_800844BC(SCRATCH(0), points, 3, &s->matrix))) {
            return 0;
        }
        func_8005D9AC(colors, SCRATCH(0x320), depth * 8, 3);
        func_80027480(s, depth, grey);
        if (s->kind == SHOT_SMALL_2) { /* it shines */
            s32 length = s->time + 16;
            SVec end;
            if (length > 256) {
                length = 256;
            }
            func_8006031C(-s->speed.x, -s->speed.y, -s->speed.z, &end);
            end.x = (end.x * length >> 12) + s->at.x;
            end.y = (end.y * length >> 12) + s->at.y;
            end.z = (end.z * length >> 12) + s->at.z;
            func_80084368();
            func_80022704(&s->at, &end, 12, 0x182860);
        }
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80027DE8);
#else
extern s32 D_800B6B74; /* it was the player */
void func_8004EB80(s32 unused, s32 x, s32 y, s32 z, s32 what); /* what is to be seen at a place, */
void func_8004ECE8(s32 unused, SVec* at, s32 what);            /* the same */
/* it is over: it has hit somebody, or (0) the level; what is to be seen and heard */
void func_80027DE8(Shot* s, Body* by) {
    SVec at;
    s32 sound = -1;
    s32 effect;
    if (s->flags & SHOT_NOTHING) {
        return;
    }
    if (s->flags & SHOT_LIGHT_END) {
        func_80028238(3, &s->at);
    }
    at.x = s->at.x;
    at.y = s->at.y;
    at.z = s->at.z;
    if (s->flags & SHOT_SPARKS) {
        func_8004EB80(0, at.x, at.y, at.z, 1);
        if (by != NULL) {
            func_8004ECE8(0, &at, 5);
        }
        return;
    }
    if (s->flags & SHOT_BLAST_BIG) {
        effect = 8;
        sound = 0x8116;
    } else if (s->flags & SHOT_BLAST) {
        effect = 11;
        sound = 0x8117;
    } else {
        effect = s->kind == SHOT_36 ? 5 : 13;
    }
    if (s->kind == SHOT_THERMAL) {
        sound = 0x8115;
    }
    func_8004ECE8(0, &at, effect);
    if (by == NULL && effect == 13) {
        func_8004ECE8(0, &at, 5);
    }
    if (s->flags & SHOT_BLAST_BIG) {
        func_8004ECE8(0, &at, 0);
        if (s->flags & SHOT_BLAST_ROUND) {
            func_80024D1C(SHOT_SPHERE, &at, 0, 0, 0);
            func_80024D1C(SHOT_EXPLOSION, &at, 0x400, 0, 0);
        } else {
            func_80024D1C(SHOT_RING, &at, 0, 0, 0);
            func_80024D1C(SHOT_EXPLOSION, &at, 0x300, 0, 0);
        }
    } else if (s->flags & SHOT_BLAST) {
        func_80024D1C(SHOT_EXPLOSION, &at, 0x200, 0, 0);
    }
    if (by != NULL && !D_800B6B74) {
        func_8004ECE8(0, &at, 0);
        func_8004ECE8(0, &s->at, 12);
    }
    if (sound >= 0) {
        KEPT SVec heard; /* (the channel keeps the address; an explosion may have come back to here, so not `at`) */
        heard = at;
        func_8002E49C(3, 0x1400);
        func_8002E49C(0, 255);
        func_8002E4F0(0, sound, NULL, &heard.x, 0x1826);
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80028050);
#else
extern SVec D_800B6B8C; /* where a shot gets to */
s32 func_80023DE8(SVec* normal, Shot* s, SVec* at); /* it bounces; what ACT_BOUNCE says */
/* it has hit somebody (1: `by`), or the level (2). 0: it goes on, 1: it is over, 2: it stays there */
s32 func_80028050(Shot* s, s32 what, Body* by) {
    switch (what) {
    case 1:
        if ((s->flags & SHOT_SHOCKS) && by->halo < 0 && by->what != 16 && by->what != 0) {
            func_800213E8(by, 0x6F2F1F, 0x5000, 0x800, 42);
        }
        if (D_80079354[s->kind].act != NULL && D_80079354[s->kind].act(s, ACT_HIT) != 0) {
            return 0;
        }
        func_80027DE8(s, by);
        return 1;
    case 2:
        if (s->flags & SHOT_SHOCKS) {
            func_8004EB80(0, s->at.x, s->at.y, s->at.z, 1);
            s->flags |= SHOT_GONE;
            return 2;
        }
        if ((s->flags & SHOT_BOUNCES) && func_80023DE8(&D_800B6B7C, s, &D_800B6B8C) != 0) {
            return 0;
        }
        if (s->flags & SHOT_STAYS) {
            if (D_80079354[s->kind].act != NULL) {
                D_80079354[s->kind].act(s, ACT_BOUNCE);
            }
            return 2;
        }
        func_80027DE8(s, NULL);
        if (s->flags & SHOT_GLOWS) {
            func_80028238(1, &s->at);
        }
        return 1;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80028238);
#else
void func_8002D1D8(SVec* at, u32 color, s32 bright, s32 fades); /* one that fades; 0: it is there in this frame only */
/* a light */
void func_80028238(s32 color, SVec* at) {
    switch (color) {
    case 0:
        func_8002D1D8(at, 0x322A3F, 4096, 500);
        break;
    case 1:
    case 3:
        func_8002D1D8(at, 0x3F1000, 4096, 1500);
        break;
    case 5:
        func_8002D1D8(at, 0x33333F, 4096, 1000);
        break;
    case 2:
        func_8002D1D8(at, 0x103F06, 4096, 1000);
        break;
    case 4:
        func_8002D1D8(at, 0x32190C, 4096, 0);
        break;
    case 6:
        func_8002D1D8(at, 0x100820, 4096, 0);
        break;
    case 7:
        func_8002D1D8(at, 0x2040C0, 4096, 0);
        break;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_80028314);
#else
/* what is in a saved game of each: */
typedef struct {
    /* 0x00 */ s32 what, flags, side;
    /* 0x0C */ SVec from, speed;
    /* 0x1C */ s32 time, age, lives;
    /* 0x28 */ u8 kind, bounces;
} SavedShot;
#define SAVED_SHOT 42       /* (without what the compiler adds) */
#define SAVED_KINDS 27      /* those from here on (flashes, explosions) are not */
#define SAVED_SHOTS 0x100
s32 func_80051DA4(Task* task, s32 size, s32 what); /* a block of the saved game begins, */
s32 func_80051E0C(void* from, s32 size);           /* and this is in it; */
s32 func_80051E84(void* to, s32 size);             /* this comes from there: how much; 0: that was all */
/* the shots into a saved game */
s32 func_80028314(Task* task) {
    SavedShot saved;
    Shot* s;
    s32 size = 1;
    u8 n = 0;
    for (s = D_800B6DDC; s != NULL; s = s->next) {
        if (s->kind < SAVED_KINDS) {
            size += SAVED_SHOT;
            n++;
        }
    }
    func_80051DA4(task, size, SAVED_SHOTS);
    func_80051E0C(&n, 1);
    for (s = D_800B6DDC; s != NULL; s = s->next) {
        if (s->kind < SAVED_KINDS) {
            saved.what = s->what;
            saved.flags = s->flags;
            saved.side = s->body->side;
            saved.from = s->from;
            saved.speed = s->speed;
            saved.time = s->time;
            saved.age = s->age;
            saved.lives = s->lives;
            saved.kind = s->kind;
            saved.bounces = s->bounces;
            func_80051E0C(&saved, SAVED_SHOT);
        }
    }
    return 0;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/object1", func_8002846C);
#else
void func_800849AC(SVec* direction, Matrix* to);
void func_80024108(Shot* s, SVec* v); /* how much faster it gets */
/* and from there; 1: that went wrong */
s32 func_8002846C(s32 what) {
    SavedShot saved;
    u8 n;
    s32 i;
    if (what != SAVED_SHOTS) {
        return 1;
    }
    while (D_800B6DDC != NULL) {
        func_80024850(D_800B6DDC);
    }
    if (func_80051E84(&n, 1) == 0) {
        return 1;
    }
    for (i = 0; i < n; i++) {
        Shot* s;
        ShotKind* k;
        SVec more;
        s32 t, tt;
        if (func_80051E84(&saved, SAVED_SHOT) == 0) {
            return 1;
        }
        s = func_800247D0(saved.kind);
        if (s == NULL) {
            return 1;
        }
        s->what = saved.what;
        s->flags = saved.flags;
        s->from = saved.from;
        s->speed = saved.speed;
        s->time = saved.time;
        s->age = saved.age;
        s->lives = saved.lives;
        s->kind = saved.kind;
        s->bounces = saved.bounces;
        k = &D_80079354[saved.kind];
        s->body = func_80029F10(0);
        if (s->body == NULL) {
            func_80024850(s);
            return 1;
        }
        func_8008470C(s->body, 0, sizeof(Body));
        s->body->what = k->what;
        s->body->weapon = k->how;
        s->body->radius = k->radius;
        s->body->height = k->radius;
        s->body->side = saved.side;
        s->body->process = D_800B6AF0;
        s->body->actor = (Actor*)s;
        s->body->flags |= 1;
        func_800849AC(&s->speed, &s->matrix);
        s->body->kind = BODY_BALL;
        t = s->time;
        tt = t * t >> 12;
        func_80024108(s, &more);
        s->at.x = s->from.x + (s->speed.x * t >> 12) + (more.x * tt >> 13);
        s->at.y = s->from.y + (s->speed.y * t >> 12) + (more.y * tt >> 13);
        s->at.z = s->from.z + (s->speed.z * t >> 12) + (more.z * tt >> 13);
        s->body->lastX = s->body->x;
        s->body->lastY = s->body->y;
        s->body->lastZ = s->body->z;
        s->body->x = s->at.x;
        s->body->y = s->at.y;
        s->body->z = s->at.z;
        if (k->act != NULL && D_80079354[s->kind].act != NULL) {
            D_80079354[s->kind].act(s, ACT_LOADED);
        }
    }
    return 0;
}
#endif
