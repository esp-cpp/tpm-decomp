/* The guest's registers. With the translator (RT_RV, recomp/rv) they, the GTE's and the scratchpad are one block
 * (rv_zone.h), all in reach of one base register. */
#pragma once
#include <stdint.h>
typedef struct {
    uint32_t r[32];
    uint32_t hi, lo;
    int32_t budget; /* back-edges until the next rt_poll() */
} Cpu;
