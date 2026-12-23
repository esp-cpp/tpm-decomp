/* Made by tools/rv_syms.py: the game's names in the decompiled functions that run. Names and addresses only. */
/* Guest RAM (a part of its own in a platform's save states). Its pointers are the host's: at a multiple of its size, in
 * the first 4 MB of 16, and the scratchpad (g_rv_page) in the first 8 of the same (rv.h) */
    .section .bss.g_ram, "aw", @nobits
    .balign 0x200000
    .globl g_ram
    .type g_ram, @object
    .size g_ram, 0x200000
g_ram:
    .skip 0x200000
/* the game's variables in it, and its functions: called there too (rv.h) */
.macro VAR name, at
    .globl \name
    .set \name, g_ram + \at
.endm
/* a hand-written function */
.macro HAND name, at
    .section .text.\name, "ax"
    .globl \name
    .type \name, @function
\name:
    la t1, g_ram + \at + 8
    lui t0, %hi(g_rv_call)
    lw t0, %lo(g_rv_call)(t0)
    jr t0
.endm

VAR CdIntToPos, 0x6465C
VAR CdPosToInt, 0x64760
VAR D_80077B36, 0x77B36
VAR D_8007858C, 0x7858C
VAR D_8007A0EC, 0x7A0EC
VAR D_8007A7A8, 0x7A7A8
VAR D_8007A90C, 0x7A90C
VAR D_8007A9B0, 0x7A9B0
VAR D_80096A4C, 0x96A4C
VAR D_80098CB8, 0x98CB8
VAR D_800A2EA4, 0xA2EA4
VAR D_800B2F3C, 0xB2F3C
VAR D_800B3C14, 0xB3C14
VAR D_800B546C, 0xB546C
VAR D_800B57AC, 0xB57AC
VAR D_800B7024, 0xB7024
VAR D_800B70C0, 0xB70C0
VAR SpuSetKey, 0x65A88
VAR SpuSetVoiceAttr, 0x661E4
HAND SquareRoot0, 0x69964
VAR func_8001359C, 0x1359C
VAR func_8002E3C8, 0x2E3C8
VAR func_8002E5E0, 0x2E5E0
VAR func_8002E88C, 0x2E88C
VAR func_8002EA8C, 0x2EA8C
VAR func_8002FE68, 0x2FE68
VAR func_80030004, 0x30004
VAR func_80065C48, 0x65C48
VAR g_DiscFileSectors, 0x7793C
VAR g_FileTable, 0x715A0
VAR g_MovieTable, 0x776E8
VAR g_StreamTable, 0x71FA8
VAR g_StreamTable002, 0x771A8
