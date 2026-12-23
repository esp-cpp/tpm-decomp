#include "common.h"
#include "file.h"
#include "snd.h"
#include "music.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80013218);
#else
/* a stream's volume to its two voices, the left and the right one */
extern u8 D_80077B41; /* stereo: a voice for each side; 0: both on both (options) */
void func_80013218(s32 stream) {
    SpuVoiceAttr attr;
    s32 volume = D_8009A9C0[stream].volume;
    attr.voice = 1 << (stream * 2);
    attr.mask = SPU_VOICE_ALL;
    attr.volmode.left = 0;
    attr.volmode.right = 0;
    attr.volume.left = volume;
    attr.volume.right = D_80077B41 ? 0 : volume;
    SpuSetVoiceAttr(&attr);
    volume = D_8009A9C0[stream].volume;
    attr.voice = 1 << (stream * 2 + 1);
    attr.mask = SPU_VOICE_ALL;
    attr.volmode.left = 0;
    attr.volmode.right = 0;
    attr.volume.right = volume;
    attr.volume.left = D_80077B41 ? 0 : volume;
    SpuSetVoiceAttr(&attr);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80013314);
#else
void func_8001337C(s32 id);
void func_80013408(s32 id);
/* music may start again (func_800131C8) */
void func_80013314(void) {
    D_80077AE4 = 0;
    if (D_80077AE8 == 0) {
        if (D_8009AE88 >= 0) {
            func_8001337C(D_8009AE88);
        } else if (D_800A2E94 >= 0) {
            func_80013408(D_800A2E94);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_8001337C);
#else
void func_80013490(s32 id);
/* the music of the two fades out, and there is nothing behind it */
static void music_ends(void) {
    D_80077B14 &= ~DISC_MUSIC;
    D_8009A9C0[D_80077AF8].state |= MUSIC_FADES_OUT;
}
/* a piece of music, once; -1: back to the one that plays when there is no other */
void func_8001337C(s32 id) {
    if (id >= 0) {
        func_80013490(id);
    } else if (D_800A2E94 >= 0) {
        func_80013490(D_800A2E94);
    } else {
        music_ends();
    }
    D_8009AE88 = id;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80013408);
#else
/* the piece that plays when there is no other (-1: none) */
void func_80013408(s32 id) {
    if (D_8009AE88 < 0) {
        if (id >= 0) {
            func_80013490(id);
        } else {
            music_ends();
        }
    }
    D_800A2E94 = id;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80013490);
#else
#define PIECE_TAIL 0x5000 /* a piece's file is longer than the piece by its first sector and what it fades out with */
/* a piece starts now, or, if there is one already, as soon as it can be read behind it */
void func_80013490(s32 id) {
    if (D_80077AE4 == 0) {
        if (D_80077B14 & DISC_MUSIC) {
            D_800A2E98 = id;
        } else {
            StreamEntry* e = &g_StreamTable002[id];
            D_8009A9C0[0].state = MUSIC_PLAYS;
            D_80077B14 |= DISC_MUSIC;
            D_8009AA18 = 0;
            D_8009A9C0[0].at = 0;
            D_800B2ED4[0].read = &D_8009AA18;
            D_80077AF8 = 0;
            D_800B2ED4[0].played = &D_8009A9C0[0].at;
            D_8009A9C0[0].volume = D_80077AF0;
            D_800B2ED4[0].at = e->pos;
            D_800B2ED4[0].again = e->pos;
            D_800B2ED4[0].end = e->pos;
            D_800B2EB0 = e->size - PIECE_TAIL;
            LOC_ADD(D_800B2ED4[0].at, -1);
            D_80077B14 |= DISC_MUSIC;
            func_80013218(D_80077AF8);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_8001359C);
#else
extern u16 D_80077B3A; /* the music's volume (options) */
#define VOLUME_MOST 14592
/* the volumes, each frame: all of it fades in or out, the music's is the options' */
void func_8001359C(void) {
    SpuCommonAttr attr;
    s32 i;
    D_80077AF0 = (D_80077B3A * VOLUME_MOST >> 8) + 1;
    if (D_800A2EA0 != VOLUME_MOST) {
        if (D_80077AE8 != 0) {
            D_800A2EA0 -= 1024;
            if (D_800A2EA0 < 0) {
                D_800A2EA0 = 0;
            }
        } else {
            D_800A2EA0 += 1024;
            if (D_800A2EA0 > VOLUME_MOST) {
                D_800A2EA0 = VOLUME_MOST;
            }
        }
        attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
        attr.volume.left = D_800A2EA0;
        attr.volume.right = D_800A2EA0;
        SpuSetCommonAttr(&attr);
    }
    if (!(D_8009A9C0[0].state & (MUSIC_FADES_IN | MUSIC_FADES_OUT)) && !(D_8009A9C0[1].state & (MUSIC_FADES_IN | MUSIC_FADES_OUT))) {
        for (i = 0; i < 2; i++) {
            if (D_8009A9C0[i].volume != 0 && D_8009A9C0[i].volume != D_80077AF0) {
                D_8009A9C0[i].volume = D_80077AF0;
                func_80013218(i);
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_800136C8);
#else
extern s32* D_80077AE0;   /* told when speech is over: -1 */
extern s32 D_800A2EA4[3]; /* how many halves of silence in a row a stream has had: 2, it is not heard any more */
/* the streams, each frame */
void func_800136C8(void) {
    if (D_80077AE0 != NULL && *D_80077AE0 >= 0 && D_8009A9B0 != 0 && D_800A2EA4[SPEECH] == 2) {
        *D_80077AE0 = -1;
        D_80077AE0 = NULL;
    }
    func_80014AD0();
    func_8001359C();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80013734);
#else
/* The last sector has been read. Speech: that is all. Music: the piece again, if it is one that starts again, or the
 * one that plays when there is no other */
void func_80013734(s32 which) {
    if (which != 0) {
        D_8009A9B0 = 1;
        D_80077B14 &= ~DISC_SPEECH;
    } else if (D_8009AE90 == 0) {
        if (D_800A2E94 >= 0) {
            D_8009AE88 = -1;
            D_800A2E98 = D_800A2E94;
            func_8001389C();
        } else {
            func_800131C8();
        }
    } else {
        MusicStream* m = &D_8009A9C0[D_80077AF8];
        D_80077B14 |= DISC_FOLLOWS | DISC_FULL;
        D_800B2ED4[0].at = D_800B2ED4[0].again;
        D_800A2E9C = D_8009AA18 + D_8009AA28 - (D_8009AA24 & ~2047);
        if (m->at == NOWHERE) {
            m->at = D_8009AA18 + ((D_8009AA24 & 2047) / 512 * 512);
            D_8009AA20 = D_800A2E9C;
        } else {
            m = &D_8009A9C0[D_80077AF8 ^ 1];
            m->at = D_8009AA18 + ((D_8009AA24 & 2047) / 512 * 512);
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_8001389C);
#else
void func_8001389C(void) {
    StreamEntry* e = &g_StreamTable002[D_800A2E98];
    D_800B2ED4[0].at = e->pos;
    D_800B2ED4[0].again = e->pos;
    D_800B2ED4[0].end = e->pos;
    D_800B2EB0 = e->size - PIECE_TAIL;
    LOC_ADD(D_800B2ED4[0].at, -1);
    D_800A2E9C = 0x7FFFFFFF;
    D_800A2E98 = -1;
    D_80077B14 |= DISC_FOLLOWS;
    D_8009AA18 &= ~4095;
    D_8009AA20 = D_8009AA18 - 0x4000;
    D_8009A9C0[D_80077AF8 ^ 1].at = D_8009AA18;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_8001398C);
#else
#define HALF 512         /* bytes: 32 of the SPU's blocks of 16. A block's second byte: */
#define BLOCK_ENDS 3     /* after it the voice goes on where it started */
extern u32 D_80077B00[2]; /* where the SPU is to interrupt: the first music voice's halves */
extern s32 D_80077AFC;    /* how fast the music fades, of 4096 */
extern s32 D_80077AEC;    /* speech's volume */
extern s32 D_8009AA14;    /* which half is written next */
extern u8 D_8009AA30[2][HALF]; /* silence, for each half */
void func_80014054(u32 to, u8* from, s32 bytes, s32* at);
void func_80014094(void);
void SpuSetIRQAddr(u32 at);
/* a half's blocks, before they are sent: none ends, but the second half's last one */
static void set_block_flags(u8* p) {
    s32 i;
    for (i = 0; i < HALF; i += 16) {
        p[i + 1] = 0;
    }
    if (D_8009AA14 != 0) {
        p[HALF - 16 + 1] = BLOCK_ENDS;
    }
}
/* The SPU's interrupt: a half has been played. The music's fading; then what to send, which goes one after the other
 * (func_80014094) */
void func_8001398C(void) {
    MusicStream* m;
    s32 i, n;
    SpuSetIRQAddr(D_80077B00[D_8009AA14]);
    for (i = 0; i < 2; i++) {
        m = &D_8009A9C0[i];
        if (m->state & (MUSIC_FADES_IN | MUSIC_FADES_OUT)) {
            s32 step = D_80077AFC * D_80077AF0 >> 12;
            if (m->state & MUSIC_FADES_IN) {
                m->volume += step;
                if (m->volume >= D_80077AF0) {
                    m->volume = D_80077AF0;
                    m->state &= ~MUSIC_FADES_IN;
                }
            } else {
                m->volume -= step;
                if (m->volume <= 0) { /* it is gone, the other one has the music */
                    m->volume = 0;
                    D_80077AF8 ^= 1;
                    D_800B2ED4[0].played = &D_8009A9C0[D_80077AF8].at;
                    m->state &= ~(MUSIC_PLAYS | MUSIC_FADES_OUT);
                    m->at = NOWHERE;
                    D_80077B14 &= ~DISC_FOLLOWS;
                }
            }
            func_80013218(i);
        }
    }
    for (i = 0, n = D_80077AF8; i < 2; i++, n ^= 1) {
        m = &D_8009A9C0[n];
        if (D_800A2EA0 != 0 && D_8009AA18 - m->at >= 0xA00 && (m->state & MUSIC_PLAYS)) {
            D_800A2EA4[n] = 0;
            if (D_8009AA20 - m->at < HALF) { /* the end: the other one takes over */
                MusicStream* next = &D_8009A9C0[n ^ 1];
                next->state = MUSIC_PLAYS | MUSIC_FADES_IN;
                next->volume = 0;
                D_8009AA20 = D_800A2E9C;
                D_80077B14 |= DISC_FOLLOWS;
                m->state |= MUSIC_FADES_OUT;
            }
            set_block_flags(&D_800A2EB0[m->at & 0xFFFF]);
            set_block_flags(&D_800A2EB0[(m->at + 2048) & 0xFFFF]);
            func_80014054(m->left[D_8009AA14], &D_800A2EB0[m->at & 0xFFFF], HALF, NULL);
            func_80014054(m->right[D_8009AA14], &D_800A2EB0[(m->at + 2048) & 0xFFFF], HALF, &m->at);
        } else if (D_800A2EA4[n] < 2) {
            D_800A2EA4[n]++;
            func_80014054(m->left[D_8009AA14], D_8009AA30[D_8009AA14 != 0], HALF, NULL);
            func_80014054(m->right[D_8009AA14], D_8009AA30[D_8009AA14 != 0], HALF, NULL);
        }
    }
    m = &D_8009A9C0[SPEECH];
    /* (speech starts with the first half) */
    if (D_800A2EA0 != 0 && D_8009AA1C - m->at >= HALF && (D_8009AA14 == 0 || (m->state & MUSIC_PLAYS))) {
        D_800A2EA4[SPEECH] = 0;
        set_block_flags(&D_8009AE94[m->at & 0x7FFF]);
        func_80014054(m->left[D_8009AA14], &D_8009AE94[m->at & 0x7FFF], HALF, &m->at);
        if (D_8009AE8C != 4 && D_8009AA14 != 0) {
            SpuVoiceAttr attr;
            s32 volume;
            D_8009AE8C++;
            volume = D_80077AEC * D_8009AE8C >> 2;
            attr.voice = 1 << SPEECH_VOICE;
            attr.mask = SPU_VOICE_ALL;
            attr.volmode.left = 0;
            attr.volmode.right = 0;
            attr.volume.left = volume;
            attr.volume.right = volume;
            SpuSetVoiceAttr(&attr);
        }
        m->state |= MUSIC_PLAYS;
    } else if (D_800A2EA4[SPEECH] < 2) {
        D_800A2EA4[SPEECH]++;
        if (m->state & MUSIC_PLAYS) {
            m->state &= ~MUSIC_PLAYS;
            m->at = (m->at + 1023) & ~1023;
        }
        func_80014054(m->left[D_8009AA14], D_8009AA30[D_8009AA14 != 0], HALF, NULL);
    }
    func_80014094();
    D_8009AA14 ^= 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80014000);
#else
/* into the SPU's memory */
void func_80014000(u32 to, void* from, s32 bytes) {
    SpuSetTransferMode(0);
    SpuSetTransferStartAddr(to);
    SpuRead(from, bytes);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80014054);
#else
typedef struct {
    /* 0x0 */ u8* from;
    /* 0x4 */ u32 to;    /* (the SPU's memory) */
    /* 0x8 */ s32 bytes;
    /* 0xC */ s32* at;   /* the position that is so much further then */
} Transfer; /* size = 0x10 */
extern Transfer D_8009AE30[5];
extern s32 D_8009AE84; /* so many of them, */
extern s32 D_8009AE80; /* and so many have been started */
/* one more to send */
void func_80014054(u32 to, u8* from, s32 bytes, s32* at) {
    s32 n = D_8009AE84;
    D_8009AE30[n].from = from;
    D_8009AE30[n].to = to;
    D_8009AE30[n].bytes = bytes;
    D_8009AE30[n].at = at;
    D_8009AE84 = n + 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80014094);
#else
#define SPU_RESET 3
void SpuSetIRQ(s32 on);
/* (also the callback of a transfer that is done) the next one; after the last the SPU may interrupt again */
void func_80014094(void) {
    if (D_8009AE80 != 0) {
        Transfer* t = &D_8009AE30[D_8009AE80 - 1];
        if (t->at != NULL) {
            *t->at += t->bytes;
            /* the music's: over the other voice's sector */
            if (t->at != &D_8009A9C0[SPEECH].at && (*t->at & 2047) == 0) {
                *t->at += 2048;
            }
        }
    }
    if (D_8009AE80 < D_8009AE84) {
        SpuSetTransferMode(0);
        SpuSetTransferStartAddr(D_8009AE30[D_8009AE80].to);
        SpuRead(D_8009AE30[D_8009AE80].from, D_8009AE30[D_8009AE80].bytes);
        D_8009AE80++;
    } else {
        SpuSetIRQ(SPU_RESET);
        D_8009AE84 = 0;
        D_8009AE80 = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_800141A4);
#else
#define BUFFERS_AT 0x1010 /* in the SPU's memory, up to 0x2410 (BANKS_AT) */
#define SPU_WAIT 1
extern u16 D_80077AF4; /* the streams' pitch: 22050 Hz */
void func_80014000(u32 to, void* from, s32 bytes);
s32 SpuIsTransferCompleted(s32 wait);
void SpuSetTransferCallback(void* f);
void SpuSetIRQCallback(void* f);
static void silence(u32* halves) {
    s32 i;
    for (i = 0; i < 2; i++) {
        func_80014000(halves[i], D_8009AA30[i], HALF);
        SpuIsTransferCompleted(SPU_WAIT);
    }
}
static void voice_plays_buffer(SpuVoiceAttr* attr, s32 voice, u32* halves) {
    attr->voice = 1 << voice;
    attr->mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_ADDR | SPU_VOICE_LOOP_ADDR;
    attr->volume.left = 0;
    attr->volume.right = 0;
    attr->pitch = D_80077AF4;
    attr->addr = halves[0];
    attr->loopAddr = halves[0];
    SpuSetVoiceAttr(attr);
}
/* The streams, to begin with: nothing to read, silence in the SPU's buffers, and the five voices start all at once:
 * from here on they play all the time, and at each half's end func_8001398C is called */
void func_800141A4(void) {
    SpuVoiceAttr attr;
    s32 i;
    D_8009A9B0 = 0;
    func_80014A54(0);
    D_800A2EA0 = 1;
    D_80077AE8 = 0;
    D_80077AF8 = 0;
    D_8009AE84 = 0;
    D_8009AE80 = 0;
    D_8009AA18 = NOWHERE;
    D_8009AA1C = NOWHERE;
    D_800A2E98 = -1;
    D_8009AA14 = 1;
    D_800A2EA4[2] = 0;
    D_800A2EA4[1] = 0;
    D_800A2EA4[0] = 0;
    for (i = 0; i < 3; i++) {
        D_8009A9C0[i].state = 0;
        D_8009A9C0[i].volume = 0;
        D_8009A9C0[i].at = NOWHERE;
    }
    D_8009A9C0[0].left[0] = BUFFERS_AT;
    D_8009A9C0[0].left[1] = BUFFERS_AT + HALF;
    D_8009A9C0[0].right[0] = BUFFERS_AT + 2 * HALF;
    D_8009A9C0[0].right[1] = BUFFERS_AT + 3 * HALF;
    D_8009A9C0[1].left[0] = BUFFERS_AT + 4 * HALF;
    D_8009A9C0[1].left[1] = BUFFERS_AT + 5 * HALF;
    D_8009A9C0[1].right[0] = BUFFERS_AT + 6 * HALF;
    D_8009A9C0[1].right[1] = BUFFERS_AT + 7 * HALF;
    D_8009A9C0[SPEECH].left[0] = BUFFERS_AT + 8 * HALF;
    D_8009A9C0[SPEECH].left[1] = BUFFERS_AT + 9 * HALF;
    D_8009AA30[1][HALF - 16 + 1] = BLOCK_ENDS;
    silence(D_8009A9C0[0].left);
    silence(D_8009A9C0[0].right);
    silence(D_8009A9C0[1].left);
    silence(D_8009A9C0[1].right);
    silence(D_8009A9C0[SPEECH].left);
    SpuSetTransferCallback(FN(80014094));
    SpuSetIRQCallback(FN(8001398C));
    SpuSetIRQAddr(BUFFERS_AT);
    voice_plays_buffer(&attr, 0, D_8009A9C0[0].left);
    voice_plays_buffer(&attr, 1, D_8009A9C0[0].right);
    voice_plays_buffer(&attr, 2, D_8009A9C0[1].left);
    voice_plays_buffer(&attr, 3, D_8009A9C0[1].right);
    voice_plays_buffer(&attr, SPEECH_VOICE, D_8009A9C0[SPEECH].left);
    SpuSetKey(1, 0x1F);
    SpuSetIRQ(1);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_800144E0);
#else
#define VOLUME_MODE_FALLS 7 /* (by itself; the volume says how fast) */
/* speech begins; *over: 0, and -1 when it is over */
void func_800144E0(s32 id, s32* over) {
    SpuVoiceAttr attr;
    attr.voice = 1 << SPEECH_VOICE; /* (what is still in the SPU's buffer fades) */
    attr.mask = SPU_VOICE_ALL;
    attr.volume.left = 12;
    attr.volume.right = 12;
    attr.volmode.left = VOLUME_MODE_FALLS;
    attr.volmode.right = VOLUME_MODE_FALLS;
    SpuSetVoiceAttr(&attr);
    D_800B2ED4[1].read = &D_8009AA1C;
    D_800B2ED4[1].played = &D_8009A9C0[SPEECH].at;
    D_800B2ED4[1].at = g_StreamTable[id].pos;
    LOC_ADD(D_800B2ED4[1].at, -1);
    CdIntToPos(CdPosToInt(&D_800B2ED4[1].at) + (s32)g_StreamTable[id].size / 2048, &D_800B2ED4[1].end);
    if (D_8009AA1C != D_8009A9C0[SPEECH].at || (D_80077B14 & DISC_SPEECH)) {
        func_80014D34();
    }
    D_8009AE8C = 0;
    D_8009A9B0 = 0;
    D_80077AE0 = over;
    D_80077B14 |= DISC_SPEECH_STARTS | DISC_SPEECH;
    if (over != NULL) {
        *over = 0;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80014640);
#else
void func_80014640(void) {
    D_8009A9C0[SPEECH].state = 0;
    D_8009A9C0[SPEECH].at = 0;
    D_8009AA1C = 0;
    D_8009AE8C = 0;
    D_80077B14 &= ~DISC_SPEECH_STARTS;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80014678);
#else
void func_80014750(void);
s32 func_8001480C(void);
/* it all stops, and there is no music any more */
void func_80014678(void) {
    s32 i;
    if (D_80077AE8 == 0) {
        func_80014750();
    }
    while (func_8001480C() == 0) {
        WAITS();
    }
    D_80077AE4 = 0;
    D_80077B14 = 0;
    D_8009AA18 = NOWHERE;
    D_8009AA1C = NOWHERE;
    D_800A2EA0 = 1;
    D_800B2EB0 = 0;
    D_80077AE8 = 0;
    D_8009AE88 = -1;
    D_800A2E94 = -1;
    for (i = 0; i < 3; i++) {
        D_8009A9C0[i].state = 0;
        D_8009A9C0[i].volume = 0;
        D_8009A9C0[i].at = NOWHERE;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80014750);
#else
/* the streams stand still (fading out first), or go on */
void func_80014750(void) {
    if (D_80077AE8 != 0) {
        while (func_8001480C() == 0) {
            WAITS();
        }
        D_80077AE8 = 0;
        if (D_80077AE4 == 0 && !(D_80077B14 & DISC_MUSIC)) {
            if (D_8009AE88 >= 0) {
                func_80013490(D_8009AE88);
            } else if (D_800A2E94 >= 0) {
                func_80013408(D_800A2E94);
            }
        }
    } else {
        D_80077AE8 = 1;
        D_800A2EA0 -= 1024;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_8001480C);
#else
/* a frame for one who waits: is it all silent? */
s32 func_8001480C(void) {
    func_8001359C();
    return D_800A2EA4[0] == 2 && D_800A2EA4[1] == 2 && D_800A2EA4[2] == 2;
}
#endif
