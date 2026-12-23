/* The translated code and its maps. A part of the program, so it is at the same address in every run and goes when the
 * program does. Written once, when the game starts, and always with the same: a platform links it outside the statics
 * that its save states hold (rt_code_id() tells whether a state's is this one). */
#include "rv.h"

uint8_t g_rv_mem[RV_CODE_BYTES + 4 * RV_WORDS] __attribute__((aligned(4096)));
