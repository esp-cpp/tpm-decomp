#ifndef MUSIC_H
#define MUSIC_H

#include "file.h"
#include "snd.h"

/* What plays from the disc while the game runs: music (FILE.002, stereo) and speech (FILE.001, one channel), both in the
 * SPU's own format. The drive reads one of the two at a time, each into a ring of its own in RAM. In the SPU's
 * memory there are five buffers of twice 512 bytes, which five voices play round and round: at each half's end the SPU
 * interrupts, and the half that was just played gets what comes next in the ring (or silence).
 *
 * A piece of music can follow another, or its own end, without a gap: what comes next is in the ring already, right
 * behind it. Then the second of the two MusicStreams fades in from there while the first fades out.
 *
 * Positions count all bytes ever read; the ring's size is a power of two, the place in it is the rest. Music has 2 KB
 * (a sector) for the left voice and 2 KB for the right one in turn, positions are the left's. */

/* what plays */
typedef struct {
    /* 0x00 */ s32 state; /* MUSIC_ */
    /* 0x04 */ s32 volume;
    /* 0x08 */ s32 at;    /* up to here it has been sent to the SPU */
    /* 0x0C */ u32 left[2], right[2]; /* its buffers in the SPU's memory: the halves (speech: only the left) */
} MusicStream; /* size = 0x1C */
#define MUSIC_PLAYS 1
#define MUSIC_FADES_IN 2
#define MUSIC_FADES_OUT 4
#define NOWHERE 0x7FFFF000 /* a position, if there is nothing */
extern MusicStream D_8009A9C0[3];
#define SPEECH 2         /* the third one */
#define SPEECH_VOICE 4   /* (the music's are 0 to 3: left, right, left, right) */
extern s32 D_80077AF8;   /* which of the two has the music */
extern s32 D_80077AF0;   /* the music's volume */
extern s32 D_800A2EA0;   /* the volume of it all; 0: the streams stand still */
extern s32 D_80077AE8;   /* it is to go down */
extern s32 D_8009AA18;   /* music has been read up to here, */
extern s32 D_8009AA1C;   /* speech */
extern s32 D_8009AA20;   /* where the piece that plays ends, */
extern s32 D_800A2E9C;   /* and the next one */
extern s32 D_8009AA24;   /* the piece starts again from here (0: from its beginning), */
extern s32 D_8009AA28;   /* and is this long */
extern s32 D_8009AA2C;
extern s32 D_8009AE90;   /* it does start again */
extern s32 D_800B2EB0;   /* its first sector has yet to come (that tells where it starts again); its length by the file */
extern s32 D_8009AE88;   /* the piece of music that is to play; -1: none, */
extern s32 D_800A2E94;   /* and what is to play when there is none (-1) */
extern s32 D_800A2E98;   /* the piece that comes next; -1 */
extern s32 D_80077AE4;   /* no music is to start */
extern s32 D_8009A9B0;   /* the speech is all read */
extern s32 D_8009AE8C;   /* its volume, in quarters */
extern u8 D_8009AE94[0x8000];  /* speech's ring, */
extern u8 D_800A2EB0[0x10000]; /* the music's */

/* the drive: what it reads, the music [0] or speech [1] */
typedef struct {
    /* 0x00 */ u8* ring;
    /* 0x04 */ s32 size;
    /* 0x08 */ s32* read;   /* the positions: up to here, */
    /* 0x0C */ s32* played; /* and from here on it is still needed */
    /* 0x10 */ CdlLOC at;    /* the sector it is to read */
    /* 0x14 */ CdlLOC again; /* the one before that where it goes on after the last */
    /* 0x18 */ CdlLOC end;   /* the last */
} DiscStream; /* size = 0x1C */
extern DiscStream D_800B2ED4[2];
extern s32 D_800B2EB4;   /* which one it is */
extern s32 D_80077B14;   /* DISC_ */
#define DISC_MUSIC 1     /* wanted: the music, */
#define DISC_SPEECH 2    /* speech */
#define DISC_WANTS(N) ((N) + 1)
#define DISC_FULL 4      /* no room in the ring: what comes is not taken */
#define DISC_READS 8
#define DISC_FOLLOWS 0x10 /* another piece (or this one again) is being read behind the one that plays */
#define DISC_20 0x20
#define DISC_SPEECH_STARTS 0x80
extern s32 D_80077B10;   /* at the next sector that is not the right one the drive is told again where to read */
extern s32 D_80077B18;   /* frames since the last sector that was right */
/* a position's four bytes at once, and the sector so many after it */
#define LOC(POS) (*(s32*)&(POS))
#define LOC_ADD(POS, N) CdIntToPos(CdPosToInt(&(POS)) + (N), &(POS))

void func_80013218(s32 stream);  /* a stream's volume to its voices */
void func_800131C8(void);        /* the music fades out, and no other starts */
void func_80013734(s32 which);   /* the last sector has been read */
void func_8001389C(void);        /* the next piece, behind the one that plays */
void func_80014640(void);        /* speech from the start of its ring */
void func_80014864(s32 which, s32* header);
void func_80014A54(s32 state);
void func_80014AD0(void);
void func_80014D34(void);
void func_80014D74(s32 event);

#endif
