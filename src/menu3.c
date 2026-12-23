#include "common.h"
#include "file.h"
#include "snd.h"
#include "game.h"
#include "text.h"

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001C868);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001C9A0);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CA1C);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CC08);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CCB8);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CDEC);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CE14);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001CFEC);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D018);

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D04C);
#else
s32 func_80015524(s32 glyph, s32 x, s32 y, s32 width, s32 height, s32 color, s32 partX, s32 partY);
#define PIECE_SOLID 0x8000 /* not see-through */
#define PIECE_HALF 0x4000  /* half and half; if neither: added */
/* a piece of a menu's frame: so much larger than the picture, in that color */
void func_8001D04C(s32 x, s32 y, s32 wider, s32 higher, s32 piece, u8* color, s32 partX, s32 partY) {
    Glyph* g;
    if (!(piece & PIECE_SOLID)) {
        D_800B3BCC.blend = (piece & PIECE_HALF) ? 1 : 2;
    }
    D_80077B90[0][0] = color[0];
    D_80077B90[0][1] = color[1];
    D_80077B90[0][2] = color[2];
    g = &D_800B2F3C[piece & 0xFFF];
    LEFT(x);
    func_80015524(piece & 0xFFF, x, y, wider + g->width, higher + g->height, 0, partX, partY);
    D_800B3BCC.blend = 0;
}
#endif

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D108);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D304);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D578);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D6D4);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D758);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D79C);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001D910);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001DD08);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001DE0C);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001DE9C);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001DEC0);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001DF38);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E208);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E284);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E414);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E5AC);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E60C);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E764);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E848);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001E940);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EA2C);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EA9C);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EAD4);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EB38);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EBF0);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001EC64);

INCLUDE_ASM("asm/us/nonmatchings/menu3", func_8001ECA8);
