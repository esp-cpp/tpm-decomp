#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040018);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040800);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040844);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040888);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800408F0);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040934);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040A44);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040A6C);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040A90);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040AF4);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040B70);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040BE4);

void func_80040D08(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80040D10);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_8004164C);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800417B0);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800417F4);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041818);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041C2C);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041C64);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041DAC);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041DEC);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80041E60);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_8004217C);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800421D0);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800423B0);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042848);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_8004294C);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042A34);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042D40);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042DF0);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042E0C);
#else
typedef struct {
    /* 0x000 */ s32 unk0[3];
    /* 0x00C */ s32 unkC;
    /* 0x010 */ s32 unk10[20];
    /* 0x060 */ s32* state;
    /* 0x064 */ s32 unk64[119];
    /* 0x240 */ s32 unk240;
} Unk8007A7A8;
extern Unk8007A7A8* D_8007A7A8;
extern s32 D_8007A9B0[];
extern s32 D_8007A90C[];
s32 func_80042E0C(void) {
    if (D_8007A7A8->state == D_8007A9B0 || (D_8007A7A8->state == D_8007A90C && D_8007A7A8->unk240 == 2)) {
        return 0;
    }
    return D_8007A7A8->unkC;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042E58);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80042FA0);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043458);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800434D0);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800435C0);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800435EC);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043600);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800437AC);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043998);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043B70);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043CE0);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043E8C);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80043F84);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80044204);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_8004428C);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_80044394);

INCLUDE_ASM("asm/us/nonmatchings/actor4", func_800445E8);
