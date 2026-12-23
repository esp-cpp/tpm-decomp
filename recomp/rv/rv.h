/* The game's code translated to RV32 machine code when it starts, from the executable on the player's own disc:
 * nothing of the game is in the program. rv_xlate.c translates, rv_rt.c is what tools/recomp.py's C had around it
 * (calls through pointers, from the runtime into the game) and an interpreter for what the code leaves to it.
 *
 * The code: one guest instruction after the other, each guest register in one host register everywhere (rv_xlate.c's
 * HM; some in memory), so nothing moves at calls. $ra holds host addresses: a call is one instruction, and so is a
 * return. $sp is kept as the host's address of the guest's stack. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "recomp_rt.h"

typedef struct {
    uint32_t lo, hi;      /* guest addresses */
    const uint32_t* w;    /* its words */
    uint32_t* map;        /* per word: the offset of its code; 0: none starts there */
    uint8_t* fl;          /* per word (while translating) */
} RvSeg;
#define RV_SEGS 3
extern RvSeg g_rv_seg[RV_SEGS];
extern uint8_t *g_rv_lo, *g_rv_hi;     /* the code */
extern void (*g_rv_enter)(const void* host); /* C into the code there, until it returns */

/* translate (the executable is in g_ram; overlay: FMV.CPE or NULL). 0: done */
int rv_translate(const uint8_t* overlay, uint32_t overlay_bytes);
/* the platform's: memory for the code (freed by plat_free), and code written there is to run now */
void* rv_code_alloc(uint32_t bytes);
void rv_code_sync(void* code, uint32_t bytes);

typedef struct {
    uint32_t addr;
    void (*fn)(void);
    int wrap;             /* the original is called too */
    uint32_t thunk, orig; /* offsets of the code */
} RvHle;
extern RvHle g_rv_hle[];
extern const unsigned g_rv_nhle;

#ifdef RV_COUNT
typedef struct { uint32_t pc, start, end, count; } RvStretch;
extern RvStretch* g_rv_stretch;
extern uint32_t g_rv_nstretch;
extern uint32_t g_rv_count[2][1 << 19];
#endif

/* rv_rt.c, called by the code */
void rv_cexec(uint32_t pc);              /* one instruction */
uint32_t rv_io_lb(uint32_t a, uint32_t v), rv_io_lh(uint32_t a, uint32_t v), rv_io_lw(uint32_t a, uint32_t v),
    rv_io_lbu(uint32_t a, uint32_t v), rv_io_lhu(uint32_t a, uint32_t v), rv_io_sb(uint32_t a, uint32_t v),
    rv_io_sh(uint32_t a, uint32_t v), rv_io_sw(uint32_t a, uint32_t v); /* one access (anywhere) */
const void* rv_interp(uint32_t pc);      /* on from pc until there is code to go on with: that */
const void* rv_indirect(uint32_t t);     /* a jump to t: where to go on */
uint32_t rv_alu(uint32_t w, uint32_t rs, uint32_t rt); /* an ALU instruction's result */
int rv_same_function(uint32_t a, uint32_t b);
int rv_in(const uint32_t (*r)[2], int n, uint32_t pc);
int rv_is_plain(uint32_t pc);
int rv_flag_live(uint32_t pc);

/* instructions: kinds, registers read and written (bits; $zero never) */
enum { K_OP, K_BRANCH, K_J, K_JAL, K_JR, K_JALR, K_TRAP };
int rv_info(uint32_t w, uint32_t* reads, uint32_t* writes);
#define W_OP(w) ((w) >> 26)
#define W_RS(w) ((w) >> 21 & 31)
#define W_RT(w) ((w) >> 16 & 31)
#define W_RD(w) ((w) >> 11 & 31)
#define W_SA(w) ((w) >> 6 & 31)
#define W_FN(w) ((w) & 63)
#define W_IMM(w) ((int32_t)(int16_t)(w))
#define W_BT(w, pc) ((pc) + 4 + ((uint32_t)W_IMM(w) << 2))
#define W_JT(w, pc) ((((pc) + 4) & 0xF0000000u) | ((w) & 0x3FFFFFFu) << 2)
#define W_IS_LOAD(w) ((w) >> 29 == 4 || ((w) >> 26 == 0x12 && !((w) >> 25 & 1) && !((w) >> 23 & 1)) || ((w) >> 21 == 0x200))

#define CODE_FN(name) ((uint32_t)(uintptr_t)(name))
#define RT_RA_IS(a) rv_ra_is(a)
int rv_ra_is(uint32_t guest); /* $ra is the return address `guest` */
