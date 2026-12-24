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

/* In a loop that waits for something an interrupt does. The translated game's time passes at the ends of its loops; where
 * nothing that is called has one, C has to say so. */
#ifdef TPM_PORT
void rv_waits(void);
#define WAITS() rv_waits()
#else
#define WAITS() ((void)0)
#endif

/* A local variable whose address somebody still uses when the function is over: in the original an interrupt's stack has
 * it until the next one, the port's stack does not. (The value is set in a statement of its own.) */
#ifdef TPM_PORT
#define KEPT static __attribute__((section(".bss.kept")))
#else
#define KEPT
#endif

/* A call of a function without arguments, with a number in s4. func_80057738 (hand-written: the edges near the player)
 * looks there for how wide it searches, but nobody has put it there; it is what the main loop keeps in s4. In the port
 * the game's s4 is x22 (rv_xlate.c), where C has something else. */
#ifdef TPM_PORT
#define WITH_S4(VALUE, FUNCTION) \
    __asm__ volatile("mv x22, %0\n\tjalr %1" \
                     : : "r"(VALUE), "r"(FUNCTION) \
                     : "ra", "t0", "t1", "t2", "t3", "t4", "t5", "t6", "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "x22", \
                       "ft0", "ft1", "ft2", "ft3", "ft4", "ft5", "ft6", "ft7", "ft8", "ft9", "ft10", "ft11", \
                       "fa0", "fa1", "fa2", "fa3", "fa4", "fa5", "fa6", "fa7", "memory")
#else
#define WITH_S4(VALUE, FUNCTION) FUNCTION()
#endif

#endif /* INCLUDE_ASM_H */
