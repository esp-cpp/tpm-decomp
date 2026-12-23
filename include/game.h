#ifndef GAME_H
#define GAME_H

#include "common.h"

/* What decompiled functions share. Fields are named when it is known what they are for, unkXX by their offset if not. */

/* AT: a field is where the original's code finds it (checked where the compiler can) */
#ifdef TPM_PORT
#define AT(TYPE, FIELD, OFFSET) _Static_assert(__builtin_offsetof(TYPE, FIELD) == OFFSET, #TYPE "." #FIELD)
#define SIZE(TYPE, BYTES) _Static_assert(sizeof(TYPE) == BYTES, #TYPE)
#else
#define AT(TYPE, FIELD, OFFSET) extern int at_unused
#define SIZE(TYPE, BYTES) extern int at_unused
#endif

/* An address in 24 bits (the top byte of the word has something else), and a word of the GPU's lists: a length, the
 * address of what is next. In the port the game's addresses are the host's, all in the same 16 MB. */
#ifdef TPM_PORT
extern u8 g_rv_page[];
#define ADDR24(WORD) ((void*)(((u32)(WORD) & 0xFFFFFF) | ((u32)g_ram & 0xFF000000)))
#define SCRATCH(OFFSET) ((void*)(g_rv_page + 4096 + (OFFSET)))
#else
#define ADDR24(WORD) ((void*)((u32)(WORD) & 0xFFFFFF))
#define SCRATCH(OFFSET) ((void*)(0x1F800000 + (OFFSET)))
#endif
#define TAG(WORDS, NEXT) (((u32)(NEXT) & 0xFFFFFF) | (u32)(WORDS) << 24)

typedef struct {
    s16 x, y, z, pad;
} SVec;
typedef struct {
    s32 x, y, z;
} Vec3;
typedef struct {
    /* 0x00 */ s16 m[3][3];
    /* 0x14 */ s32 t[3];
} Matrix; /* size = 0x20 */

/* ---- drawing: the packets go into one of two buffers, linked into a list by depth ---- */
extern u8* D_80088A08; /* the next packet's place */
extern u32* D_80088A14; /* the list (1024 depths) */
extern u8* D_80088A2C; /* the buffer's end */
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} PolyFT4; /* size = 0x28 */
void AddPrim(void* ot, void* prim);
void func_80084368(void);                 /* the camera's matrix to the GTE */
s32 func_800848A4(void* at);              /* how far a point is, in the list's depths */
void func_80084448(SVec* in, u32* xy, s32 n); /* points to the screen */
s32 func_80084ADC(s32 angle);             /* cosine, sine (4096: a whole turn) */
s32 func_80084AD8(s32 angle);
u32 func_8005DA0C(u32 color, s32 fade);   /* a color on its way to black (0..4096) */
void func_8005D970(u32 from, u32 to, s32 at); /* and one to another (0..256): the GTE has it, func_8005DA3C gets it */
u32 func_8005DA3C(void);
/* pictures that face the camera, made in the scratchpad and drawn 64 at a time */
typedef struct {
    /* 0x0 */ s16 x, y, z;
    /* 0x6 */ u16 size;
    /* 0x8 */ s32 picture; /* << 12; the angle */
    /* 0xC */ u32 color;
} Billboard; /* size = 0x10 */
#define BILLBOARDS 64
void func_80084AF8(Billboard* b, s32 n);

/* ---- the level ---- */
typedef struct {
    /* 0x0 */ s32 unk0[2];
    /* 0x8 */ s32 flags;
    /* 0xC */ s32 range;
} SoundDef; /* size = 0x10 */
/* a place that makes a sound now and then */
typedef struct {
    /* 0x00 */ s16 x, y, z, pad;
    /* 0x08 */ s32 every, random;
    /* 0x10 */ s32 next;
    /* 0x14 */ s32 sound;
    /* 0x18 */ s32 on;
    /* 0x1C */ s16 channel, pad2;
} Emitter; /* size = 0x20 */
/* a place where something happens to who comes near (or leaves) */
typedef struct {
    /* 0x0 */ s16 x, y, z;
    /* 0x6 */ s16 state;
    /* 0x8 */ s16 what; /* -1: nothing; 0x8000: once */
    /* 0xA */ s16 radius;
} Trigger; /* size = 0xC */
/* where an actor comes from */
typedef struct {
    /* 0x00 */ s32 flags;
    /* 0x04 */ u8 unk4, unk5;
    /* 0x06 */ s16 unk6, unk8, unkA, unkC, unkE, unk10, unk12;
    /* 0x14 */ s16 radius;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ u8 unk18, unk19;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s32 unk1C[9];
    /* 0x40 */ u8 unk40, unk41;
    /* 0x42 */ s16 made;
    /* 0x44 */ s16 x, y, z, unk4A;
    /* 0x4C */ void* actor;
} Spawn;
typedef struct {
    /* 0x000 */ void* unk0;
    /* 0x004 */ void* unk4;
    /* 0x008 */ s32 unk8[4];
    /* 0x018 */ s32 unk18;
    /* 0x01C */ void** unk1C;
    /* 0x020 */ s32 unk20;
    /* 0x024 */ void** unk24;
    /* 0x028 */ s32 unk28[73];
    /* 0x14C */ s32 spawnCount;
    /* 0x150 */ Spawn** spawns;
    /* 0x154 */ s32 time;
    /* 0x158 */ s32 triggerCount;
    /* 0x15C */ Trigger* triggers;
    /* 0x160 */ s32 unk160;
    /* 0x164 */ SoundDef* sounds;
    /* 0x168 */ s32 unk168[18];
    /* 0x1B0 */ s32 emitterCount;
    /* 0x1B4 */ Emitter* emitters;
} Level;
AT(Level, unk18, 0x18);
AT(Level, spawnCount, 0x14C);
AT(Level, emitterCount, 0x1B0);
extern Level* D_8009A9A0;
extern s32 D_800B6AD4; /* its number */
extern s32 D_800B7780; /* a frame's time, 4096: 1/30 s */

/* ---- animation ---- */
/* An animation's sounds: what is to start or stop at a key it has just passed. */
typedef struct {
    /* 0x00 */ s32 key;
    /* 0x04 */ s32 what;  /* 1: stop, 2: start */
    /* 0x08 */ s32 sound[2];
    /* 0x10 */ s32 flags;
    /* 0x14 */ s32 unk14[2];
} AnimSound; /* size = 0x1C */
typedef struct {
    /* 0x00 */ s32 unk0[5];
    /* 0x14 */ s32 count;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ AnimSound* sounds;
    /* 0x20 */ s32 anim;
} AnimSounds; /* size = 0x24 */
typedef struct {
    /* 0x00 */ s16 flags;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 blend; /* 0..0x1000 */
    /* 0x06 */ u8 speed;
    /* 0x07 */ u8 unk7[0x1D];
    /* 0x24 */ s32 time; /* in keys, 20.12 */
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 anim;
    /* 0x30 */ s16 unk30;
    /* 0x32 */ s16 blendSpeed;
} AnimTrack; /* size = 0x34 */
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ AnimTrack tracks[1];
} AnimState;

/* a heap of the game's own: 56 KB for small things */
void* func_80011CFC(s32 size);
void func_80011DC4(void* p);

s32 rand(void);
/* a second generator, in the original a few instructions that kept its state in LO */
extern u32 D_8005B678;
#define RND_START(R) ((R) = D_8005B678 * 0x731)
#define RND_NEXT(R) ((R) = ((R) + 0x6437) * 0x731)
#define RND_END(R) (D_8005B678 = (R))

#endif
