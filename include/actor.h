#ifndef ACTOR_H
#define ACTOR_H

#include "common.h"
#include "game.h"

/* What an actor does: a list of steps (func_8003289C goes through it, in each frame). A step does something, or asks: if
 * the answer is yes it goes on with the next one, if no with `other`. An actor is at a label: how far it has come. */
typedef struct {
    /* 0x0 */ u8 other; /* so many steps further; STEP_NONE, 0: that is all for this frame */
    /* 0x1 */ u8 what;  /* (actor1.c); STEP_SHORT: `data` is all there is */
    /* 0x2 */ s16 data; /* what about it: where that is in the script's data (unsigned) */
} ScriptStep; /* size = 0x4 */
#define STEP_NONE 0xFF
#define STEP_SHORT 0x80
typedef struct {
    /* 0x0 */ s16 stepCount, unk2;
    /* 0x4 */ s16* labels; /* each one's number among the steps (what is to be done comes after it); or NULL */
    /* 0x8 */ s16* data;
    /* 0xC */ ScriptStep steps[1]; /* (the first one is not used) */
} Script;
AT(Script, steps, 0xC);

/* Everybody who lives in a level but is not played, and some things, too (crates, doors: actor1.c to actor6.c) */
struct Shot;
typedef struct Actor {
    /* 0x000 */ u8 scriptNumber; /* (of the level's) */
    /* 0x001 */ s8 unk1;
    /* 0x002 */ u8 what;         /* (its body's) */
    /* 0x003 */ s8 state;        /* ACTOR_ */
    /* 0x004 */ Spawn* spawn;
    /* 0x008 */ s32 flags;       /* (the spawn's at the start) */
    /* 0x00C */ s16 number;      /* (the spawn's) */
    /* 0x00E */ s16 stateBefore; /* (func_80030FA8); not 0: it goes, after this frame; 7: and its body stays */
    /* 0x010 */ Script* script;
    /* 0x014 */ ScriptStep* step;
    /* 0x018 */ BodyKind* kind;
    /* 0x01C */ Body* body;
    /* 0x020 */ s32 weight; /* (the body's) */
    /* 0x024 */ s16 turnSpeed; /* so far it can turn in a frame */
    /* 0x026 */ s16 sight;     /* so wide it sees: an angle */
    /* 0x028 */ s16 unk28;
    /* 0x02A */ s16 pause;     /* so long at least between two of its blows (`time`; the spawn's unk1A, which is also the
                                * most between two shots) */
    /* 0x02C */ s16 health; /* (spawn->unk6: at the start) */
    /* 0x02E */ s16 stepNumber; /* the last one it came to by a jump */
    /* 0x030 */ s16 place;      /* the one of its spawn's places that it goes to (func_80041C2C) */
    /* 0x032 */ s16 frames;     /* since it has got another label */
    /* 0x034 */ s16 vars[5];    /* the script's */
    /* 0x03E */ s16 unk3E;
    /* 0x040 */ s32 timer;      /* when the script has started it */
    /* 0x044 */ s32 unk44;
    /* 0x048 */ s16 text;       /* what it says */
    /* 0x04A */ s16 label;      /* where it is in its script, */
    /* 0x04C */ s16 labels[3];  /* and where it was before */
    /* 0x052 */ s16 sound;
    /* 0x054 */ s16 soundNumber; /* (the level's) */
    /* 0x056 */ s16 moves;      /* how: 0 and 1 on the ground, 2 and more: it flies */
    /* 0x058 */ s16 turns;      /* so many frames already, to one side or the other: it gets faster */
    /* 0x05A */ s16 unk5A;
    /* 0x05C */ s32 speed;
    /* 0x060 */ SVec to;        /* where it goes */
    /* 0x068 */ s32 angle;      /* how it stands (lean.y), */
    /* 0x06C */ s32 angleTo;    /* and how it is to */
    /* 0x070 */ SVec lean; /* angles */
    /* 0x078 */ s32 unk78[2];
    /* 0x080 */ SVec at;
    /* 0x088 */ SVec v;    /* its speed (in a second) */
    /* 0x090 */ FaceHit under;
    /* 0x0BC */ u32 colorFrom; /* the light where it stands (func_800578F0): it comes from that one, */
    /* 0x0C0 */ u32 color;
    /* 0x0C4 */ u32 colorTo;   /* and becomes this, */
    /* 0x0C8 */ s16 colorAt[4]; /* which is that of this place */
    /* 0x0D0 */ u8 walks;       /* the script makes it go somewhere, in this frame */
    /* 0x0D1 */ u8 goesRound;   /* it was stuck and goes round something: */
    /* 0x0D2 */ s16 stuck;      /* so many frames */
    /* 0x0D4 */ s32 roundAngle; /* to there, */
    /* 0x0D8 */ s32 roundStep;  /* and if that is no way, so much further */
    /* 0x0DC */ s32 unkDC[2];
    /* 0x0E4 */ s16 unkE4;      /* so many frames it has met a wall (func_800390B4) */
    /* 0x0E6 */ s16 detours;    /* how many it takes to get round something (func_800423B0; nobody reads it) */
    /* 0x0E8 */ s32 unkE8[6];
    /* 0x100 */ s16 anim;       /* the body's, */
    /* 0x102 */ s16 animNext;   /* and the one it gets */
    /* 0x104 */ s32 time;       /* in this state; or since its last shot or blow */
    /* 0x108 */ s16 animTurns;  /* when it turns where it stands */
    /* 0x10A */ s16 bones[4];   /* some of the body's, by their kinds (func_800383F0): 0: it turns to whom it looks at, 1: its
                                 * head (or a tank's gun), 2: with this one it shoots or strikes, 3: or with this one; 0: none */
    /* 0x112 */ s16 unk112;
    /* 0x114 */ s32 unk114;
    /* 0x118 */ s32 until;      /* so long nothing hits it again (the level's time) */
    /* 0x11C */ u8 unk11C;      /* it was hit, */
    /* 0x11D */ u8 unk11D;      /* pushed by the Force (the script has not asked yet); */
    /* 0x11E */ u8 unk11E;      /* its blow was stopped; */
    /* 0x11F */ u8 unk11F;      /* the script knows that it is dead */
    /* 0x120 */ struct Shot* shot; /* its last one */
    /* 0x124 */ Body* hitBy;
    /* 0x128 */ Body* target;   /* whom the script has asked for the last time */
} Actor; /* size = 0x12C */
AT(Actor, body, 0x1C);
AT(Actor, vars, 0x34);
AT(Actor, sound, 0x52);
AT(Actor, to, 0x60);
AT(Actor, lean, 0x70);
AT(Actor, v, 0x88);
AT(Actor, under, 0x90);
AT(Actor, color, 0xC0);
AT(Actor, walks, 0xD0);
AT(Actor, unkE4, 0xE4);
AT(Actor, anim, 0x100);
AT(Actor, bones, 0x10A);
AT(Actor, until, 0x118);
AT(Actor, target, 0x128);
SIZE(Actor, 0x12C);
/* (state) */
enum {
    ACTOR_ACTS = 1,  /* as its script says */
    ACTOR_HALTED = 3, /* (func_80030FA8) */
    ACTOR_HIT,       /* an animation, */
    ACTOR_DAZED,     /* or for a time (until), if it has none */
    ACTOR_THROWN,    /* it flies as it was pushed (its body's push), */
    ACTOR_THROWN_7,  /* until it is down, */
    ACTOR_FALLS,     /* or it falls, */
    ACTOR_LANDS,     /* and is down: an animation */
    ACTOR_HIT_10,    /* (as ACTOR_HIT) */
    ACTOR_DIES,      /* an animation, if the script does nothing about it */
    ACTOR_GOES,      /* it goes at once */
    ACTOR_GOES_13,
    ACTOR_DEAD,      /* it lies there */
    ACTOR_SHOCKED,   /* lightning is all over it */
    ACTOR_NO_BODY,   /* (ACTOR_PLAYER) */
    ACTOR_CRATE
};
/* (flags) */
#define ACTOR_HURT_TWICE 4        /* the heaviest weapons (level.c's HitKind: flags & 1) do twice as much to it */
#define ACTOR_BENDS 8             /* it is seen to bend when it is hit (func_80035048) */
#define ACTOR_GIVES_WAY 0x10      /* who walks into it moves it */
#define ACTOR_FIRM 0x20           /* nothing pushes it away */
#define ACTOR_STIFF 2             /* only all of it turns to somebody, no bone; nor does it lean when it turns in the air */
#define ACTOR_OPENS 0x80          /* what it stands on may open doors */
#define ACTOR_HIT_BY_TOUCH 0x100  /* the player's walking into it is a hit */
#define ACTOR_SLIDES 0x200        /* it does not stop at once */
#define ACTOR_THROUGH 0x800       /* it goes through the others */
#define ACTOR_LOOKS 0x1000        /* it looks for a way round what is between it and where it goes */
#define ACTOR_PLAYER 0x2000       /* the script has the player act, with his body */
#define ACTOR_HELD_BY_SHOCK 0x4000 /* lightning makes it ACTOR_SHOCKED */
#define ACTOR_KNOWS_DEATH 0x10000 /* the script asks if it is dead, */
#define ACTOR_KNOWS_HIT 0x20000   /* hit, */
#define ACTOR_FALLING 0x40000
#define ACTOR_JUMPING 0x80000
#define ACTOR_DEFENDS 0x100000    /* it holds its lightsaber against shots or blows: its second animation (STEP_DEFEND) */
#define ACTOR_KNOWS_FORCE 0x200000  /* and pushed by the Force */
#define ACTOR_WAY_ROUND 0x400000  /* `to` is a place on the way (func_80038BB4), */
#define ACTOR_WAY_FREE 0x800000   /* or where it goes, and nothing is between: it is not looked up again */
#define ACTOR_SHOCK 0x1000000
#define ACTOR_PUSHED 0x2000000    /* somebody has pushed it, in this frame */
#define ACTOR_FLIES 0x4000000     /* (ACTOR_THROWN) */
#define ACTOR_NOT_ROUND 0x8000000 /* it does not go round what is in its way */
#define ACTOR_PICTURE 0x10000000  /* it is only seen: nothing moves it, and nobody touches it */
#define ACTOR_STANDS 0x20000000   /* what it stands on (under) is known */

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
