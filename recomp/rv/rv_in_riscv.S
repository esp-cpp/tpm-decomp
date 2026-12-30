/* The interpreter's seam to a RISC-V (rv_in.h): the first two words of a game's function in guest RAM are a jump, either to
 * its decompiled C or to here */
#if defined(RV_INTERP) && defined(__riscv)
    .section .text.in_call, "ax"
    .globl in_call
    .type in_call, @function
in_call: /* t1: the address after the two words. The arguments are where C puts them */
    addi sp, sp, -48
    sw ra, 44(sp)
    sw a0, 0(sp)
    sw a1, 4(sp)
    sw a2, 8(sp)
    sw a3, 12(sp)
    sw a4, 16(sp)
    sw a5, 20(sp)
    sw a6, 24(sp)
    sw a7, 28(sp)
    addi a0, t1, -8
    mv a1, sp
    addi a2, sp, 48
    call in_from_c
    lw ra, 44(sp)
    addi sp, sp, 48
    ret
#endif
