/* Memory at fixed addresses: a part of the program, so it is at the same ones in every run and goes when the program
 * does. (A platform links this outside the statics its save states hold.)
 *
 * The translated code and its maps: written once, when the game starts, and always with the same; rt_code_id() tells
 * whether a state's is this one. */
#include "rv.h"

#ifndef RV_INTERP
uint8_t g_rv_mem[RV_CODE_BYTES] __attribute__((aligned(4096)));
uint32_t g_rv_map[RV_WORDS];
#endif
/* (guest RAM, the other such: rv_syms_us.S) */
