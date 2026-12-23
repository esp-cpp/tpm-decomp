#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80011E94);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80011ED4);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80011F7C);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012034);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_8001214C);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012210);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012300);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_800123A0);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_800123E0);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012418);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_800124AC);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012580);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_800125DC);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_800126A8);
#else
/* PSY-Q's, as far as the game uses it */
extern SpuVoiceAttr D_80096A4C;
extern u8 D_80077B36; /* sound on */
void func_800126A8(s32 voice, SpuVolume* volume) {
    D_80096A4C.voice = 1 << voice;
    D_80096A4C.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    if (D_80077B36 == 0) {
        D_80096A4C.volume.left = 0;
        D_80096A4C.volume.right = 0;
    } else {
        D_80096A4C.volume.left = volume->left;
        D_80096A4C.volume.right = volume->right;
    }
    SpuSetVoiceAttr(&D_80096A4C);
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/spu", func_8001271C);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012778);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_800127D0);
#else
#define SPU_ON 1 /* a key is on and there is still something to hear */
void func_80065C48(u8* status); /* (SpuGetAllKeysStatus, it seems) */
/* these voices off, and those in use that have come to their end */
void func_800127D0(u32 voices) {
    u8 status[24];
    u32 bit;
    u16 i;
    func_80065C48(status);
    for (i = 5, bit = 1 << 5; i < 24; i++, bit <<= 1) {
        if ((D_80098CB8 & bit) && status[i] != SPU_ON) {
            voices |= bit;
            D_80098CB8 &= ~bit;
        }
    }
    if (voices != 0) {
        SpuSetKey(0, voices);
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012864);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/spu", func_8001289C);
#else
/* is the voice in use? */
s32 func_8001289C(s32 voice) {
    return D_80098CB8 & (1 << voice);
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/spu", func_800128B4);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_8001290C);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012940);

INCLUDE_ASM("asm/us/nonmatchings/spu", func_80012974);
