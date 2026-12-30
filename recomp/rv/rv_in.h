/* The interpreter's seam to the processor (rv_in.c; rv_in_riscv.S, rv_in_xtensa.S) */
#pragma once
#include <stdint.h>
#ifdef __riscv
#define IN_REGS 8 /* arguments of a C function that are in registers */
#else
#define IN_REGS 6
#endif
/* C has called the game's function at guest address (or the host's of that) t: its arguments, the first IN_REGS and the
 * ones after them. Its result */
uint32_t in_from_c(uint32_t t, const uint32_t* a, const uint32_t* more);
/* the first two words of a function in guest RAM, for the C that calls it: to fn, or to in_from_c() (NULL) */
void in_stamp(uint32_t* at, void (*fn)(void));
int in_boot(void);
void in_quit(void);
