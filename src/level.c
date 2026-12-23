#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E5C4);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E67C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E6C8);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E6F4);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E728);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E74C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E774);

void func_8004E7F0(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E7F8);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E8B4);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E968);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004E9D4);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004EB80);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004ECE8);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004ED1C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F280);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F35C);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F428);
#else
void func_8004ED1C(Trigger* t, u32 what);
#define NEAR_TRIGGER(T, DX, DY, DZ) ((T)->radius * (T)->radius >= (DX) * (DX) + (DY) * (DY) + (DZ) * (DZ))
void func_8004F428(void) {
    s32 i;
    for (i = 0; i < D_8009A9A0->triggerCount; i++) {
        Trigger* t = &D_8009A9A0->triggers[i];
        s32 what = t->what;
        if (what == -1) {
            continue;
        }
        if (t->state == 0) {
            if (!(what & 0x8000) &&
                NEAR_TRIGGER(t, t->x - D_8007A08C->x, t->y - D_8007A08C->y, t->z - D_8007A08C->z)) {
                continue;
            }
            t->state = 1;
        } else {
            if ((what & 0x8000) ||
                (t->x - D_8007A08C->x) * (t->x - D_8007A08C->x) + (t->y - D_8007A08C->y) * (t->y - D_8007A08C->y) +
                        (t->z - D_8007A08C->z) * (t->z - D_8007A08C->z) >= t->radius * t->radius) {
                continue;
            }
            func_8004ED1C(t, what);
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F5E4);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F64C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F6A8);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004F708);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FA24);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FBB4);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FCE8);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FEB4);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FF14);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8004FF78);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8005001C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8005004C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8005011C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_800501EC);

void func_80050254(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/level", func_8005025C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80050298);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80050350);

INCLUDE_ASM("asm/us/nonmatchings/level", func_800504DC);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8005055C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80050590);

INCLUDE_ASM("asm/us/nonmatchings/level", func_800505BC);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80050644);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80050814);

INCLUDE_ASM("asm/us/nonmatchings/level", func_800508A0);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8005099C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80050BA4);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80050DF0);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80050EF8);

INCLUDE_ASM("asm/us/nonmatchings/level", func_8005139C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_800516D8);

void func_80051700(void) {
}

INCLUDE_ASM("asm/us/nonmatchings/level", func_80051708);

INCLUDE_ASM("asm/us/nonmatchings/level", func_800517C8);

INCLUDE_ASM("asm/us/nonmatchings/level", func_800518A0);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80051AE0);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80051BD8);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80051DA4);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80051E0C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80051E2C);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80051E84);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80051EA4);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80051F10);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80051F80);

INCLUDE_ASM("asm/us/nonmatchings/level", func_80052070);
