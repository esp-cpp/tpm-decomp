#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_80035048);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/actor2", func_80037E0C);
#else
extern s32 D_800B8938; /* 4 to 9: those with a higher unk19 are not made (how hard the game is, it seems) */
s32 func_80042E0C(void);
s32 func_80037F94(Spawn* s, s32 n, s32 what);
/* the actors that are to be there when the player is near */
void func_80037E0C(void) {
    struct { s32 unk0[8]; s16 x, y, z; }* player = (void*)func_80042E0C();
    s32 i;
    if (player == NULL) {
        return;
    }
    for (i = 0; i < D_8009A9A0->spawnCount; i++) {
        Spawn* s = D_8009A9A0->spawns[i];
        if (!(s->flags & 1) || s->made) {
            continue;
        }
        if (s->radius != 0) {
            s32 dx = s->x - player->x;
            s32 dy = s->y - player->y;
            s32 dz = s->z - player->z;
            if ((dx * dx + dy * dy + dz * dz) >> 12 >= (s->radius * s->radius) >> 12) {
                continue;
            }
        }
        if (D_800B8938 >= s->unk19 && func_80037F94(s, i, -1)) {
            s->made = 1;
        }
    }
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_80037F94);

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_800383F0);

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_800385A8);

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_80038790);

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_80038928);

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_80038960);

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_80038A60);

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_80038A6C);

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_80038B38);

INCLUDE_ASM("asm/us/nonmatchings/actor2", func_80038B4C);
