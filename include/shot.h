#ifndef SHOT_H
#define SHOT_H

#include "common.h"
#include "game.h"
#include "actor.h"

/* Shots: bolts, missiles, grenades, what the Force pushes, and explosions. They fly along a line, or a curve, from
 * where they were fired or last bounced; each has a Body, as what lives has. (main.c moves them, object1.c fires and
 * draws them) */
struct Shot;
typedef struct {
    /* 0x00 */ u32 flags;     /* the shot's, SHOT_ */
    /* 0x04 */ char* model;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 sound;     /* when it is fired; less than 0: none */
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 speed;
    /* 0x18 */ s32 lives;     /* (4096: a second) */
    /* 0x1C */ s32 what;      /* its body's */
    /* 0x20 */ s32 how;       /* and this */
    /* 0x24 */ s32 unk24[5];
    /* 0x38 */ s32 actsAfter; /* (SHOT_ACTS) */
    /* 0x3C */ s32 (*act)(struct Shot* s, s32 what); /* ACT_ */
    /* 0x40 */ u16 radius, unk42;
    /* 0x44 */ s32 unk44;
} ShotKind; /* size = 0x48 */
SIZE(ShotKind, 0x48);
#define ACT_START 0
#define ACT_TIME 1
#define ACT_HIT 3    /* it has hit somebody; 1: it goes on */
#define ACT_BOUNCE 4 /* or the level; the same */
#define ACT_END 7
#define ACT_LOADED 8 /* (it was in a saved game) */
#define ACT_FRAME 9
#define SHOT_OF(BODY) ((struct Shot*)(BODY)->actor)
typedef struct Shot {
    /* 0x00 */ struct Shot* next;
    /* 0x04 */ Body* body;
    /* 0x08 */ s32 what;  /* (its kind's) */
    /* 0x0C */ s32 flags; /* SHOT_ */
    /* 0x10 */ Matrix matrix; /* the second axis is where it flies */
    /* 0x30 */ SVec from; /* there it was at time 0, */
    /* 0x38 */ SVec at;
    /* 0x40 */ SVec speed; /* and so fast */
    /* 0x48 */ u16 time;
    /* 0x4A */ u16 age, lives; /* (4096: a second) */
    /* 0x4E */ s16 width; /* a wave's */
    /* 0x50 */ u8 kind, unk51;
    /* 0x52 */ u8 bounces, unk53;
    /* 0x54 */ union { /* (a smaller block of the heap for most: func_800247D0) */
        s32 size;    /* SHOT_FORCE, SHOT_EVIL_FORCE: of 4096 */
        SVec* smoke; /* missiles: where it comes from, from ACT_TIME on */
        struct {
            /* 0x54 */ s16 timer, count;
            /* 0x58 */ SVec at[8]; /* where it was (pad: its age then) */
        } trail; /* SHOT_SPIN */
    } own;
} Shot; /* size = 0x98 */
AT(Shot, speed, 0x40);
AT(Shot, kind, 0x50);
SIZE(Shot, 0x98);
#define SHOT_FALLS 1
#define SHOT_BOUNCES 2
#define SHOT_4 4               /* it has hit the level */
#define SHOT_GLOWS 8
#define SHOT_LIGHT_END 0x10    /* a light where it hits something, */
#define SHOT_LIGHT 0x20        /* where it is fired, */
#define SHOT_FLASH 0xC0        /* and a flash there */
#define SHOT_BLAST 0x100       /* it explodes: */
#define SHOT_BLAST_BIG 0x200   /* more than that */
#define SHOT_BLAST_ROUND 0x400 /* (a sphere, not a ring) */
#define SHOT_SPARKS 0x800      /* sparks, no more, where it hits something, */
#define SHOT_NOTHING 0x1000    /* or nothing */
#define SHOT_ACTS 0x8000       /* ACT_TIME, from kind->actsAfter on */
#define SHOT_IN_TURN 0x10000   /* the player's come from six places around the gun */
#define SHOT_GLOWS_2 0x20000   /* in another color */
#define SHOT_SHOCKS 0x40000    /* lightning is all over who is hit */
#define SHOT_STAYS 0x400000    /* it goes on after it has hit something */
#define SHOT_NO_WALLS 0x4000000
#define SHOT_UP 0x8000000      /* fired higher than one aims */
#define SHOT_OTHER_SOUND 0x1000000 /* the one after its kind's */
#define SHOT_PUSHED 0x10000000 /* by the Force */
#define SHOT_HELD 0x20000000   /* is not over in this frame, however old it is */
#define SHOT_GONE 0x40000000
#define SHOT_HIT_35 0x80000000 /* (only once) */
/* kinds, by their models (shotdest, shotsmal, shotmiss, shottank, pwrthrm1, forcepsh, pwrgball, shotstak, evilforc,
 * shotspin, shotmiss, exring, exspher2, shotflrb), or what is done where they are tested; 41 of them */
enum {
    SHOT_DEST = 2,
    SHOT_SMALL = 7,
    SHOT_MISSILE,
    SHOT_TANK,
    SHOT_THERMAL,
    SHOT_FORCE,
    SHOT_BALL,
    SHOT_THIN_LIGHTNING = 15,
    SHOT_STAKE,
    SHOT_EVIL_FORCE = 18,
    SHOT_SPIN,
    SHOT_MISSILE_2 = 23,
    SHOT_SMALL_2 = 26,
    SHOT_RING = 29,
    SHOT_SPHERE,
    SHOT_FLARE = 33,
    SHOT_EXPLOSION = 35, /* (no shot: it only hits all around it) */
    SHOT_36,
    SHOT_EXPLOSION_SMALL = 38, /* and these are to be seen and heard, too */
    SHOT_EXPLOSION_MIDDLE,
    SHOT_EXPLOSION_LARGE
};
extern ShotKind D_80079354[];
extern Shot* D_800B6DDC; /* all of them */
extern s32 D_800B6B94;   /* the frame's time */
Shot* func_800247D0(s32 kind);
void func_80024850(Shot* s);
/* one is fired: its kind, from where, its angles, whose it is (1: the player's). 0: none, or an explosion (`up` is how
 * far it reaches) */
Shot* func_80024D1C(s32 kind, SVec* at, s32 up, s32 around, s32 side);

#endif
