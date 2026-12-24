#ifndef GAME_H
#define GAME_H

#include "common.h"
#include "snd.h"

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
extern u8 page_[] __asm__("g_rv_page") __attribute__((aligned(4096))); /* (gte.h has it with its type) */
static inline void* ADDR24_(u32 at) { return at != 0 ? (void*)(at | ((u32)g_ram & 0xFF000000)) : NULL; }
#define ADDR24(WORD) ADDR24_((u32)(WORD) & 0xFFFFFF)
#define SCRATCH(OFFSET) ((void*)(page_ + 4096 + (OFFSET)))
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
    s16 x, y, w, h;
} Rect; /* (of VRAM) */
typedef struct {
    /* 0x00 */ s16 m[3][3];
    /* 0x12 */ u16 turn; /* (a piece of a skeleton that falls, func_8002F654) */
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
s32 func_80084ADC(s32 angle);             /* sine, cosine (4096: a whole turn) */
s32 func_80084AD8(s32 angle);
u32 func_8005DA0C(u32 color, s32 fade);   /* a color on its way to black (0..4096) */
void func_8005D970(u32 to, u32 from, s32 at); /* and one to another (0..256: the first): the GTE has it, func_8005DA3C gets it */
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
    /* 0x8 */ s16 what; /* -1: nothing; 0x8000: switched off */
    /* 0xA */ s16 radius;
} Trigger; /* size = 0xC */
/* where an actor comes from */
typedef struct {
    /* 0x00 */ s32 flags;
    /* 0x04 */ u8 unk4, unk5;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 speed; /* so far in a second */
    /* 0x0A */ s16 unkA, unkC, unkE, unk10;
    /* 0x12 */ s16 around; /* (an angle) */
    /* 0x14 */ s16 radius;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ u8 what;  /* its body's (8: 2) */
    /* 0x19 */ u8 skill; /* so hard the game must be */
    /* 0x1A */ s16 unk1A;
    /* what its script means with its numbers (0: nothing), in the level's lists: */
    /* 0x1C */ u8 emitters[4];
    /* 0x20 */ u8 triggers[4]; /* (from 1 on) */
    /* 0x24 */ u8 others[16];  /* spawns; from SPAWN_POINTS on: points of its way */
    /* 0x34 */ u8 shots[4];    /* kinds of shots (shot.h) */
    /* 0x38 */ u8 unk38[4];
    /* 0x3C */ u8 unk3C[4];
    /* 0x40 */ u8 script, kind; /* (their numbers in the level) */
    /* 0x42 */ s16 made; /* 1: its actor is there, 2: it was and is dead */
    /* 0x44 */ s16 x, y, z, unk4A;
    /* 0x4C */ void* actor;
    /* 0x50 */ u16 next[8]; /* when it is dead these spawns get SPAWN_ON */
    /* 0x60 */ s16 nextCount;
    /* 0x62 */ s16 wayCount;
    /* 0x64 */ SVec way[1]; /* the points it goes to, one after the other (wayCount) */
} Spawn;
AT(Spawn, speed, 0x8);
AT(Spawn, radius, 0x14);
AT(Spawn, emitters, 0x1C);
AT(Spawn, others, 0x24);
AT(Spawn, made, 0x42);
AT(Spawn, actor, 0x4C);
AT(Spawn, shots, 0x34);
AT(Spawn, nextCount, 0x60);
AT(Spawn, wayCount, 0x62);
AT(Spawn, way, 0x64);
#define SPAWN_ON 1 /* (flags) its actor comes when the player is near */
#define SPAWN_POINTS 12
/* one of a level's sixteen cameras (object2.c) */
typedef struct {
    /* 0x0 */ s32 flags; /* CAMERA_ */
    /* 0x4 */ s16 up, around; /* angles */
    /* 0x8 */ s16 x, y, z, unkE; /* from what it looks at, or in the level */
} LevelCamera; /* size = 0x10 */
#define CAMERA_STANDS 1        /* it has a place in the level, and looks at the player; */
#define CAMERA_STANDS_TURNED 8 /* it does not even do that; */
#define CAMERA_FOLLOWS 2       /* it goes with him, but does not turn as he does */
#define CAMERA_JUMPS 4         /* it is there at once */
#define CAMERA_FAST 0x10
typedef struct {
    /* 0x000 */ u32* modelPoints; /* all models': ModelPart.points, */
    /* 0x004 */ u32* modelFaces;  /* and .firstFace */
    /* 0x008 */ s32 unk8;
    /* 0x00C */ void* unkC;
    /* 0x010 */ void* unk10;
    /* 0x014 */ void* unk14; /* the world (load.c) */
    /* 0x018 */ s32 unk18;
    /* 0x01C */ void** unk1C;
    /* 0x020 */ s32 unk20;
    /* 0x024 */ void** unk24;
    /* 0x028 */ s32 who;       /* is played (Player.who); he begins at cameraAt, turned as unk34 */
    /* 0x02C */ SVec cameraAt; /* the first camera: what it looks at, */
    /* 0x034 */ SVec unk34;
    /* 0x03C */ SVec cameraFrom; /* from where, */
    /* 0x044 */ SVec cameraTurn; /* and how it is turned */
    /* 0x04C */ LevelCamera cameras[16];
    /* 0x14C */ s32 spawnCount;
    /* 0x150 */ Spawn** spawns;
    /* 0x154 */ s32 time;
    /* 0x158 */ s32 triggerCount;
    /* 0x15C */ Trigger* triggers;
    /* 0x160 */ s32 soundCount;
    /* 0x164 */ SoundDef* sounds;
    /* 0x168 */ s32 unk168[17];
    /* 0x1AC */ u16* soundIds;
    /* 0x1B0 */ s32 emitterCount;
    /* 0x1B4 */ Emitter* emitters;
} Level;
AT(Level, unk18, 0x18);
AT(Level, cameras, 0x4C);
AT(Level, spawnCount, 0x14C);
AT(Level, soundIds, 0x1AC);
AT(Level, emitterCount, 0x1B0);
/* the camera, or who is played: sounds are heard from there, triggers set off */
typedef struct {
    /* 0x00 */ s32 mode;    /* 0: it turns with what it looks at, 1: it does not, 2: nor is `offset` turned as it is */
    /* 0x04 */ SVec offset; /* from `at` */
    /* 0x0C */ s16 at[4];
    /* 0x14 */ s16 x, y, z, unk1A;
    /* 0x1C */ s16 unk1C[4]; /* its angles: up and down, around */
} Viewer;
extern Viewer* D_8007A08C;
extern Level* D_8009A9A0;
extern s32 D_800B6AD4; /* its number */
extern s32 D_800B7780; /* a frame's time, 4096: a second */

/* a face of the level's, or of a crate's, and how far a point is from it (func_8002D58C) */
typedef struct {
    /* 0x00 */ u32 face;     /* where its FACE_ flags are (24 bits); 0: none */
    /* 0x04 */ s32 thing;    /* whose face it is, if it can move; 0: nobody's */
    /* 0x08 */ SVec normal;  /* (4096 long) */
    /* 0x10 */ SVec corner;  /* the face's first */
    /* 0x18 */ s32 distance; /* (negative: the face is below the point) */
    /* 0x1C */ s32 size;     /* that without its sign */
    /* 0x20 */ s32 below, nearest; /* the distance of the nearest face below, and of the nearest one */
    /* 0x28 */ s32 crate;    /* (func_8002D58C does not set it) */
} FaceHit; /* size = 0x2C */
AT(FaceHit, crate, 0x28);
#define FAR_AWAY 0x7FFFFFFF /* a distance, if there is no face */
#define FACE_FLAGS(FACE) (*(u32*)ADDR24(FACE))
/* what is behind its address (more follows) */
typedef struct {
    /* 0x0 */ u32 flags;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ s32 blocks;           /* FACE_BUTTON: what it does (func_8002D470) */
    /* 0xC */ u8 speed, direction;  /* FACE_BELT */
} Face;
#define FACE_FALL 2        /* he falls there; */
#define FACE_NO_STAND 3    /* whoever comes down on it falls on; */
#define FACE_NO_WAY 4      /* nobody jumps there */
#define FACE_SLIDES 0x10   /* one slides down, */
#define FACE_JUMP 0x20     /* a wall he jumps back from */
#define FACE_WATER 0x40    /* or swims over it, */
#define FACE_WATER_END 0x2000 /* and falls when he gets here */
#define FACE_CRATE 0x80
#define FACE_HOLD 0x200     /* one can hold on to its edges (func_80057738) */
#define FACE_TWO_SIDES 0x800 /* one cannot walk through it from behind, either */
#define FACE_BELT 0x1000   /* the ground moves */
#define FACE_BUTTON 0x40000
#define FACE_MOVES 0x80000
#define FACE_GROUND(FLAGS) (((FLAGS) >> 26) & 15) /* what it is made of */

/* ---- animation ---- */
typedef struct {
    /* 0x0 */ u8 bones, unk1;
    /* 0x2 */ u8 speed;
    /* 0x3 */ u8 groups;  /* (bits) in the bones of these it goes before others (AnimTrack.unk3, not unk2) */
    /* 0x4 */ u32 moves;  /* a bit for each bone it has keys for */
    /* 0x8 */ u8 unk8[2];
    /* 0xA */ s16 length; /* keys */
    /* 0xC */ u16 keys[1]; /* for each of those bones: where its AnimKeys are, in words from the AnimSeq's begin on (func_80059084) */
} AnimSeq;
/* what a bone does: the first two are what it has at time 0, a place and angles (or all the time, if ANIM_PLACES or
 * ANIM_ANGLES is not set); then come the others, places or angles, or one of both for each time (if both are set) */
typedef struct {
    /* 0x0 */ u8 time; /* of the first: how many times there are (ANIM_HOLDS), of the second: ANIM_ */
    /* 0x1 */ s8 x, y, z; /* a place (4), or angles (16) */
} AnimKey;
#define ANIM_HOLDS 0x80  /* it stays as it is at the last one, and does not go back to the first */
#define ANIM_PLACES 0x40
#define ANIM_ANGLES 0x80
/* An animation's sounds: what is to start or stop at a key it has just passed. */
typedef struct {
    /* 0x00 */ s32 key;
    /* 0x04 */ s32 what;  /* 1: stop, 2: start */
    /* 0x08 */ s32 sound[2];
    /* 0x10 */ s32 flags;
    /* 0x14 */ s32 unk14[2];
} AnimSound; /* size = 0x1C */
/* one of the animations a kind of body has, */
typedef struct {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 blend; /* the time it takes to come up from another one (4096: a second) */
    /* 0x04 */ s32 from, key, marks; /* the track's (bytes) */
    /* 0x10 */ s32 what;  /* what it is for (func_8002B8FC) */
    /* 0x14 */ s32 count;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ AnimSound* sounds;
    /* 0x20 */ AnimSeq* anim;
} AnimSounds; /* size = 0x24 */
SIZE(AnimSounds, 0x24);
/* four of a skeleton's animations play at a time, mixed */
typedef struct {
    /* 0x00 */ u16 flags; /* TRACK_ */
    /* 0x02 */ u8 unk2, unk3; /* who goes before whom (AnimSeq.groups): the higher one */
    /* 0x04 */ s16 blend; /* 0..0x1000 */
    /* 0x06 */ u8 speed;
    /* 0x07 */ u8 marks;  /* MARK_ */
    /* 0x08 */ s32 state[7]; /* (bytes) for each bone: how many keys it has passed */
    /* 0x24 */ s32 time;  /* in keys, 20.12 */
    /* 0x28 */ s32 last;  /* a frame ago */
    /* 0x2C */ AnimSeq* anim;
    /* 0x30 */ u8 from, key; /* keys: where it starts again; the one to tell when it has passed */
    /* 0x32 */ s16 blendSpeed;
} AnimTrack; /* size = 0x34 */
SIZE(AnimTrack, 0x34);
#define TRACK_PLAYS 1
#define TRACK_SHOWS 2
#define TRACK_FADES_IN 4
#define TRACK_FADES_OUT 8
#define TRACK_STOPS 0x10     /* time does not go on */
#define TRACK_ENDS 0x20      /* at the end: it goes, */
#define TRACK_STAYS 0x40     /* stays there, */
#define TRACK_FADES_AT_END 0x80
#define TRACK_KEPT 0x100     /* (nobody else gets it) */
#define TRACK_HOLDS 0x200
#define MARK_HOLD 1          /* the same for the animation as it plays now */
#define MARK_STOP 2
#define MARK_FROM 4
#define MARK_KEY 8           /* tell when `key` has passed: */
#define MARK_ENDED 0x10
#define MARK_PASSED 0x20
typedef struct {
    /* 0x00 */ s32 paused;
    /* 0x04 */ struct Skeleton* skeleton;
    /* 0x08 */ AnimTrack tracks[4];
} AnimState;

/* ---- what an actor looks like: a model's parts, each with a matrix ---- */
typedef struct {
    /* 0x00 */ u16 points;       /* its first one, in Level.modelPoints (words) */
    /* 0x02 */ u8 pointCount;
    /* 0x03 */ s8 at;            /* the number its first point has for the faces; PART_GOES_ON: and the next part, too */
    /* 0x04 */ u16 firstFace;    /* (in Level.modelFaces, words) */
    /* 0x06 */ u8 faces, quads;  /* all of them, and those with four corners */
    /* 0x08 */ SVec center;      /* (pad: not 0: it is shiny, and what it mirrors is this texture (* 8)) */
    /* 0x10 */ s16 unk10[3];
    /* 0x16 */ s16 radius;
} ModelPart; /* size = 0x18 */
#define PART_GOES_ON -0x80
SIZE(ModelPart, 0x18);
typedef struct {
    /* 0x00 */ u8 unk0, groups; /* (AnimSeq.groups) */
    /* 0x02 */ u8 kind;
    /* 0x03 */ s8 children, unk4;
    /* 0x05 */ s8 child, next; /* the first bone that hangs on this one, and the next one on the same; -1: none */
    /* 0x07 */ s8 part; /* -1: nothing is drawn */
    /* 0x08 */ SVec place;  /* on the one it hangs on, */
    /* 0x10 */ SVec angles; /* and how it is turned, when it does not move */
} ModelBone; /* size = 0x18 */
SIZE(ModelBone, 0x18);
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ ModelPart* parts;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 boneCount;
    /* 0x10 */ ModelBone* bones;
    /* 0x14 */ s16 radius, unk16[12];
    /* 0x2E */ u16 flags; /* 1: it explodes */
} Model;
AT(Model, flags, 0x2E);
struct Body;
typedef struct Skeleton {
    /* 0x00 */ u32 model; /* (24 bits; the top byte: 1, it has bones) */
    /* 0x04 */ AnimState* anim;
    /* 0x08 */ Matrix* bones;
    /* 0x0C */ void* unkC;
    /* 0x10 */ s32 flags;  /* a bit for each bone that is not drawn; SKEL_ */
    /* 0x14 */ s32 hidden; /* and these */
    /* 0x18 */ s32 drawn;
    /* 0x1C */ struct Body* body;
    /* 0x20 */ s16 scale, unk22;
} Skeleton; /* size = 0x24 */
#define SKEL_IN_PIECES 0x80000000 /* it has come apart, */
#define SKEL_FALLS 0x40000000     /* and the pieces still fall */
/* what a body is made from, in the level's file (load.c's ActorKind) */
typedef struct {
    /* 0x00 */ char name[36]; /* its file's (it is not known how much of this the name has) */
    /* 0x24 */ s16 scale, unk26;
    /* 0x28 */ s16 radius, height;
    /* 0x2C */ s16 x, y, z; /* where the model is drawn, from the body's place */
    /* 0x32 */ s16 unk32;
    /* 0x34 */ u8 bones[4]; /* (Actor.bones) */
    /* 0x38 */ s16 unk38;
    /* 0x3A */ s16 animCount;
    /* 0x3C */ AnimSounds* anims;
    /* 0x40 */ Model model;
} BodyKind;
AT(BodyKind, animCount, 0x3A);
AT(BodyKind, model, 0x40);
/* All that moves and can be touched: who is played, the others, what lies about, shots (body.c). It is an upright
 * cylinder from its place on, radius and height; or a ball, without a model. */
typedef struct Body {
    /* 0x00 */ Skeleton* skeleton;
    /* 0x04 */ BodyKind* kind;   /* or BODY_BALL; NULL: nothing yet */
    /* 0x08 */ s16 reach;        /* the radius of the part that hits, if it is not the model's */
    /* 0x0A */ s16 anim;         /* which one of its kind's plays, */
    /* 0x0C */ s16 track;        /* and on which track (-1: none), */
    /* 0x0E */ s16 track2;       /* another at the same time, that ends: anim2, */
    /* 0x10 */ s16 lastTrack;    /* and the one that fades out */
    /* 0x12 */ s16 sound;        /* the one its animations make; -1: none */
    /* 0x14 */ s16 halo;         /* (effects.c) -1: none */
    /* 0x16 */ s16 bumps;        /* it can walk into others (func_8002BF64) */
    /* 0x18 */ s16 lastX, lastY, lastZ, unk1E; /* a frame ago */
    /* 0x20 */ s16 x, y, z, unk26;
    /* 0x28 */ s32 flags;        /* BODY_ */
    /* 0x2C */ s32 side;         /* it does not touch those that are this (`what`), */
    /* 0x30 */ s32 weapon;       /* what it does to others (Touch); 0x29 on: a line of D_8007AC4C */
    /* 0x34 */ s32 what;         /* and what it is: BODY_ */
    /* 0x38 */ struct Process* process; /* what is told when something touches it */
    /* 0x3C */ s32 unk3C;        /* what blow it strikes in this frame, 1 and more (which animation is good against it); 0: none */
    /* 0x40 */ s32 weight;
    /* 0x44 */ SVec lastAngles;
    /* 0x4C */ SVec angles;
    /* 0x54 */ SVec push;        /* the direction, of what the Force throws */
    /* 0x5C */ s32 anim2;
    /* 0x60 */ s16 radius, height;
    /* 0x64 */ struct Actor* actor; /* (or a Shot: SHOT_OF) */
    /* 0x68 */ s16 scaleX, scaleY, scaleZ;
    /* 0x6E */ u16 boltsTo; /* lightning (effects.c): a bit for each; 0x8000 */
    /* 0x70 */ s16 offsetX, offsetY, offsetZ; /* (its kind's) */
    /* 0x76 */ u16 boltsFrom;
    /* 0x78 */ s8 part;          /* the bone that hits (a sword); 0: none */
    /* 0x79 */ s8 partWhat;      /* and what that is (TOUCH_) */
    /* 0x7A */ s8 bumped;        /* it could walk into others the last time, */
    /* 0x7C */ struct Body* bumpedInto; /* and has */
    /* 0x80 */ s32 unk80;
    /* 0x84 */ struct Body* target; /* whom it is meant for (a shot, a blow) */
} Body; /* size = 0x88 */
AT(Body, x, 0x20);
AT(Body, push, 0x54);
AT(Body, radius, 0x60);
AT(Body, height, 0x62);
AT(Body, actor, 0x64);
AT(Body, boltsTo, 0x6E);
AT(Body, boltsFrom, 0x76);
AT(Body, bumpedInto, 0x7C);
SIZE(Body, 0x88);
#define BODY_BALL ((BodyKind*)1)
#define BODY_THERE 1           /* (flags) */
#define BODY_TAKEN 8           /* somebody has picked it up */
#define BODY_FLICKERS 0x40
#define BODY_GOES_ON 0x80      /* its animations do, when the game stands still */
#define BODY_PLAYER 1          /* (what) those from here */
#define BODY_WALKS_END 10      /* to here walk; then comes what can be picked up; */
#define BODY_CRATE 16
#define BODY_BUMP 31           /* (Touch only) somebody walks into somebody */
#define BODY_SHOT 32           /* those from here to BODY_SHOTS_END do not touch each other, */
#define BODY_FORCE 34          /* but the Force moves shots */
#define BODY_EXPLOSION 35      /* (Touch only) */
#define BODY_SHOTS_END 40
#define TOUCH_DEFENCE 28       /* (partWhat) a lightsaber that is held against others, */
#define TOUCH_BLOW 33          /* a blow, */
#define TOUCH_BLOW_2 37        /* and another kind of blow (it sounds different when a lightsaber stops it: func_8003FF14) */
/* a list of things of one size, of which there are only so many (hud.c): they stay where they are; what is free has -1
 * as its link */
typedef struct ListNode {
    struct ListNode* next; /* (and then the thing) */
} ListNode;
typedef struct {
    /* 0x00 */ s32 self;   /* its address; a copy (func_8004E44C) has that negative */
    /* 0x04 */ ListNode* first;
    /* 0x08 */ ListNode* at; /* where one is that goes through it (func_8004E50C) */
    /* 0x0C */ s32 size, count;
    /* 0x14 */ s32 unk14;
} List; /* size = 0x18 */
/* somebody is touched: what the one who is told can read */
typedef struct {
    /* 0x00 */ Body* by;
    /* 0x04 */ Body* who;  /* the one who is told */
    /* 0x08 */ s32 what;   /* touches him (Body) */
    /* 0x0C */ s32 byPart; /* the part that hits does (what: partWhat), */
    /* 0x10 */ s32 part;   /* and where he is touched is his such part */
    /* 0x14 */ s32 weapon; /* (Body) */
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s16 x, y, z, unk22; /* BODY_BUMP: so far in a second */
    /* 0x24 */ s32 force;  /* BODY_EXPLOSION */
} Touch; /* size = 0x28 */
extern Touch D_800B77C4; /* what those are told who touch each other */

/* a heap of the game's own: 56 KB for small things */
void* func_80011CFC(s32 size);
void* func_80011CB4(s32 size); /* (zeros) */
void func_80011DC4(void* p);

void func_8008470C(void* to, s32 byte, s32 n); /* memset */
s32 rand(void);
/* a second generator, in the original a few instructions that kept its state in LO */
extern u32 D_8005B678;
#define RND_START(R) ((R) = D_8005B678 * 0x731)
#define RND_NEXT(R) ((R) = ((R) + 0x6437) * 0x731)
#define RND_END(R) (D_8005B678 = (R))

#endif
