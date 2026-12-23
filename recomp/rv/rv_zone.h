/* What the translated code reaches from its base register (rv_xlate.c's BZ): the guest's registers, the GTE's, the
 * scratchpad. The scratchpad starts at a multiple of 4096: from a guest address to the host's is then one LUI. */
#pragma once
#include "rt_cpu.h"

typedef struct {
    Cpu cpu;           /* a register's place while the runtime's C runs; always for the ones without a host register */
    uint32_t xsp;      /* $sp in the routines that use it as a data register */
    uint32_t tmp[4];
    RtGte gte;
    uint8_t pad[512 - sizeof(Cpu) - 5 * 4 - sizeof(RtGte)];
    uint8_t scratch[1024];
} RvZone;
typedef struct {
    uint8_t pad[4096 - 512];
    RvZone z;
} RvPage;
extern RvPage g_rv_page;
#define RV_SCRATCH_OFF 512
#define g_cpu (g_rv_page.z.cpu)
#define g_gte (g_rv_page.z.gte)
#define g_scratch (g_rv_page.z.scratch)
