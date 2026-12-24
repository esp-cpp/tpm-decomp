#include "common.h"
#include "game.h"
#include "draw.h"
#include "gte.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_800838E4);
#else
/* The second piece of the game's own assembly, behind its data: models and pictures that face the camera become packets,
 * points become places on the screen; and what that needs (how far something is, sines), and memset.
 * The original has the GTE do it. Here it is plain arithmetic with the same results (a third to a half of the instructions),
 * and what the original leaves in the GTE's registers is not there: only the matrix of func_80084368 is read by others. */
extern Matrix D_800B7740; /* the camera: its axes are the rows; */
extern Matrix D_800B3F44; /* and the world as it is seen from there (anim.c): z is up, y away from it */
extern u32 D_80099130[][2]; /* textures: the palette and the page, and a window in it (load.c) */
/* What the GTE has as its rotation and its translation: from a place to where that is for who looks through the camera, x to
 * the right, y down, z ahead. (4096: 1. 32 bits do for any point: a turn times any scale that a s16
 * can be stays below; the largest scale is 3.5, BodyKind's.) */
typedef struct {
    s32 xx, xy, xz, x;
    s32 yx, yy, yz, y;
    s32 zx, zy, zz, z;
} View;
#define INLINED static inline __attribute__((always_inline)) /* (it runs for each point; and a View stays in registers) */
static inline s32 limited(s32 v) { /* to 16 bits, as the GTE does it */
    return (s16)v == v ? v : v < 0 ? -0x8000 : 0x7FFF;
}
INLINED s32 along(const s16* axis, s32 x, s32 y, s32 z) {
    return (axis[0] * x + axis[1] * y + axis[2] * z) >> 12;
}
/* of what stands at m */
INLINED void look_at(View* v, const Matrix* m) {
    const Matrix* const camera = &D_800B3F44;
    s32 x = m->m[0][0], y = m->m[0][1], z = m->m[0][2];
    v->xx = limited(along(camera->m[0], x, y, z));
    v->yx = limited(-limited(along(camera->m[2], x, y, z)));
    v->zx = limited(along(camera->m[1], x, y, z));
    x = m->m[1][0], y = m->m[1][1], z = m->m[1][2];
    v->xy = limited(along(camera->m[0], x, y, z));
    v->yy = limited(-limited(along(camera->m[2], x, y, z)));
    v->zy = limited(along(camera->m[1], x, y, z));
    x = m->m[2][0], y = m->m[2][1], z = m->m[2][2];
    v->xz = limited(along(camera->m[0], x, y, z));
    v->yz = limited(-limited(along(camera->m[2], x, y, z)));
    v->zz = limited(along(camera->m[1], x, y, z));
    x = (s16)m->t[0], y = (s16)m->t[1], z = (s16)m->t[2];
    v->x = camera->t[0] + along(camera->m[0], x, y, z);
    v->y = -(camera->t[2] + along(camera->m[2], x, y, z)) << 12 >> 12; /* (20 bits) */
    v->z = camera->t[1] + along(camera->m[1], x, y, z);
}
/* where a point is on the screen (as RTPS has it), and how far away: 0 to 0xFFFF */
INLINED u32 seen(const View* v, s32 x, s32 y, s32 z, s32* far) {
    s32 ahead = v->z + ((v->zx * x + v->zy * y + v->zz * z) >> 12);
    if ((u32)ahead > 0xFFFF) {
        ahead = ahead < 0 ? 0 : 0xFFFF;
    }
    *far = ahead;
    return GTE_SCREEN(v->x + ((v->xx * x + v->xy * y + v->xz * z) >> 12),
                      v->y + ((v->yx * x + v->yy * y + v->yz * z) >> 12), ahead);
}
#define LOW(XY) ((s16)(XY)) /* two numbers in a word */
#define HIGH(XY) ((s32)(XY) >> 16)
/* The original does three points at a time, and at least three. */
#define IN_THREES(N) ((N) > 0 ? (u32)((N) + 2) / 3 * 3 : 3)

/* A model's points, in the scratchpad: a part's come from ModelPart.at on. A face can have some of a part before, too.
 * (The first two places have the color, what is added to the depth, and which part is next.) */
typedef struct {
    s16 x, y;
    u16 far;
    u16 uv; /* what a shiny one mirrors there */
} ScreenPoint;
#define SCREEN_POINTS ((ScreenPoint*)SCRATCH(0))
#define WORDS(P) ((u32*)(P))
#define CORNER(BITS) ((const ScreenPoint*)((u32)points + ((BITS) & 0xFF) * sizeof(ScreenPoint)))
/* a face: a word with these, the points' numbers, and u, v of two points in a word. Less than 0: it has four corners */
#define MODEL_BOTH_SIDES 0x40000000 /* it is seen from behind, too */
#define MODEL_STREAK 0x20000000     /* the edge of a light sword: it leaves something behind (anim.c); a word more, its color */
#define MODEL_MIXED(WHAT) ((WHAT) >> 27 & 2) /* with what is behind it: for the packet's code */
#define MODEL_ADDS 0x08000000                /* it is added to it */
#define MODEL_TEXTURE(WHAT) ((WHAT) >> 16 & 0x3FF)
/* (three points: xy3 is where windowOff has to be, and nothing follows) */
typedef struct {
    u32 tag;
    u32 window;
    u32 color;
    u32 xy0;
    u16 uv0, clut;
    u32 xy1;
    u16 uv1, page;
    u32 xy2;
    u16 uv2, pad2;
    u32 xy3;
    u16 uv3, pad3;
    u32 windowOff;
} FacePacket;
#define WINDOW_OFF 0xE2000000
#define THREE_POINTS 0x24000000
#define FOUR_POINTS 0x2C000000
#define AFTER_THREE(P) ((FacePacket*)&(P)->uv3)
typedef struct {
    u32* face; /* what follows it */
    FacePacket* packet;
} StreakEdge;
extern StreakEdge D_800B75D8[]; /* those of this frame (there is room for four), */
extern StreakEdge* D_800B75F8;  /* and the next one's place */
/* The original takes up to eight: the fifth goes over D_800B75F8, the others over the first Streak. func_8002EFE8 then
 * reads on after the fourth, and can stop with an address error. Here there are never more than four. */
#define EDGES_END (D_800B75D8 + 4)
/* twice the area of a face on the screen: less than 0, it is seen from the front */
static inline s32 area_of(const ScreenPoint* a, const ScreenPoint* b, const ScreenPoint* c) {
    return (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y);
}
/* into the list */
static inline void insert(FacePacket* p, u32 words, u32* ot, s32 depth) {
    depth = depth < 0 ? 0 : depth > 1024 ? 1024 : depth;
    p->tag = ot[depth] | words << 24;
    ot[depth] = TAG(0, p);
}

/* What a shiny part mirrors: the texture is a ball with the world around it, and a point has the place of it that lies in the
 * direction its reflection comes from. from: from the point to the camera. (0x80085040 to 0x800855F4, three times over) */
extern s16 D_80080424[]; /* what makes numbers of a square's size (its top 10 to 12 bits) 4096 long */
INLINED u32 mirrored(s32 fromX, s32 fromY, s32 fromZ, u32 normal) {
    const s32 nx = ((s32)(normal << 10) >> 27) * 256;
    const s32 ny = ((s32)(normal << 5) >> 27) * 256;
    const s32 nz = ((s32)normal >> 27) * 256;
    s32 square = (s16)fromX * (s16)fromX + (s16)fromY * (s16)fromY + (s16)fromZ * (s16)fromZ;
    s32 u, v, half, scale;
    if (square == 0) {
        fromX = 0;
        fromY = 0;
        fromZ = 4096;
    } else {
        if (square < 0) { /* (it is too large) */
            square = (u32)square >> 2;
            fromX >>= 1;
            fromY >>= 1;
            fromZ >>= 1;
            half = 1;
        } else {
            half = GTE_ZEROS(square) >> 1;
        }
        scale = D_80080424[half <= 10 ? (u32)square >> (10 - half) * 2 : square << (half - 10) * 2];
        fromX = part_of(fromX << half >> 4, scale);
        fromY = part_of(fromY << half >> 4, scale);
        fromZ = part_of(fromZ << half >> 4, scale);
    }
    scale = (s16)((nx * fromX + ny * fromY + nz * fromZ) >> 11); /* (twice as long) */
    v = (limited(nx * scale >> 12) - fromX + 4096) >> 5;
    u = (limited(ny * scale >> 12) - fromY + 4096) >> 5;
    v = v < 0 ? 0 : v > 255 ? 255 : v;
    u = u < 0 ? 0 : u > 255 ? 255 : u;
    return v << 8 | u;
}
#define MIRROR_NEARER 256
/* A part that mirrors (0x80084F10): x and y, z and the normal (three times 5 bits) of a point are in two words, a face is one
 * word; it has a color of its own. */
static __attribute__((noinline)) FacePacket* draw_shiny(const ModelPart* part, FacePacket* p, u32* ot, const Matrix* m) {
    ScreenPoint* const points = SCREEN_POINTS;
    const u32* const texture = (u32*)((u8*)D_80099130 + (u16)part->center.pad);
    const u32 clutAndPage = texture[0], window = texture[1];
    const s32 nearer = *(s16*)SCRATCH(4) - MIRROR_NEARER;
    const s32 mean3 = GTE_CGET(GTE_ZSF3), mean4 = GTE_CGET(GTE_ZSF4);
    const u32* at = D_8009A9A0->modelPoints + part->points;
    const u32* face;
    ScreenPoint* to = points + (part->at & 0x7F);
    s32 n = part->pointCount;
    s32 x, y, z, eyeX, eyeY, eyeZ, stale;
    View v;
    look_at(&v, m);
    x = (s16)(D_800B7740.t[0] - m->t[0]);
    y = (s16)(D_800B7740.t[1] - m->t[1]);
    z = (s16)(D_800B7740.t[2] - m->t[2]);
    eyeX = limited(along(m->m[0], x, y, z)); /* where the camera is, for the model */
    eyeY = limited(along(m->m[1], x, y, z));
    eyeZ = limited(along(m->m[2], x, y, z));
    stale = eyeZ; /* (what the original has in $t8 when it takes that for a page; but no shiny part in the levels has faces with
                   * four corners) */
    do {
        s32 k;
        for (k = 0; k < 3; k++) {
            /* A mistake of the original's: the second and the third point mirror as if they were as high as the fourth. */
            const u32 more = at[1];
            const s32 height = LOW(k == 0 ? more : at[7 - 2 * k]);
            x = LOW(at[0]);
            y = HIGH(at[0]);
            WORDS(to)[0] = seen(&v, x, y, LOW(more), &z);
            WORDS(to)[1] = z | mirrored(eyeX - x, eyeY - y, eyeZ - height, more) << 16;
            at += 2;
            to++;
        }
        n -= 3;
    } while (n > 0);
    face = D_8009A9A0->modelFaces + part->firstFace;
    n = part->faces;
    do {
        const u32 corners = *face++;
        const ScreenPoint* const a = CORNER(corners);
        const ScreenPoint* const b = CORNER(corners >> 8);
        const ScreenPoint* const c = CORNER(corners >> 16);
        const s32 area = area_of(a, b, c);
        if ((s32)corners < 0) {
            const ScreenPoint* const d = CORNER(corners >> 24 & 0x7F);
            if (area > 0) {
                continue;
            }
            p->color = FOUR_POINTS | 0x505050;
            p->xy0 = WORDS(a)[0];
            p->xy1 = WORDS(b)[0];
            p->xy2 = WORDS(c)[0];
            p->xy3 = WORDS(d)[0];
            p->uv0 = a->uv;
            p->uv1 = b->uv;
            p->uv2 = c->uv;
            p->uv3 = d->uv;
            p->clut = clutAndPage;
            p->page = stale; /* (another one: it should be the texture's) */
            stale = 0;
            p->window = window;
            p->windowOff = WINDOW_OFF;
            insert(p, 11, ot, ((u32)(mean4 * (a->far + b->far + c->far + d->far)) >> 13) + nearer);
            p++;
        } else {
            stale = area;
            if (area > 0) {
                continue;
            }
            stale = 0;
            p->uv0 = a->uv;
            p->uv1 = b->uv;
            p->uv2 = c->uv;
            p->color = THREE_POINTS | 0x7F7F7F;
            p->xy0 = WORDS(a)[0];
            p->xy1 = WORDS(b)[0];
            p->xy2 = WORDS(c)[0];
            p->clut = clutAndPage;
            p->page = clutAndPage >> 16;
            p->window = window;
            p->xy3 = WINDOW_OFF;
            insert(p, 9, ot, ((u32)(mean3 * (a->far + b->far + c->far)) >> 13) + nearer);
            p = AFTER_THREE(p);
        }
    } while (--n != 0);
    return p;
}

/* A part of a model (and those that go on from it) at m: its faces that are seen, as packets in the list. In the scratchpad are
 * their color (0), what is added to their depth (4) and 0 (8). Where the next packet goes. */
void* func_800838E4(ModelPart* part, void* packets, u32* ot, Matrix* m) {
    ScreenPoint* const points = SCREEN_POINTS;
    ModelPart** const next = SCRATCH(8);
    const u32 color = *(u32*)SCRATCH(0) & 0xFFFFFF;
    const s32 nearer = *(s16*)SCRATCH(4);
    const s32 mean3 = GTE_CGET(GTE_ZSF3), mean4 = GTE_CGET(GTE_ZSF4);
    StreakEdge* edge = D_800B75F8;
    FacePacket* p = packets;
    View v;
    look_at(&v, m);
    do {
        if (part->at < 0) { /* PART_GOES_ON */
            *next = part + 1;
        }
        if (part->center.pad != 0) {
            p = draw_shiny(part, p, ot, m);
        } else {
            const u32* xy = D_8009A9A0->modelPoints + part->points;
            const s16* z = (s16*)(xy + part->pointCount);
            ScreenPoint* to = points + (part->at & 0x7F);
            const u32* face;
            s32 n = IN_THREES(part->pointCount);
            do {
                const u32 at = *xy++;
                s32 far;
                WORDS(to)[0] = seen(&v, LOW(at), HIGH(at), *z++, &far);
                WORDS(to)[1] = far;
                to++;
            } while (--n != 0);
            face = D_8009A9A0->modelFaces + part->firstFace;
            n = part->faces;
            do {
                const u32 what = face[0], corners = face[1];
                const ScreenPoint* const a = CORNER(corners);
                const ScreenPoint* const b = CORNER(corners >> 8);
                const ScreenPoint* const c = CORNER(corners >> 16);
                const s32 area = area_of(a, b, c);
                const u32* texture;
                u32 uv01, uv23, depth;
                if ((s32)what < 0) {
                    const ScreenPoint* const d = CORNER(corners >> 24);
                    uv01 = face[2];
                    uv23 = face[3];
                    face += what & MODEL_STREAK ? 5 : 4;
                    if (area >= -1 && !(what & MODEL_BOTH_SIDES)) {
                        continue;
                    }
                    p->color = color | FOUR_POINTS | MODEL_MIXED(what) << 24;
                    p->xy0 = WORDS(a)[0];
                    p->xy1 = WORDS(b)[0];
                    p->xy2 = WORDS(c)[0];
                    p->xy3 = WORDS(d)[0];
                    depth = mean4 * (a->far + b->far + c->far + d->far);
                    if (depth == 0) {
                        continue;
                    }
                    if (what & MODEL_STREAK) {
                        if (edge != EDGES_END) {
                            edge->packet = p;
                            edge->face = (u32*)face;
                            edge++;
                        }
                    }
                    texture = D_80099130[MODEL_TEXTURE(what)];
                    p->uv0 = uv01;
                    p->uv1 = uv01 >> 16;
                    p->uv2 = uv23;
                    p->uv3 = uv23 >> 16;
                    p->clut = texture[0];
                    p->page = texture[0] >> 16 | (what & MODEL_ADDS) >> 22;
                    p->window = texture[1];
                    p->windowOff = WINDOW_OFF;
                    insert(p, 11, ot, (depth >> 13) + nearer);
                    p++;
                } else {
                    uv01 = face[2];
                    face += 3;
                    if (area >= -1 && !(what & MODEL_BOTH_SIDES)) {
                        continue;
                    }
                    p->color = color | THREE_POINTS | MODEL_MIXED(what) << 24;
                    p->xy0 = WORDS(a)[0];
                    p->xy1 = WORDS(b)[0];
                    p->xy2 = WORDS(c)[0];
                    p->uv0 = uv01;
                    p->uv1 = uv01 >> 16;
                    p->uv2 = what;
                    depth = (u32)(mean3 * (a->far + b->far + c->far)) >> 13;
                    if (depth == 0) {
                        continue;
                    }
                    texture = D_80099130[MODEL_TEXTURE(what)];
                    p->clut = texture[0];
                    p->page = texture[0] >> 16 | (what & MODEL_ADDS) >> 22;
                    p->window = texture[1];
                    p->xy3 = WINDOW_OFF;
                    insert(p, 9, ot, depth + nearer);
                    p = AFTER_THREE(p);
                }
            } while (--n != 0);
        }
        part = *next;
        *next = NULL;
    } while (part != NULL);
    D_800B75F8 = edge;
    return p;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_80083F00);
#else
/* what the GTE has, and the other way round */
static inline void view_to_gte(const View* v) {
    GTE_CSET(GTE_R11R12, XY(v->xx, v->xy));
    GTE_CSET(GTE_R13R21, XY(v->xz, v->yx));
    GTE_CSET(GTE_R22R23, XY(v->yy, v->yz));
    GTE_CSET(GTE_R31R32, XY(v->zx, v->zy));
    GTE_CSET(GTE_R33, v->zz);
    GTE_CSET(GTE_TRX, v->x);
    GTE_CSET(GTE_TRY, v->y);
    GTE_CSET(GTE_TRZ, v->z);
}
static inline void view_of_gte(View* v) {
    v->xx = LOW(GTE_CGET(GTE_R11R12));
    v->xy = HIGH(GTE_CGET(GTE_R11R12));
    v->xz = LOW(GTE_CGET(GTE_R13R21));
    v->yx = HIGH(GTE_CGET(GTE_R13R21));
    v->yy = LOW(GTE_CGET(GTE_R22R23));
    v->yz = HIGH(GTE_CGET(GTE_R22R23));
    v->zx = LOW(GTE_CGET(GTE_R31R32));
    v->zy = HIGH(GTE_CGET(GTE_R31R32));
    v->zz = GTE_CGET(GTE_R33);
    v->x = GTE_CGET(GTE_TRX);
    v->y = GTE_CGET(GTE_TRY);
    v->z = GTE_CGET(GTE_TRZ);
}
#ifndef TPM_PORT /* (there the runtime has it: recomp/hle.us.txt) */
/* A program of its own runs (the movies' player, menu1.c). It has another $gp: the original keeps the game's, and where it
 * goes back to, at 0 and 4 of the scratchpad. */
void func_80083F00(void (*program)(void)) {
    program();
}
#endif
/* the GTE sees what stands at m (nobody calls it) */
void func_80083F2C(Matrix* m) {
    View v;
    look_at(&v, m);
    view_to_gte(&v);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_800840FC);
#else
/* the same; and where that place is on the screen, and how far */
void func_800840FC(Matrix* m, u32* place) {
    View v;
    look_at(&v, m);
    view_to_gte(&v);
    place[0] = seen(&v, 0, 0, 0, (s32*)&place[1]);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_800842F8);
#else
extern Matrix D_8007A110; /* (nothing is turned or moved) */
extern s32 D_800B7760[8]; /* what the GTE has for things that have places in the world */
/* the camera stands somewhere else: that is made */
void func_800842F8(void) {
    func_800840FC(&D_8007A110, SCRATCH(0));
    D_800B7760[0] = GTE_CGET(GTE_R11R12);
    D_800B7760[1] = GTE_CGET(GTE_R13R21);
    D_800B7760[2] = GTE_CGET(GTE_R22R23);
    D_800B7760[3] = GTE_CGET(GTE_R31R32);
    D_800B7760[4] = GTE_CGET(GTE_R33);
    D_800B7760[5] = GTE_CGET(GTE_TRX);
    D_800B7760[6] = GTE_CGET(GTE_TRY);
    D_800B7760[7] = GTE_CGET(GTE_TRZ);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_80084368);
#else
/* and the GTE gets it */
void func_80084368(void) {
    GTE_CSET(GTE_R11R12, D_800B7760[0]);
    GTE_CSET(GTE_R13R21, D_800B7760[1]);
    GTE_CSET(GTE_R22R23, D_800B7760[2]);
    GTE_CSET(GTE_R31R32, D_800B7760[3]);
    GTE_CSET(GTE_R33, D_800B7760[4]);
    GTE_CSET(GTE_TRX, D_800B7760[5]);
    GTE_CSET(GTE_TRY, D_800B7760[6]);
    GTE_CSET(GTE_TRZ, D_800B7760[7]);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_800843B8);
#else
/* points nearer to 0, or farther away from it (scale: 4096, as they are) */
void func_800843B8(SVec* points, SVec* to, s32 scale, s32 n) {
    scale = (s16)scale;
    do {
        to->x = limited(points->x * scale >> 12);
        to->y = limited(points->y * scale >> 12);
        to->z = limited(points->z * scale >> 12);
        points++;
        to++;
    } while (--n > 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_80084448);
#else
/* points to the screen, as the GTE sees them (xy can be where they are) */
void func_80084448(SVec* in, u32* xy, s32 n) {
    s32 far;
    View v;
    view_of_gte(&v);
    n = IN_THREES(n);
    do {
        *xy++ = seen(&v, in->x, in->y, in->z, &far);
        in++;
    } while (--n != 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_800844BC);
#else
/* points of what stands at m to the screen; how far the last three are from the camera, 0.15 of it (ZSF3 is 204) */
s32 func_800844BC(u32* xy, SVec* points, s32 n, Matrix* m) {
    s32 far, all;
    View v;
    look_at(&v, m);
    do {
        s32 k;
        all = 0;
        for (k = 0; k < 3; k++) {
            *xy++ = seen(&v, points->x, points->y, points->z, &far);
            all += far;
            points++;
        }
        n -= 3;
    } while (n > 0);
    return GTE_CGET(GTE_ZSF3) * all >> 12;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_8008470C);
#else
/* memset; but if words can be written and one, two or three bytes are left at the end, it is one, one or two that are */
void func_8008470C(void* to, s32 byte, s32 n) {
    u8* p = to;
    if (((u32)p & 3) != 0) {
        do {
            *p++ = byte;
        } while (--n > 0);
    } else {
        const u32 all = (byte & 0xFF) * 0x01010101;
        u32 words = (u32)n >> 2;
        for (; words != 0; words--) {
            *(u32*)p = all;
            p += 4;
        }
        for (n &= 3; n > 0; n -= 2) {
            *p++ = byte;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_800847F8);
#else
s32 func_800848A4(void* at);
/* how far two places are from each other: the square, / 4096 */
s32 func_800847F8(SVec* a, SVec* b) {
    const s32 x = (s16)(a->x - b->x), y = (s16)(a->y - b->y), z = (s16)(a->z - b->z);
    return (x * x >> 12) + (y * y >> 12) + (z * z >> 12);
}
/* a place's in the list of what is drawn (nobody calls it) */
u32* func_8008486C(SVec* at) {
    return &D_80088A14[func_800848A4(at)];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_800848A4);
#else
extern u16 D_800824A4[]; /* about a root / 8, by a line for each piece: its slope (6 bits), and where it begins */
/* How far a place is from the camera, for the list of what is drawn (to 1024); 0 if it is farther away, too. */
INLINED s32 distance_of(s32 x, s32 y, s32 z) {
    u32 square, root;
    x = (s16)(x - D_800B7740.t[0]);
    y = (s16)(y - D_800B7740.t[1]);
    z = (s16)(z - D_800B7740.t[2]);
    square = x * x + y * y + z * z;
    if (square >> 26 != 0) {
        return 0;
    }
    root = D_800824A4[square >> 18];
    return ((root & 0x3F) * square >> 18) + (root >> 6);
}
s32 func_800848A4(void* at) {
    const SVec* const v = at;
    return distance_of(v->x, v->y, v->z);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_800848BC);
#else
s32 func_800848BC(s32 x, s32 y, s32 z) {
    return distance_of(x, y, z);
}
s32 func_8006031C(s32 x, s32 y, s32 z, SVec* to); /* the same direction, 4096 long */
/* Axes for something that looks along `direction` (4096 long; shots of a saved game pass their speed, as long as that is):
 * that is the second one; the third has no y and is at right angles to it, the first at right angles to both.
 * (func_80084A74) */
static inline void axes_along(const SVec* direction, SVec* first, SVec* third) {
    const s32 x = direction->x, y = direction->y, z = direction->z;
    func_8006031C(-z, 0, x, third);
    first->x = limited((y * third->z - z * third->y) >> 12);
    first->y = limited((z * third->x - x * third->z) >> 12);
    first->z = limited((x * third->y - y * third->x) >> 12);
}
/* they are the GTE's rotation (nobody calls it) */
void func_80084948(SVec* direction) {
    SVec first, third;
    const SVec second = *direction;
    axes_along(&second, &first, &third);
    GTE_CSET(GTE_R11R12, XY(first.x, first.y));
    GTE_CSET(GTE_R13R21, XY(first.z, second.x));
    GTE_CSET(GTE_R22R23, XY(second.y, second.z));
    GTE_CSET(GTE_R31R32, XY(third.x, third.y));
    GTE_CSET(GTE_R33, third.z);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_800849AC);
#else
/* they are a matrix's rows; */
void func_800849AC(SVec* direction, Matrix* to) {
    SVec first, third;
    const SVec second = *direction;
    axes_along(&second, &first, &third);
    to->m[0][0] = first.x;
    to->m[0][1] = first.y;
    to->m[0][2] = first.z;
    to->m[1][0] = second.x;
    to->m[1][1] = second.y;
    to->m[1][2] = second.z;
    to->m[2][0] = third.x;
    to->m[2][1] = third.y;
    to->m[2][2] = third.z;
}
/* they are its columns (nobody calls it) */
void func_80084A10(SVec* direction, Matrix* to) {
    SVec first, third;
    const SVec second = *direction;
    axes_along(&second, &first, &third);
    to->m[0][0] = first.x;
    to->m[0][1] = second.x;
    to->m[0][2] = third.x;
    to->m[1][0] = first.y;
    to->m[1][1] = second.y;
    to->m[1][2] = third.y;
    to->m[2][0] = first.z;
    to->m[2][1] = second.z;
    to->m[2][2] = third.z;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_80084A74);
#else
/* (axes_along) */
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_80084AD8);
#else
s32 func_80084AD8(s32 angle) {
    return func_80084ADC(angle + 1024);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_80084ADC);
#else
extern s16 D_800828E4[1024][2]; /* sine and cosine */
s32 func_80084ADC(s32 angle) {
    return D_800828E4[((angle + 2) & 0xFFF) >> 2][0];
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_80084AF8);
#else
extern u32 D_800B62C0[][4]; /* the pictures' frames: u, v of the corners, with the palette and the page */
#define SCREEN_X 160 /* from the middle to the sides, */
#define SCREEN_Y 120 /* up and down */
typedef struct {
    u32 tag;
    u32 mode;
    u32 color;
    u32 xy0, uv0;
    u32 xy1, uv1;
    u32 xy2, uv2;
    u32 xy3, uv3;
} PicturePacket; /* size = 0x2C */
#define PICTURE_NEAREST 16 /* a picture that is not farther away is not drawn; the others are taken to be so much nearer */
/* A picture that faces the camera, where it stands in the world (a Billboard's words; the GTE has the camera's matrix).
 * picture: 0..11 its angle, 12..30 which frame; less than 0: what is behind it does not show through. (func_80084BD8) */
INLINED void draw_picture(const View* v, u32 xy, u32 zSize, u32 picture, u32 color) {
    const s32 x = LOW(xy), y = HIGH(xy), z = LOW(zSize);
    PicturePacket* const p = (PicturePacket*)D_80088A08;
    const s16* turned; /* (the sine and the cosine of 45 degrees more: of a corner) */
    const u32* frame;
    u32* ot;
    u32 at;
    s32 depth, size, sine, cosine, larger, sx, sy, far;
    if (D_80088A2C - (u8*)p - (s32)sizeof(*p) < 0) {
        return;
    }
    at = seen(v, x, y, z, &far);
    if (far <= PICTURE_NEAREST) {
        return;
    }
    depth = distance_of(x, y, z) - PICTURE_NEAREST;
    if (depth <= PICTURE_NEAREST || depth >= 1024) {
        return;
    }
    ot = &D_80088A14[depth];
    p->mode = 0xE1000220;
    p->color = (color & 0xFFFFFF) | FOUR_POINTS | ((s32)picture < 0 ? 0 : 0x02000000);
    turned = D_800828E4[((picture + 512) & 0xFFF) >> 2];
    size = HIGH(zSize);
    far = 0xFFFF / (u32)far;
    sine = (s16)(size * (turned[0] >> 1) >> 12) * far >> 16;
    cosine = (s16)(size * (turned[1] >> 1) >> 12) * far >> 16;
    larger = sine >= cosine ? sine : cosine;
    sx = LOW(at);
    sy = HIGH(at);
    if (sx + larger <= -SCREEN_X || sx - larger >= SCREEN_X || sy + larger <= -SCREEN_Y || sy - larger >= SCREEN_Y) {
        return;
    }
    frame = D_800B62C0[(picture & 0x7FFFFFFF) >> 12];
    p->xy0 = XY(sx + cosine, sy + sine);
    p->uv0 = frame[0];
    p->xy1 = XY(sx - sine, sy + cosine);
    p->uv1 = frame[1];
    p->xy2 = XY(sx + sine, sy - cosine);
    p->uv2 = frame[2];
    p->xy3 = XY(sx - cosine, sy - sine);
    p->uv3 = frame[3];
    p->tag = *ot | 10 << 24;
    *ot = TAG(0, p);
    D_80088A08 = (u8*)(p + 1);
}
void func_80084AF8(Billboard* b, s32 n) {
    View v;
    view_of_gte(&v);
    do {
        const u32* const w = (u32*)b;
        draw_picture(&v, w[0], w[1], w[2], w[3]);
        b++;
    } while (--n > 0);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_80084B80);
#else
void func_80084B80(u32 xy, u32 zSize, u32 picture, u32 color) {
    View v;
    view_of_gte(&v);
    draw_picture(&v, xy, zSize, picture, color);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/draw", func_80084BD8);
#else
/* (draw_picture; and from 0x80084F10 on, draw_shiny) */
/* what is at right angles to both (nobody calls it) */
void func_80084E78(SVec* a, SVec* b, SVec* to) {
    const s32 ax = a->x, ay = a->y, az = a->z;
    const s32 bx = b->x, by = b->y, bz = b->z;
    to->x = limited((ay * bz - az * by) >> 12);
    to->y = limited((az * bx - ax * bz) >> 12);
    to->z = limited((ax * by - ay * bx) >> 12);
}
#endif
