#ifndef SND_H
#define SND_H

#include "common.h"

/* The 24 SPU voices as the game sees them (g_SndChannels). A sound may follow something that moves: its position is
 * read from there until the sound is over or too far away. */
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 id; /* -1: none */
    /* 0x08 */ s32 flags;
    /* 0x0C */ s32 voice;
    /* 0x10 */ s32 volume;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ u32 range; /* heard up to here */
    /* 0x1C */ u32 distance;
    /* 0x20 */ s16 x, y, z;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s16* owner; /* told when the sound is over: -1 */
    /* 0x30 */ s16* source; /* what it follows: x, y, z */
} SndChannel; /* size = 0x34 */

#define SND_FIXED 0x20      /* stays where it started */
#define SND_LOOPS 0x40000 /* goes on after its voice is done */

/* who hears them */
typedef struct {
    /* 0x00 */ s16* source;
    /* 0x04 */ s16 x, y, z;
    /* 0x0C */ void* unkC;
} SndListener;

extern SndChannel D_800B70C0[24];
extern SndListener D_800B7024;
extern u32 D_80098CB8; /* a bit for each voice that is done */

s32 func_8001289C(s32 voice);
s32 func_8002E984(s32 voice);
void func_8002E3C8(s32 voice);
void func_8002E42C(SndChannel* ch);
s32 func_8002E718(s32 voice, s32 moved);
void func_8002E88C(s32 voice, s16* at, s16* listener);
s32 SquareRoot0(s32 n);

/* a sound of the level's, or one made up for a call */
typedef struct {
    /* 0x0 */ s32 id;
    /* 0x4 */ u16 track; /* (music) */
    /* 0x6 */ s16 volume;
    /* 0x8 */ s32 flags;
    /* 0xC */ s32 range;
} SoundDef; /* size = 0x10 */
#define SND_FADES 2         /* louder the nearer it is */
#define SND_SPEECH 8        /* (streams, from the disc) */
#define SND_MUSIC 0x400
#define SND_OWN_VOLUME 0x800
#define SND_ONCE 0x1200     /* not if it plays already */
#define SND_FREE 0x80000    /* the channel is */
extern s32 D_8007A0F4;      /* sound is on */
extern u16 D_80077B3C;      /* the sounds' volume (options) */

#endif
