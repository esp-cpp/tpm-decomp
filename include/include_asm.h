#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

#if !defined(M2CTX) && !defined(PERMUTER) && !defined(TPM_PORT)

#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__( \
        ".section .text\n" \
        "    .set noat\n" \
        "    .set noreorder\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        "    .set reorder\n" \
        "    .set at\n" \
    )
#endif
#ifndef INCLUDE_RODATA
#define INCLUDE_RODATA(FOLDER, NAME) \
    __asm__( \
        ".section .rodata\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        ".section .text" \
    )
#endif

#if INCLUDE_ASM_USE_MACRO_INC
__asm__(".include \"include/macro.inc\"\n");
#else
__asm__(".include \"include/labels.inc\"\n");
#endif

#else

#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME)
#endif
#ifndef INCLUDE_RODATA
#define INCLUDE_RODATA(FOLDER, NAME)
#endif

#endif /* !defined(M2CTX) && !defined(PERMUTER) */

/* A function's address that is stored or compared: FN(8002E42C). Where the game's code is translated that is the address
 * its own pointers have, in guest RAM (recomp/rv/rv.h); a decompiled function's name would be the C's own. */
#ifdef TPM_PORT
extern unsigned char g_ram[];
#define FN(ADDRESS) ((void*)(g_ram + (0x##ADDRESS & 0x1FFFFF)))
#else
#define FN(ADDRESS) ((void*)func_##ADDRESS)
#endif

/* What the original reads through a null pointer (the start of RAM; the host has nothing at address 0) */
#ifdef TPM_PORT
#define OR_RAM(P) ((P) != NULL ? (void*)(P) : (void*)g_ram)
#else
#define OR_RAM(P) (P)
#endif

#endif /* INCLUDE_ASM_H */
