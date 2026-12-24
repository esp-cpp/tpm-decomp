#ifndef PLAYER_H
#define PLAYER_H

#include "common.h"
#include "game.h"
#include "actor.h"
#include "task.h"

/* Who is played (actor4.c from func_80042848 on, actor5.c, actor6.c). In each frame a list of functions runs for him
 * (D_8007A7AC). What he does just now (his state) is a list as well: of what runs instead of them. */
typedef void (*PlayerFunc)(void);
#define USUAL ((PlayerFunc)0)     /* the one of D_8007A7AC, */
#define USUAL_ALL ((PlayerFunc)1) /* the same for all that follow, */
#define NOTHING ((PlayerFunc)2)   /* or none */
/* (their names are the program's own: 0x800805BC on) */
extern PlayerFunc D_8007A7E4[], D_8007A7FC[], D_8007A824[], D_8007A848[], D_8007A868[], D_8007A888[], D_8007A8B4[];
extern PlayerFunc D_8007A8E0[], D_8007A90C[], D_8007A938[], D_8007A964[], D_8007A980[], D_8007A9B0[], D_8007A9E8[];
#define STATE_STAND D_8007A7E4         /* "Stand Mode" (walks and runs, too) */
#define STATE_SWIM D_8007A7FC          /* "Swim Mode" */
#define STATE_SLIDE D_8007A824         /* "Slide Mode" */
#define STATE_SABRE_ATTACK D_8007A848  /* "Sabre Attack" */
#define STATE_PANAKA_ATTACK D_8007A868 /* "Panaka Attack" */
#define STATE_PUSH_BLOCK D_8007A888    /* "Push Block" */
#define STATE_JUMP D_8007A8B4          /* "Jump Mode" */
#define STATE_JEDI_JUMP D_8007A8E0     /* "Jedi Jump" */
#define STATE_FALL D_8007A90C          /* "Fall Mode" */
#define STATE_HANG D_8007A938          /* "Hang Mode" */
#define STATE_SIDLE D_8007A964         /* "Sidle Mode" (a step or roll aside) */
#define STATE_FIXED_JUMP D_8007A980    /* "Fixed Jump" */
#define STATE_DEATH D_8007A9B0         /* "Death Mode" */
#define STATE_TRIPOD_GUN D_8007A9E8    /* "Tripod Gun" */

extern PlayerFunc* D_8007AA18[]; /* all of them (NULL: the end), for a saved game, */
extern PlayerFunc D_8007AA54[];  /* and what `action` can be */

/* who */
enum { OBI_WAN, QUI_GON, PANAKA, QUEEN };
#define IS_JEDI(P) ((P)->who < PANAKA)

/* how he stands and goes with a weapon: his body's animations */
typedef struct {
    /* 0x00 */ u32 stands[3]; /* the first one, now and then another one */
    /* 0x0C */ u32 walks, runs, back;
} PlayerAnims; /* size = 0x18 */

/* a lightsaber's blade: a picture's edges */
typedef struct {
    SVec foot[2], tip[2];
} Blade; /* size = 0x20 */

/* (he goes into a saved game as he is here; times are 4096 a second) */
typedef struct Player {
    /* 0x000 */ BodyKind* kind;
    /* 0x004 */ s32 mode;       /* PLAYER_ */
    /* 0x008 */ s32 modeBefore; /* (func_8004BB0C) */
    /* 0x00C */ Body* body;     /* NULL: he is not there */
    /* 0x010 */ Body* gun;      /* the one he shoots with, that stands there: */
    /* 0x014 */ s32 gunBone;    /* what turns of it, */
    /* 0x018 */ s32 gunAngle;   /* how it stands, */
    /* 0x01C */ s32 gunAround, gunUp; /* how far it is turned from there, */
    /* 0x024 */ s32 gunShotWait; /* and the time until its next shot */
    /* 0x028 */ s32 unk28;
    /* 0x02C */ s32 gunWait;    /* he does not go from it, nor to one, until this is 0 */
    /* 0x030 */ s32 unk30;
    /* 0x034 */ s32 groans;     /* (a timer) no other sound of his before that */
    /* 0x038 */ s32 blocked;    /* the blade has stopped a shot, */
    /* 0x03C */ s32 hits;    /* so many came while he blocked: the third one hurts (func_800471FC) */
    /* 0x040 */ s32 handBone;   /* the weapons hang on this one, */
    /* 0x044 */ s32 backBone;   /* he bends and turns here, */
    /* 0x048 */ s32 pushBone;   /* from here the Force pushes, */
    /* 0x04C */ s32 bladeBone;
    /* 0x050 */ s32 rootBone;
    /* 0x054 */ s32 headBone;
    /* 0x058 */ s32 strikeBone; /* and this one hits (D_8007A378) */
    /* 0x05C */ s32 stop;       /* no more of the list in this frame */
    /* 0x060 */ PlayerFunc* state; /* STATE_ */
    /* 0x064 */ PlayerFunc action; /* what he does with his hands at the same time, each frame; NULL: nothing */
    /* 0x068 */ PlayerAnims* anims; /* (his weapon's) */
    /* 0x06C */ u32 who;        /* OBI_WAN... */
    /* 0x070 */ s32 answer;     /* (what his process returns) */
    /* 0x074 */ s32 time;       /* the frame's, */
    /* 0x078 */ s32 frames;     /* the same in 1/30 s (4096: one) */
    /* 0x07C */ s32 unk7C;
    /* 0x080 */ s32 gravity;
    /* 0x084 */ s32 weapon;     /* 0: none, 1: the lightsaber... */
    /* 0x088 */ s32 nextWeapon; /* (func_800462E4) */
    /* 0x08C */ s32 saber;      /* what a script has made of it: 1: it is lit, 0: it is not; -1: nothing */
    /* 0x090 */ s32 wait;       /* until he can shoot again */
    /* 0x094 */ s32 shield;     /* so long he has one */
    /* 0x098 */ s32 unk98, unk9C; /* (timers) */
    /* 0x0A0 */ s32 moves;      /* to `to`: nothing is in the way */
    /* 0x0A4 */ s32 gain;       /* how much faster he gets in this frame, */
    /* 0x0A8 */ s32 most, mostBack; /* up to this */
    /* 0x0B0 */ s32 speed;      /* less than 0: backwards */
    /* 0x0B4 */ s32 up;         /* and upwards */
    /* 0x0B8 */ SVec pushed;    /* a speed as well, by a blow; it gets less */
    /* 0x0C0 */ SVec jump;      /* and a fixed one */
    /* 0x0C8 */ SVec carried;   /* the ground, or somebody, takes him so far in this frame */
    /* 0x0D0 */ SVec belt;      /* and so fast, if it moves */
    /* 0x0D8 */ SVec step;      /* so far he goes himself, with that */
    /* 0x0E0 */ SVec angles;
    /* 0x0E8 */ SVec ahead;     /* where he looks, 4096 long, */
    /* 0x0F0 */ SVec way;       /* and where he goes, the same */
    /* 0x0F8 */ SVec at;
    /* 0x100 */ SVec to;        /* where he will be */
    /* 0x108 */ SVec goal;      /* he is brought there (func_8004B6C0), */
    /* 0x110 */ SVec goalStep;  /* so far in a frame, */
    /* 0x118 */ s32 goalAngle, goalAngleStep; /* and turned */
    /* 0x120 */ s32 unk120;
    /* 0x124 */ s32 stick;      /* STICK_ */
    /* 0x128 */ s32 atWall;
    /* 0x12C */ s32 unk12C;
    /* 0x130 */ s32 lowJump;    /* there was no room for a higher one: nor for a flip */
    /* 0x134 */ s32 airStrike;  /* "Midair Attack" (func_80047508): 1: he strikes, 2: he will when he is down */
    /* 0x138 */ s32 jumpWait;   /* he does not jump until this is 0 */
    /* 0x13C */ s32 unk13C;
    /* 0x140 */ s32 aimTo;      /* an angle up or down, for so long (4096: 40 frames): */
    /* 0x144 */ s32 aim;        /* this is on its way there */
    /* 0x148 */ s32 aimAside;
    /* 0x14C */ s32 aimTime;
    /* 0x150 */ s32 unk150;
    /* 0x154 */ s32 attackHeld;  /* how long the button was held the last time, */
    /* 0x158 */ s32 attackIdle;  /* how long ago that is, */
    /* 0x15C */ s32 attackHolds; /* and how long it is held now */
    /* 0x160 */ s32 jumpHolds, jumpHeld;
    /* 0x168 */ u32 rightTime, leftTime; /* the stick is there */
    /* 0x170 */ s32 turnSpeed;
    /* 0x174 */ s32 unk174;
    /* 0x178 */ s32 lastX;      /* the stick's, a frame ago */
    /* 0x17C */ s32 strike;     /* which one (D_8007A378) */
    /* 0x180 */ SVec strikeAt;  /* the end of what hits, a frame ago; 0, 0, 0: he does not strike */
    /* 0x188 */ SVec cameraAt;  /* what the camera looks at, */
    /* 0x190 */ s32 cameraStays; /* if this is 1 */
    /* 0x194 */ Blade blade;
    /* 0x1B4 */ SVec bladeWay[2]; /* from its foot to its tip */
    /* 0x1C4 */ s32 bladeOut;   /* 0..4096 */
    /* 0x1C8 */ s32 unk1C8;
    /* 0x1CC */ s32 bladeLight;
    /* 0x1D0 */ s32 unk1D0;
    /* 0x1D4 */ s32 around;     /* the angle he looks, */
    /* 0x1D8 */ s32 turns;      /* and how fast that changes */
    /* 0x1DC */ s32 hurt;       /* (a timer) he staggers, and nothing else hurts him: */
    /* 0x1E0 */ s32 hurtFront;  /* from the front (less than 0) or from behind, */
    /* 0x1E4 */ s32 hurtSide;   /* and which side */
    /* 0x1E8 */ s32 lastGroan;  /* 0 to 2 */
    /* 0x1EC */ s32 unk1EC;     /* (a timer) */
    /* 0x1F0 */ s32 parries;    /* (a timer) no other blow is heard and felt before that */
    /* 0x1F4 */ s32 force;      /* 0..4096: all of it is there */
    /* 0x1F8 */ s32 pushForce;  /* and so much was when he pushed */
    /* 0x1FC */ s32 unk1FC;
    /* 0x200 */ Hero hero;      /* (D_800B8448; Hero.lit: he swims) */
    /* 0x240 */ s32 falls;      /* STATE_FALL: FALLS_ */
    /* 0x244 */ s32 fallTime;   /* FALLS_TOO_FAR: until that is over */
    /* 0x248 */ s32 fallen;     /* so far already */
    /* 0x24C */ s32 death;      /* STATE_DEATH: DEATH_ */
    /* 0x250 */ s32 deathTime;  /* DEATH_PIECES: until that is over */
    /* 0x254 */ u32 anim, anim2; /* the body's, as the frame began */
    /* 0x25C */ s32 speaks;     /* he moves his hands as he does (func_8004428C) */
    /* 0x260 */ s32 speech;
    /* 0x264 */ s32 gesture;    /* the last one, 0 to 2 */
    /* 0x268 */ s32 unk268;
    /* 0x26C */ s32 button;     /* the one he pushes: what it does (Face.blocks) */
    /* 0x270 */ s32 crate;      /* and the crate */
    /* 0x274 */ s32 gunActor;   /* the gun's number (a saved game has no `gun`) */
    /* 0x278 */ s32 unk278;
    /* 0x27C */ s32 dead;
    /* a saved game: */
    /* 0x280 */ s32 savedAction, savedState; /* action and state, in D_8007AA54 and D_8007AA18 */
    /* 0x288 */ s32 savedBody;  /* how large that is */
    /* 0x28C */ void* savedTouched;
    /* 0x290 */ s32 savedSize; /* (of a saved game's block) */
} Player; /* size = 0x294 */
AT(Player, handBone, 0x40);
AT(Player, state, 0x60);
AT(Player, weapon, 0x84);
AT(Player, moves, 0xA0);
AT(Player, pushed, 0xB8);
AT(Player, at, 0xF8);
AT(Player, goalAngle, 0x118);
AT(Player, stick, 0x124);
AT(Player, aimTo, 0x140);
AT(Player, attackHolds, 0x15C);
AT(Player, strike, 0x17C);
AT(Player, blade, 0x194);
AT(Player, bladeOut, 0x1C4);
AT(Player, around, 0x1D4);
AT(Player, force, 0x1F4);
AT(Player, hero, 0x200);
AT(Player, falls, 0x240);
AT(Player, anim, 0x254);
AT(Player, button, 0x26C);
AT(Player, crate, 0x270);
AT(Player, dead, 0x27C);
SIZE(Player, 0x294);
extern Player* D_8007A7A8; /* (always D_800B8248) */
extern Player D_800B8248;
extern Process* D_800B84DC; /* his */
void func_80042FA0(s32 who, SVec* at, s32 around);
void func_80043458(void);
s32 func_80043600(void);
#define FALLS_DOWN 0
#define FALLS_TOO_FAR 2 /* he dies, the camera does not follow him any more */
#define FALLS_DOWN_HARD 3 /* he has come down, and has to get up */
#define DEATH_HEALTH 0
#define DEATH_FALL 1
#define DEATH_DEPTH 2
#define DEATH_PIECES 3
#define DEATH_FAILED 4 /* he lives, but the mission has failed */
#define DEATH_OVER 5   /* that has been told */
#define STICK_FORWARD 1
#define STICK_BACK 2
#define STICK_RIGHT 4 /* (these two the other way round when he swims) */
#define STICK_LEFT 8
/* (mode) */
#define PLAYER_WAITS 0
#define PLAYER_PLAYS 1
#define PLAYER_ENDS 2
#define PLAYER_FADES 3 /* the picture gets dark, and he is somewhere else then */
#define PLAYER_GOES 4  /* that is to begin */

/* his weapons: 1 is the lightsaber */
typedef struct {
    /* 0x00 */ s32 bone;   /* the kind of the one that is to be seen then; shots come from there */
    /* 0x04 */ PlayerAnims* anims;
    /* 0x08 */ s32 shoots; /* one more */
    /* 0x0C */ s32 wait;   /* after a shot */
    /* 0x10 */ s32 shot;   /* SHOT_ */
    /* 0x14 */ s32 aims;   /* it does by itself: 1: up and down, 2: to the sides, too */
} PlayerWeapon; /* size = 0x18 */
#define WEAPON_SABER 1
extern PlayerWeapon D_8007A258[12];
/* what each has at the start */
typedef struct {
    s32 weapon, ammo;
} FirstWeapon;
extern FirstWeapon D_8007A748[4];

/* what the buttons are for (pad.c) */
#define ACTION_ATTACK 1
#define ACTION_JUMP 2
#define ACTION_USE 4
#define ACTION_SIDESTEP 8
#define ACTION_RUN 0x10
#define ACTION_FORCE 0x20
#define ACTION_LAST_WEAPON 0x40
#define ACTION_NEXT_WEAPON 0x80
extern s32 D_80086814, D_80086374; /* those that are down; those that were let go in this frame */

#endif
