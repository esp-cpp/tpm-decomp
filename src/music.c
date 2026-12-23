#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_80013218);
#else
/* The music: two streams of two voices each, one fades out while the other fades in. */
typedef struct {
    /* 0x00 */ s32 state; /* 1: plays, 2: fades in, 4: fades out */
    /* 0x04 */ s32 volume;
    /* 0x08 */ s32 at;
    /* 0x0C */ s32 unkC[4];
} MusicStream; /* size = 0x1C */
extern MusicStream D_8009A9C0[2];
extern u8 D_80077B41; /* stereo: a voice for each side; 0: both on both (options) */
/* a stream's volume to its two voices, the left and the right one */
void func_80013218(s32 stream) {
    SpuVoiceAttr attr;
    s32 volume = D_8009A9C0[stream].volume;
    attr.voice = 1 << (stream * 2);
    attr.mask = SPU_VOICE_ALL;
    attr.unkC[0] = 0;
    attr.volume.left = volume;
    attr.volume.right = D_80077B41 ? 0 : volume;
    SpuSetVoiceAttr(&attr);
    volume = D_8009A9C0[stream].volume;
    attr.voice = 1 << (stream * 2 + 1);
    attr.mask = SPU_VOICE_ALL;
    attr.unkC[0] = 0;
    attr.volume.right = volume;
    attr.volume.left = D_80077B41 ? 0 : volume;
    SpuSetVoiceAttr(&attr);
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/music", func_80013314);

INCLUDE_ASM("asm/us/nonmatchings/music", func_8001337C);

INCLUDE_ASM("asm/us/nonmatchings/music", func_80013408);

INCLUDE_ASM("asm/us/nonmatchings/music", func_80013490);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_8001359C);
#else
void func_800656F8(SpuCommonAttr* attr); /* SpuSetCommonAttr */
void func_80013218(s32 stream);
extern u16 D_80077B3A; /* the music's volume (options) */
extern s32 D_80077AE8; /* the sound is to go down */
extern s32 D_80077AF0;
extern s32 D_800A2EA0; /* the volume of it all */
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
        func_800656F8(&attr);
    }
    if (!(D_8009A9C0[0].state & 6) && !(D_8009A9C0[1].state & 6)) {
        for (i = 0; i < 2; i++) {
            if (D_8009A9C0[i].volume != 0 && D_8009A9C0[i].volume != D_80077AF0) {
                D_8009A9C0[i].volume = D_80077AF0;
                func_80013218(i);
            }
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/music", func_800136C8);

INCLUDE_ASM("asm/us/nonmatchings/music", func_80013734);

INCLUDE_ASM("asm/us/nonmatchings/music", func_8001389C);

INCLUDE_ASM("asm/us/nonmatchings/music", func_8001398C);

INCLUDE_ASM("asm/us/nonmatchings/music", func_80014000);

INCLUDE_ASM("asm/us/nonmatchings/music", func_80014054);

INCLUDE_ASM("asm/us/nonmatchings/music", func_80014094);

INCLUDE_ASM("asm/us/nonmatchings/music", func_800141A4);

INCLUDE_ASM("asm/us/nonmatchings/music", func_800144E0);

INCLUDE_ASM("asm/us/nonmatchings/music", func_80014640);

INCLUDE_ASM("asm/us/nonmatchings/music", func_80014678);

INCLUDE_ASM("asm/us/nonmatchings/music", func_80014750);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/music", func_8001480C);
#else
extern s32 D_800A2EA4[3];
void func_8001359C(void);
s32 func_8001480C(void) {
    s32 all = 0;
    func_8001359C();
    if (D_800A2EA4[0] == 2 && D_800A2EA4[1] == 2) {
        all = D_800A2EA4[2] == 2;
    }
    return all;
}
#endif
