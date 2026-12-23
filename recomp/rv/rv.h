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
#include "rv_config_us.h"
#ifdef RV_NO_NATIVE /* testing: all of the game translated (the same run as the C's, frame by frame) */
#undef RV_NATIVE
#define RV_NATIVE(X)
#endif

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
/* where it goes (rv_mem.c): the code (586 KB), and a word for each instruction */
#ifndef RV_CODE_BYTES
#define RV_CODE_BYTES (640u << 10)
#endif
extern uint8_t g_rv_mem[];
extern uint32_t g_rv_map[];

typedef struct {
    uint32_t addr;
    void (*fn)(void);
    int wrap;             /* the original is called too */
    int args;             /* decompiled C, with so many arguments; -1: the runtime's, by g_cpu */
    int result, twice;
#ifdef RV_CHECK
    void (*check)(void);  /* (bench/check.c) */
#endif
    uint32_t thunk, orig; /* offsets of the code */
} RvHle;
extern RvHle g_rv_hle[];
#ifdef RV_CHECK
void rv_checked(uint32_t a), rv_trial_end(int why), rv_null(uint32_t pc, uint32_t ea);
int rv_asks(uint32_t what); /* the runtime or PSY-Q is called: noted; 1: in a trial, it has its answer */
extern volatile int g_rv_trial;
/* PSY-Q's functions that talk to the hardware, and their arguments (s: a rectangle, or a string). In a trial
 * nothing happens in them (check.c's rv_trial_lib) */
int rv_trial_lib(uint32_t a);
#define RV_LIB(X) \
    X(80060ABC, "") X(80060AFC, "v") X(80060BC8, "vvv") X(80060C9C, "vv") X(80060CD4, "vvv") /* PadStartCom, PadGetState, PadInfoAct, PadSetActAlign, PadSetAct */ \
    X(80060FE8, "v") X(800615D0, "vvv") X(8006166C, "v") /* VSyncCallback, SetRCnt, StartRCnt */ \
    X(8006189C, "v") X(80061934, "v") X(80061AB8, "svvv") X(80061B48, "sv") /* SetDispMask, DrawSync, ClearImage, LoadImage */ \
    X(80061C60, "vv") X(80061D68, "v") X(80061DD8, "v") X(80061E98, "v") /* ClearOTagR, DrawOTag, PutDrawEnv, PutDispEnv */ \
    X(80061BA8, "svv") X(80064060, "vvvv") X(80064410, "") /* MoveImage, DsRead, DsReadSync */ \
    X(80065128, "v") X(80065158, "v") X(80065698, "vv") X(800669E4, "v") /* SpuSetTransferMode, SpuSetTransferStartAddr, SpuWrite, SpuIsTransferCompleted */ \
    X(80060ADC, "") X(80060F58, "") X(8006104C, "") X(800616CC, "v") X(80061840, "v") /* PadStopCom, ResetCallback, StopCallback, ResetGraph, SetGraphDebug */ \
    X(8006457C, "v") X(80067DA8, "v") X(800672B8, "") X(80067174, "") X(80067DF4, "vvv") /* CdMix, DsReadyCallback, DsClose, DsInit, DsControl */ \
    X(80067E7C, "") X(80067F14, "") X(80067F34, "") X(800667F4, "v") /* InitGeom, SpuInit, SpuQuit, SpuSetIRQ */
#endif
extern const unsigned g_rv_nhle;
/* C calls the game's functions at their addresses in guest RAM, the ones its pointers have too: once everything is
 * translated the first two words of each (never fewer) are a jump to here (rv_rt.c's rv_stamp), and rv_syms_us.S gives
 * those addresses the functions' names (for hand-written code, a stub). The arguments where C puts them; x6: the
 * address after the two words */
extern void (*g_rv_call)(void);
void rv_waits(void); /* (WAITS in include/include_asm.h) */

/* the code with its own places for registers: gates lead in; its labels are for itself */
#define RV_RG1_LO 0x80052618u
#define RV_RG1_HI 0x800545B4u
int rv_region(uint32_t pc);
typedef struct { uint32_t addr, at; } RvGate;
extern RvGate g_rv_gate[8];
extern int g_rv_ngate;
extern uint32_t g_rv_rg1[(RV_RG1_HI - RV_RG1_LO) / 4]; /* offsets of its labels' code */

#ifdef RV_COUNT
typedef struct { uint32_t pc, start, end, count; } RvStretch;
extern RvStretch* g_rv_stretch;
extern uint32_t g_rv_nstretch;
extern uint32_t g_rv_count[2][1 << 19];
#endif

/* The game's pointers are the host's: guest RAM is at RT_PTR(0) (recomp_rt.h), the scratchpad at g_scratch. What the
 * executable has as constants becomes one when it is translated: a LUI of RAM or of the scratchpad (rv_host), and the
 * words of its data (rv_relocate). Not the bare LUI 0x8000 (the sign bit: the compiler's check of divisions, flags)
 * and the library's 0x1F80 (its registers). */
#define RV_RAW_LUI(pc, w) (W_IMM(w) == -0x8000 || (((w) & 0xFFFF) == 0x1F80 && (pc) >= 0x80060000u && (pc) < 0x80080000u))
static inline uint32_t rv_host(uint32_t v) {
    if (v - 0x80000000u <= RAM_SIZE) return RT_PTR(0) + (v - 0x80000000u); /* (the end too: loops', the first $sp) */
    if (v - 0x1F800000u <= SCRATCH_SIZE) return (uint32_t)(uintptr_t)g_scratch + (v - 0x1F800000u);
    return v;
}
static inline uint32_t rv_guest(uint32_t t) { return t - RT_PTR(0) < RAM_SIZE ? t - RT_PTR(0) + 0x80000000u : t; }
/* The game keeps pointers in 24 bits too, with a type or a length in the word's top byte. The instructions where that
 * shows are config/ptr_sites.us.txt's: what makes an address of 24 bits again puts RV_PTR24 over it, what adds a top
 * byte takes the host's away, and a branch that tells an address (KSEG0's are negative) from a number asks for bit 30.
 * Some flags are KSEG0's top bit itself: it is put on where such an address is loaded or stored, and off for accesses.
 * RAM and the scratchpad are in the same 16 MB, the first 8 of them (a list's end has bit 23 set), RAM in the first
 * 4 (some of its addresses are kept in 22 bits). */
#define RV_PTR24 (RT_PTR(0) & 0xFF000000u)
enum { P_NONE, P_POINTER, P_TAG_RS, P_TAG_RT, P_LINK, P_SIGN, P_MARK, P_MARKED };
int rv_ptr_site(uint32_t pc);
/* rv_rt.c, called by the code */
void rv_cexec(uint32_t pc);              /* one instruction */
uint32_t rv_io_lb(uint32_t a, uint32_t v), rv_io_lh(uint32_t a, uint32_t v), rv_io_lw(uint32_t a, uint32_t v),
    rv_io_lbu(uint32_t a, uint32_t v), rv_io_lhu(uint32_t a, uint32_t v), rv_io_sb(uint32_t a, uint32_t v),
    rv_io_sh(uint32_t a, uint32_t v), rv_io_sw(uint32_t a, uint32_t v); /* one access (anywhere) */
const void* rv_interp(uint32_t pc);      /* on from pc until there is code to go on with: that */
const void* rv_indirect(uint32_t t, int region); /* a jump to t from code of that region: where to go on */
uint32_t rv_alu(uint32_t w, uint32_t rs, uint32_t rt); /* an ALU instruction's result */
/* PSY-Q's functions that talk to the hardware, and their arguments (s: a rectangle, or a string). In a trial
 * nothing happens in them (check.c's rv_asks) */
#define RV_LIB(X) \
    X(80060ABC, "") X(80060AFC, "v") X(80060BC8, "vvv") X(80060C9C, "vv") X(80060CD4, "vvv") /* PadStartCom, PadGetState, PadInfoAct, PadSetActAlign, PadSetAct */ \
    X(80060FE8, "v") X(800615D0, "vvv") X(8006166C, "v") /* VSyncCallback, SetRCnt, StartRCnt */ \
    X(8006189C, "v") X(80061934, "v") X(80061AB8, "svvv") X(80061B48, "sv") /* SetDispMask, DrawSync, ClearImage, LoadImage */ \
    X(80061C60, "vv") X(80061D68, "v") X(80061DD8, "v") X(80061E98, "v") /* ClearOTagR, DrawOTag, PutDrawEnv, PutDispEnv */ \
    X(80061BA8, "svv") X(80064060, "vvvv") X(80064410, "") /* MoveImage, DsRead, DsReadSync */ \
    X(80065128, "v") X(80065158, "v") X(80065698, "vv") X(800669E4, "v") /* SpuSetTransferMode, SpuSetTransferStartAddr, SpuWrite, SpuIsTransferCompleted */ \
    X(80060ADC, "") X(80060F58, "") X(8006104C, "") X(800616CC, "v") X(80061840, "v") /* PadStopCom, ResetCallback, StopCallback, ResetGraph, SetGraphDebug */ \
    X(8006457C, "v") X(80067DA8, "v") X(800672B8, "") X(80067174, "") X(80067DF4, "vvv") /* CdMix, DsReadyCallback, DsClose, DsInit, DsControl */ \
    X(80067E7C, "") X(80067F14, "") X(80067F34, "") X(800667F4, "v") /* InitGeom, SpuInit, SpuQuit, SpuSetIRQ */

int rv_function(uint32_t a); /* its number (in rv_funcs) */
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
