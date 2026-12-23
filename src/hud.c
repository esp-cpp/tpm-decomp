#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004C70C);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004C734);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004C834);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CB54);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CD80);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CDFC);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CE50);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CE70);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CEE4);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CF08);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004CF70);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004D078);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004D184);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004D4C4);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004DEC4);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004DF20);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004DFDC);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E06C);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E098);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E0CC);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E170);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E1C0);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E1DC);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E200);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E238);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E280);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E2AC);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E2DC);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E30C);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E330);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E390);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E424);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E44C);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E498);

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E4F8);

/* the next one of a list (what follows its link), NULL at the end; then it starts again */
typedef struct ListNode {
    struct ListNode* next;
} ListNode;
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ ListNode* first;
    /* 0x08 */ ListNode* at;
} List;
void* func_8004E50C(List* list) {
    ListNode* n = list->at;
    if (n != NULL) {
        list->at = n->next;
        return n + 1;
    }
    list->at = list->first;
    return NULL;
}

INCLUDE_ASM("asm/us/nonmatchings/hud", func_8004E53C);
