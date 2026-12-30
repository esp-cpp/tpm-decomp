/* The game without the translator (RV_INTERP): for a processor it has no code for, or without the memory for that (1 MB).
 * The game's own functions are C (../../src, native.us.txt). What is left is Sony's libraries and the start: some 80 KB
 * that take a few percent of the time. They are interpreted here.
 *
 * It is the translated game's model otherwise (rv.h): the game's pointers are the host's, guest RAM is where they can be,
 * and time goes on at the same places, so a run is the same as the translated one's, frame by frame.
 *
 *  - The code that is interpreted is copied out of guest RAM, with some words made into others (OP_...): a constant that
 *    is an address is the host's in it, a call of a decompiled function or of another place in the copy says which one.
 *  - $ra holds guest addresses. IN_RET: back to the C that called.
 *  - From the libraries to C: call_c(). From C to the libraries, by a function's address in guest RAM (names and pointers
 *    are that): the function's first two words are for the C (in_stamp): what C calls there comes to in_from_c(). */
#include "rv.h"
#ifdef RV_INTERP

#include <stdlib.h>
#include <string.h>

#include "rt_internal.h"
#include "rt_platform.h"
#include "rv_in.h"

#define R g_cpu.r
#define IN_RET 0xFFFFFFF0u

/* ---- the copy ---- */
/* the words that MIPS I does not have: */
enum {
    OP_LUI = 57,    /* rt = the low half << 16 */
    OP_LOOP = 59,   /* j backward in its function: time goes on; to a word of the run */
    OP_J_C = 60,    /* j to a decompiled function, by its number in g_rv_hle */
    OP_J = 61,      /* j to a word of the run */
    OP_JAL = 62,    /* jal */
    OP_JAL_C = 63,
};
/* What is contiguous in the game is in the copy. The largest one, the libraries, first */
typedef struct {
    uint32_t lo, hi;
    uint32_t* w;
} Run;
static Run run[40];
static int runs;
static uint32_t* copy;
static int16_t hle_of[RV_FUNCS_N]; /* a function's number in g_rv_hle; -1: it is interpreted */
static int16_t others[32];         /* those that are not in rv_funcs (hand-written ones, the call of FMV.CPE) */
static int nothers;

static const Run* run_of(uint32_t pc) {
    for (int i = 0; i < runs; i++)
        if (pc - run[i].lo < run[i].hi - run[i].lo) return &run[i];
    return NULL;
}
static int starts(uint32_t t) { /* the function that starts there, or -1 */
    const int f = rv_function(t);
    return f >= 0 && rv_funcs[f] == t ? f : -1;
}
static const RvHle* c_at(uint32_t t) { /* the C that is there instead */
    const int f = rv_function(t);
    if (f >= 0 && rv_funcs[f] == t) return hle_of[f] >= 0 ? &g_rv_hle[hle_of[f]] : NULL;
    for (int i = 0; i < nothers; i++)
        if (g_rv_hle[others[i]].addr == t) return &g_rv_hle[others[i]];
    return NULL;
}
static uint32_t end_of(int f) {
    uint32_t e = f + 1 < RV_FUNCS_N ? rv_funcs[f + 1] : rv_funcs[f] + 4;
    for (int i = 0; i < RV_CODE_N; i++)
        if (rv_funcs[f] - rv_code[i][0] < rv_code[i][1] - rv_code[i][0] && e > rv_code[i][1]) e = rv_code[i][1];
    return e;
}
static uint32_t for_copy(uint32_t pc, uint32_t w, const Run* r) {
    const uint32_t op = W_OP(w);
    if (op == 15) { /* (one that is no address with a low half of 0 stays: exec) */
        const uint32_t v = RV_RAW_LUI(pc, w) ? w << 16 : rv_host(w << 16);
        return v & 0xFFFF ? w : (uint32_t)OP_LUI << 26 | (w & 0x1F0000) | v >> 16;
    }
    if (op != 2 && op != 3) return w;
    const uint32_t t = W_JT(w, pc);
    const RvHle* const h = c_at(t);
    if (h) return (uint32_t)(op == 2 ? OP_J_C : OP_JAL_C) << 26 | (uint32_t)(h - g_rv_hle);
    if (t - r->lo >= r->hi - r->lo) return w;
    return (uint32_t)(op == 3 ? OP_JAL : t <= pc && rv_same_function(t, pc) ? OP_LOOP : OP_J) << 26 | (t - r->lo) >> 2;
}
static int make_copy(void) {
    for (int f = 0; f < RV_FUNCS_N; f++) hle_of[f] = -1;
    nothers = 0;
    for (unsigned h = 0; h < g_rv_nhle; h++) {
        const int f = starts(g_rv_hle[h].addr);
        if (f >= 0) hle_of[f] = (int16_t)h;
        else if (nothers < (int)(sizeof others / sizeof others[0])) others[nothers++] = (int16_t)h;
        else return -1;
    }
    uint32_t words = 0;
    runs = 0;
    for (int f = 0; f < RV_FUNCS_N; f++) { /* (the originals that some of the runtime's call are in it, too) */
        const uint32_t a = rv_funcs[f], e = end_of(f);
        if (a >= rv_code[1][1] || (hle_of[f] >= 0 && g_rv_hle[hle_of[f]].args >= 0)) continue;
        if (!runs || run[runs - 1].hi != a) {
            if (runs == (int)(sizeof run / sizeof run[0])) return -1;
            run[runs++] = (Run){a, a, NULL};
        }
        run[runs - 1].hi = e;
        words += (e - a) >> 2;
    }
    if (!copy) copy = plat_alloc(words * 4);
    if (!copy) return -1;
    uint32_t* w = copy;
    int most = 0;
    for (int i = 0; i < runs; i++) {
        Run* const r = &run[i];
        r->w = w;
        for (uint32_t pc = r->lo; pc < r->hi; pc += 4) *w++ = for_copy(pc, *(const uint32_t*)(g_ram + (pc & (RAM_SIZE - 1))), r);
        if (r->hi - r->lo > run[most].hi - run[most].lo) most = i;
    }
    const Run first = run[0];
    run[0] = run[most];
    run[most] = first;
    RT_LOG("%u KB of the libraries' code in %d pieces to interpret, the rest is C", (unsigned)(words >> 8), runs);
    return 0;
}

/* ---- between the libraries and C ---- */
static void call_c(const RvHle* h) { /* $ra is where it goes on then */
    if (h->args < 0) { h->fn(); return; }
    uint32_t v;
    if (h->args <= 4) {
        v = ((uint32_t(*)(uint32_t, uint32_t, uint32_t, uint32_t))(void*)h->fn)(R[4], R[5], R[6], R[7]);
    } else {
        uint32_t a[8];
        for (uint32_t i = 0; i < 8; i++) a[i] = LW(R[29] + 16 + 4 * i);
        v = ((uint32_t(*)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                          uint32_t, uint32_t))(void*)h->fn)(R[4], R[5], R[6], R[7], a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
    }
    if (h->result) R[2] = v;
}
static void interpret(uint32_t pc);
static void go(uint32_t t) { /* until it returns */
    const uint32_t ra = R[31];
    R[31] = IN_RET;
    interpret(t);
    R[31] = ra;
}
uint32_t in_from_c(uint32_t t, const uint32_t* a, const uint32_t* more) {
    t = rv_guest(t);
    const uint32_t sp = R[29];
    R[29] = sp - 64;
    for (int i = 0; i < 4; i++) R[4 + i] = a[i];
    for (uint32_t i = 4; i < 12; i++) SW(sp - 64 + 4 * i, i < IN_REGS ? a[i] : more[i - IN_REGS]);
    const RvHle* const h = c_at(t);
    if (h) call_c(h);
    else go(t);
    R[29] = sp;
    return R[2];
}
int rv_ra_is(uint32_t guest) { return R[31] == guest; }
int rt_dispatch_known(uint32_t t) {
    t = (rv_guest(t) & 0x1FFFFFFFu) | 0x80000000u;
    return !(t & 3) && (run_of(t) != NULL || c_at(t) || t - rv_code[2][0] < rv_code[2][1] - rv_code[2][0]);
}
void rt_dispatch(uint32_t t) {
    if (t == 0xA0 || t == 0xB0 || t == 0xC0) { rt_bios(t, R[9]); return; }
    t = rv_guest(t);
    const RvHle* const h = c_at(t);
    if (h) call_c(h);
    else go(t);
}
/* the originals that some of the runtime's functions call */
void o_8006044C(void) { go(0x8006044Cu); }
void o_80060D38(void) { go(0x80060D38u); }
void o_80060EB0(void) { go(0x80060EB0u); }
void o_80061934(void) { go(0x80061934u); }

/* ---- the interpreter ---- */
#define SLOW __attribute__((noinline))
#define RAM_AT(a) ((a) - RT_PTR(0) < RAM_SIZE)
/* one instruction that does not lead elsewhere (the slots of those that do, and what is rare) */
static SLOW void exec(uint32_t pc, uint32_t w) {
    uint32_t* const r = R;
    const uint32_t a = r[W_RS(w)], b = r[W_RT(w)], ea = a + (uint32_t)W_IMM(w);
    uint32_t v;
    switch (W_OP(w)) {
    case 0:
        switch (W_FN(w)) {
        case 12: rt_syscall(pc); return;
        case 13: rt_break(pc, w); return;
        case 16: v = g_cpu.hi; break;
        case 18: v = g_cpu.lo; break;
        case 17: g_cpu.hi = a; return;
        case 19: g_cpu.lo = a; return;
        case 24: { const int64_t m = (int64_t)(int32_t)a * (int32_t)b; g_cpu.lo = (uint32_t)m; g_cpu.hi = (uint32_t)(m >> 32); return; }
        case 25: { const uint64_t m = (uint64_t)a * b; g_cpu.lo = (uint32_t)m; g_cpu.hi = (uint32_t)(m >> 32); return; }
        case 26: DIV(a, b, &g_cpu.hi, &g_cpu.lo); return;
        case 27: DIVU(a, b, &g_cpu.hi, &g_cpu.lo); return;
        case 0: case 2: case 3: case 4: case 6: case 7: case 32: case 33: case 34: case 35: case 36: case 37: case 38:
        case 39: case 42: case 43: v = rv_alu(w, a, b); break;
        default: rt_invalid(pc, w); return;
        }
        if (W_RD(w)) r[W_RD(w)] = v;
        return;
    case 8: case 9: case 10: case 11: case 12: case 13: case 14: v = rv_alu(w, a, b); break;
    case 15: v = rv_host(w << 16); break;
    case OP_LUI: v = w << 16; break;
    case 32: v = LB(ea); break;
    case 33: v = LH(ea); break;
    case 34: v = LWL(ea, b); break;
    case 35: v = LW(ea); break;
    case 36: v = LBU(ea); break;
    case 37: v = LHU(ea); break;
    case 38: v = LWR(ea, b); break;
    case 40: SB(ea, b); return;
    case 41: SH(ea, b); return;
    case 42: SWL(ea, b); return;
    case 43: SW(ea, b); return;
    case 46: SWR(ea, b); return;
    case 50: rt_gte_write(W_RT(w), LW(ea)); return;
    case 58: SW(ea, rt_gte_read(W_RT(w))); return;
    case 16:
        if (W_RS(w) == 0) { v = rt_mfc0(W_RD(w)); break; }
        if (W_RS(w) == 4) { rt_mtc0(W_RD(w), b); return; }
        if (W_RS(w) == 16 && W_FN(w) == 16) { rt_rfe(); return; }
        rt_invalid(pc, w);
        return;
    case 18:
        if (W_RS(w) & 16) { rt_gte_cmd(w & 0x1FFFFFF); return; }
        switch (W_RS(w)) {
        case 0: v = rt_gte_read(W_RD(w)); break;
        case 2: v = rt_gte_cread(W_RD(w)); break;
        case 4: rt_gte_write(W_RD(w), b); return;
        case 6: rt_gte_cwrite(W_RD(w), b); return;
        default: rt_invalid(pc, w); return;
        }
        break;
    default: rt_invalid(pc, w); return;
    }
    if (W_RT(w)) r[W_RT(w)] = v;
}

#ifdef IN_COUNT /* bench: the instructions of each function */
uint32_t g_in_count[RV_FUNCS_N];
#define COUNT(pc) (g_in_count[rv_function(pc)]++)
#else
#define COUNT(pc) ((void)0)
#endif

/* From pc on, until a return to IN_RET. (An interrupt's handler comes back over it, by a longjmp: nothing is kept but in
 * g_cpu.) */
static void interpret(uint32_t pc) {
    uint32_t* const r = R;
    const uint32_t ram = RT_PTR(0);
    const uint32_t* p;    /* the next instruction */
    const uint32_t* base; /* the run's first */
    uint32_t lo;          /* and its address */
    uint32_t w, t;
#define PC (lo + (uint32_t)((const uint8_t*)p - (const uint8_t*)base)) /* (of the next one) */
#define RS r[W_RS(w)]
#define RT r[W_RT(w)]
#define RD r[W_RD(w)]
#define SLOT() do { const uint32_t w2 = *p; if (w2) { COUNT(PC); exec(PC, w2); } } while (0) /* (p: at the slot) */
#define SET(x, v) do { (x) = (v); r[0] = 0; } while (0)
#define BRANCH(cond)                                                              \
    if (cond) {                                                                   \
        SLOT();                                                                   \
        const int32_t d = W_IMM(w);                                               \
        p += d;                                                                   \
        if (d < 0 && --g_cpu.budget < 0) rt_poll();                               \
    } else {                                                                      \
        SLOT();                                                                   \
        p++;                                                                      \
    }                                                                             \
    break
jump:
    if (pc == IN_RET) return;
    {
        pc = (rv_guest(pc) & 0x1FFFFFFFu) | 0x80000000u;
        const Run* q = run_of(pc);
        if (q) {
            base = q->w;
            lo = q->lo;
        } else { /* (FMV.CPE's; code that is only C) */
            if (pc - rv_code[2][0] >= rv_code[2][1] - rv_code[2][0]) rt_fatal("jump to %08X: no code there (ra %08X)", (unsigned)pc, (unsigned)r[31]);
            base = (const uint32_t*)(g_ram + (rv_code[2][0] & (RAM_SIZE - 1)));
            lo = rv_code[2][0];
        }
        p = base + ((pc - lo) >> 2);
    }
    for (;;) {
        w = *p++;
        COUNT(PC - 4);
        switch (W_OP(w)) {
        case 0:
            switch (W_FN(w)) {
            case 0: if (w) SET(RD, RT << W_SA(w)); break;
            case 2: SET(RD, RT >> W_SA(w)); break;
            case 3: SET(RD, (uint32_t)((int32_t)RT >> W_SA(w))); break;
            case 33: SET(RD, RS + RT); break;
            case 35: SET(RD, RS - RT); break;
            case 36: SET(RD, RS & RT); break;
            case 37: SET(RD, RS | RT); break;
            case 42: SET(RD, (int32_t)RS < (int32_t)RT); break;
            case 43: SET(RD, RS < RT); break;
            case 8: case 9:
                t = RS;
                SLOT();
                if (W_FN(w) == 9) SET(RD, PC + 4);
            to:
                if (t == 0xA0 || t == 0xB0 || t == 0xC0) {
                    rt_bios(t, r[9]);
                    t = r[31];
                } else if (t != IN_RET && t != r[31]) { /* (not a return: maybe C's) */
                    t = (rv_guest(t) & 0x1FFFFFFFu) | 0x80000000u;
                    const RvHle* const h = c_at(t);
                    if (h) {
                        call_c(h);
                        t = r[31];
                    }
                }
                if (t - lo < 0x20000u && t - run[0].lo < run[0].hi - run[0].lo && base == run[0].w) { p = base + ((t - lo) >> 2); break; }
                pc = t;
                goto jump;
            default: exec(PC - 4, w);
            }
            break;
        case 1: {
            const int taken = (W_RT(w) & 1) ? (int32_t)RS >= 0 : (int32_t)RS < 0;
            if (W_RT(w) & 16) r[31] = PC + 4;
            BRANCH(taken);
        }
        case 4: { const int taken = RS == RT; BRANCH(taken); }
        case 5: { const int taken = RS != RT; BRANCH(taken); }
        case 6: { const int taken = (int32_t)RS <= 0; BRANCH(taken); }
        case 7: { const int taken = (int32_t)RS > 0; BRANCH(taken); }
        case 2: case 3: /* (out of the run, or FMV.CPE's, which is not a copy) */
            t = W_JT(w, PC - 4);
            SLOT();
            if (W_OP(w) == 3) r[31] = PC + 4;
            else if (t < PC && rv_same_function(t, PC - 4) && --g_cpu.budget < 0) rt_poll();
            goto to;
        case OP_JAL:
            SLOT();
            r[31] = PC + 4;
            p = base + (w & 0x3FFFFFF);
            break;
        case OP_LOOP:
            SLOT();
            p = base + (w & 0x3FFFFFF);
            if (--g_cpu.budget < 0) rt_poll();
            break;
        case OP_J:
            SLOT();
            p = base + (w & 0x3FFFFFF);
            break;
        case OP_JAL_C:
            SLOT();
            p++;
            r[31] = PC;
            call_c(&g_rv_hle[w & 0x3FFFFFF]);
            if (r[31] != PC) { t = r[31]; goto to; }
            break;
        case OP_J_C:
            SLOT();
            call_c(&g_rv_hle[w & 0x3FFFFFF]);
            t = r[31];
            goto to;
        case 9: SET(RT, RS + (uint32_t)W_IMM(w)); break;
        case 10: SET(RT, (int32_t)RS < W_IMM(w)); break;
        case 11: SET(RT, RS < (uint32_t)W_IMM(w)); break;
        case 12: SET(RT, RS & (w & 0xFFFF)); break;
        case 13: SET(RT, RS | (w & 0xFFFF)); break;
        case OP_LUI: SET(RT, w << 16); break;
#define LOAD(T, N, slow)                                                          \
    {                                                                             \
        const uint32_t ea = RS + (uint32_t)W_IMM(w);                              \
        SET(RT, RT_LIKELY(ea - ram < RAM_SIZE) ? (uint32_t)(int32_t) * (const T*)(uintptr_t)ea : slow(ea)); \
        break;                                                                    \
    }
        case 32: LOAD(int8_t, 1, LB)
        case 33: LOAD(int16_t, 2, LH)
        case 35: LOAD(uint32_t, 4, LW)
        case 36: LOAD(uint8_t, 1, LBU)
        case 37: LOAD(uint16_t, 2, LHU)
#define STORE(T, slow)                                                            \
    {                                                                             \
        const uint32_t ea = RS + (uint32_t)W_IMM(w);                              \
        if (RT_LIKELY(ea - ram < RAM_SIZE)) *(T*)(uintptr_t)ea = (T)RT;           \
        else slow(ea, RT);                                                        \
        break;                                                                    \
    }
        case 40: STORE(uint8_t, SB)
        case 41: STORE(uint16_t, SH)
        case 43: STORE(uint32_t, SW)
        default: exec(PC - 4, w);
        }
    }
}

uint32_t rt_code_id(void) { return 1; } /* (the code is a part of the program: a state's is this one, if its program is) */

/* ---- start ---- */
int in_boot(void) {
    if (make_copy()) return -1;
    /* C calls the game's functions by their addresses in guest RAM */
    for (int f = 0; f < RV_FUNCS_N; f++) {
        const uint32_t a = rv_funcs[f];
        if (a >= rv_code[1][1] || rv_in(rv_hand, RV_HAND_N, a) || end_of(f) - a < 8) continue;
        const RvHle* const h = hle_of[f] >= 0 ? &g_rv_hle[hle_of[f]] : NULL;
        in_stamp((uint32_t*)(g_ram + (a & (RAM_SIZE - 1))), h && h->args >= 0 ? h->fn : NULL);
    }
    plat_code_sync(g_ram + (rv_code[0][0] & (RAM_SIZE - 1)), rv_code[1][1] - rv_code[0][0]);
    return 0;
}
void in_quit(void) {
    if (copy) plat_free(copy);
    copy = NULL;
}
#endif
