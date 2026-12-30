/* The decompiled C on an ESP32-S3 (every file of ../../src has this in front of it).
 * Its calls through pointers: The game's
 * pointers to functions are addresses in guest RAM, which can not be run. The first word of a function there is the address
 * of what can be (in_stamp, rv_rt.c): so a pointer into guest RAM is followed once more. GCC writes such a call as CALLX8,
 * and here that is a macro. (Calls by name are CALL8.) */
#if defined(RV_INTERP) && defined(__XTENSA__)
__asm__(
    ".macro in_callx tmp, reg\n"
    "    extui \\tmp, \\reg, 21, 11\n" /* (guest RAM is 2 MB at 0x3D000000: 488) */
    "    addmi \\tmp, \\tmp, -512\n"
    "    addi \\tmp, \\tmp, 24\n"
    "    bnez \\tmp, .Lin_direct\\@\n"
    "    movi \\tmp, in_target\n"      /* (for in_any: which one it is) */
    "    s32i \\reg, \\tmp, 0\n"
    "    l32i \\tmp, \\reg, 0\n"
    "    _callx8 \\tmp\n"
    "    j .Lin_done\\@\n"
    ".Lin_direct\\@:\n"
    "    _callx8 \\reg\n"
    ".Lin_done\\@:\n"
    ".endm\n"
    ".macro callx8 reg\n" /* (a8 and a9 are nobody's at a call: a8 will have the return address) */
    "    .ifc \\reg, a9\n"
    "    in_callx a8, \\reg\n"
    "    .else\n"
    "    in_callx a9, \\reg\n"
    "    .endif\n"
    ".endm\n");
/* And its divisions: by 0 an ESP32-S3 stops, where the PlayStation goes on with some number, and the ESP32-P4 with -1 and, for
 * the rest, what was to be divided. The game does that now and then (a way that is parallel to an edge), and the C was
 * checked with the P4's. (The NOP: a zero-overhead loop does not go on from a jump to its end.) */
__asm__(
    ".macro in_divide op, zero, d, s, t\n"
    "    beqz \\t, .Lin_zero\\@\n"
    "    _\\op \\d, \\s, \\t\n"
    "    j .Lin_divided\\@\n"
    ".Lin_zero\\@:\n"
    "    .ifc \\zero, rest\n"
    "    mov \\d, \\s\n"
    "    .else\n"
    "    movi \\d, -1\n"
    "    .endif\n"
    ".Lin_divided\\@:\n"
    "    nop\n"
    ".endm\n"
    ".macro quos d, s, t\n    in_divide quos, all, \\d, \\s, \\t\n.endm\n"
    ".macro quou d, s, t\n    in_divide quou, all, \\d, \\s, \\t\n.endm\n"
    ".macro rems d, s, t\n    in_divide rems, rest, \\d, \\s, \\t\n.endm\n"
    ".macro remu d, s, t\n    in_divide remu, rest, \\d, \\s, \\t\n.endm\n");
#endif
