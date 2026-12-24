#ifndef ACTOR_H
#define ACTOR_H

#include "common.h"
#include "game.h"

/* Everybody who lives in a level but is not played, and some things, too (crates, doors: actor1.c to actor6.c) */
typedef struct Actor {
    /* 0x000 */ s8 unk0, unk1, unk2;
    /* 0x003 */ s8 state;
    /* 0x004 */ Spawn* spawn;
    /* 0x008 */ s32 flags;
    /* 0x00C */ s16 number;
    /* 0x00E */ s16 stateBefore; /* (func_80030FA8) */
    /* 0x010 */ s32 unk10[3];
    /* 0x01C */ Body* body;
    /* 0x020 */ s32 unk20[3];
    /* 0x02C */ s16 health; /* (spawn->unk6: at the start) */
    /* 0x02E */ s16 unk2E[18];
    /* 0x052 */ s16 sound;
    /* 0x054 */ s32 unk54[7];
    /* 0x070 */ SVec lean; /* angles */
    /* 0x078 */ s32 unk78[2];
    /* 0x080 */ SVec at;
    /* 0x088 */ s32 unk88[2];
    /* 0x090 */ FaceHit under;
    /* 0x0BC */ s32 unkBC;
    /* 0x0C0 */ u32 color;
    /* 0x0C4 */ u8 unkC4[0x68];
} Actor; /* size = 0x12C */
AT(Actor, body, 0x1C);
AT(Actor, sound, 0x52);
AT(Actor, lean, 0x70);
AT(Actor, under, 0x90);
AT(Actor, color, 0xC0);
SIZE(Actor, 0x12C);

/* who is played (func_8004C144, D_800B8448) */
typedef struct {
    /* 0x00 */ FaceHit under;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ u32 color;
    /* 0x34 */ s16 unk34[5];
    /* 0x3E */ s16 lit;
} Hero;
AT(Hero, color, 0x30);
AT(Hero, lit, 0x3E);
Hero* func_8004C144(void);

#endif
