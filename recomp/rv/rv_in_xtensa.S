/* The interpreter's seam to an ESP32-S3 (rv_in.h). Its data can not be run, so a game's function's address in guest RAM is
 * no place to call: rv_syms_us.S makes a stub for each name (IN_STUB), and a call through a pointer is looked at first
 * (rv_in_calls.h). */
#if defined(RV_INTERP) && defined(__XTENSA__)
    .section .text.in_any, "ax"
    .align 4
    .globl in_any
    .type in_any, @function
in_any: /* through a pointer: in_target has the function's address (rv_in_calls.h) */
    entry a1, 64
    movi a8, in_target
    l32i a8, a8, 0
    j in_stub_common
    .globl in_stub_common
in_stub_common: /* (after an ENTRY of 64 bytes) a8: the function's address. The arguments: a2 to a7, the rest behind the frame */
    s32i a2, a1, 0
    s32i a3, a1, 4
    s32i a4, a1, 8
    s32i a5, a1, 12
    s32i a6, a1, 16
    s32i a7, a1, 20
    mov a10, a8
    mov a11, a1
    addi a12, a1, 64
    call8 in_from_c
    mov a2, a10
    retw
#endif
