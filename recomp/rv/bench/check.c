/* Testing (-DRV_CHECK): each decompiled function and the translated original it replaces, one after the other from the
 * same memory. What they leave behind has to be the same (the original's stays); below $sp, and in the arguments'
 * places over it, nobody looks. RV_CHECK: so many calls of each, then every 64th.
 *
 * Trials (--trials N): what a call does not show. The same function again from the same place, with something changed:
 * an argument, a field it reads, a variable, to values it compares with (its constants, their neighbors, a bit).
 * The original first: if that does what it never does in the game (an address of nothing, the hardware, no end) the
 * trial does not count. Functions nobody calls get arguments others had. With -DRV_COUNT, which of its blocks were
 * compared so far. Nothing of a trial stays: they do not get to the hardware. */
#ifdef RV_CHECK
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../rv.h"
#include "../../runtime/rt_internal.h"
#include "../../runtime/rt_platform.h"

#define STACK 0x800u /* (nobody looks at that much below $sp; no frame is deeper) */
enum { MOST = 1200, W = (RAM_SIZE + SCRATCH_SIZE) / 4 };
uint32_t rv_word(uint32_t pc);
extern uint32_t g_rt_rand_page[1024];
extern uint8_t g_rv_kept[]; /* (link.ld: src's KEPT variables) */
#define g_rt_rand_seed g_rt_rand_page[0]
#define g_io_writes (g_rt_rand_page + 1) /* (bench_main.c) */
int g_rv_trials;           /* of each call that gets some */
uint32_t g_rv_late;        /* --late FRAME: before it, functions nobody calls get no trials (--sets from a real game need its level) */
uint32_t g_rv_only[1200];   /* these functions; none: all */
int g_rv_nonly;
static uint32_t calls[MOST], compared[MOST], bad[MOST], tried[MOST], valid[MOST], tbad[MOST];
static uint32_t registers[MOST], ended[MOST][5]; /* (differences there; how trials ended) */
static uint32_t null_at[MOST][6];                /* where the original read through a null pointer in trials */
#ifndef SHOWN
#define SHOWN 12u    /* differences of a function that are printed; all are counted */
#define MOST_BAD 200u /* so many, and it gets no more trials */
#endif
static int quiet;
static int inside; /* (what it calls is not tested in there) */
static uint32_t mem[5][W]; /* before, the C's, the original's, a trial's start, after */
static uint32_t given[MOST][4]; /* the arguments each had last */

/* ---- one run, that may end badly: in user mode, where only the game's memory can be written ---- */
volatile int g_rv_trial; /* 1: the original's, 2: the C's (its own variables have addresses of the host's) */
volatile int g_rv_guard; /* a trap comes back here (crt0.S) */
static jmp_buf out;
static uint32_t result, trap_pc, trap_at;
enum { R_OK, R_TRAP, R_ENDLESS, R_HARDWARE, R_STOP };
static const char* const how[] = {"", "an address of nothing", "no end", "the hardware", "a stop"};
static uint8_t stack[0x10000] __attribute__((aligned(0x10000)));
static void leave(uint32_t why, uint32_t v) {
    register uint32_t a0 __asm__("a0") = why, a1 __asm__("a1") = v;
    __asm__ volatile("ecall" : : "r"(a0), "r"(a1));
}
void rv_trial_end(int why) { if (g_rv_trial) leave((uint32_t)why, 0); }
void rv_trial_trap(uint32_t cause, uint32_t why, uint32_t v) { /* (crt0.S: whatever ended it) */
    result = v;
    __asm__ volatile("csrr %0, mscratch; csrr %1, mtval" : "=r"(trap_pc), "=r"(trap_at));
    longjmp(out, 1 + (cause == 8 ? (int)why : cause >> 31 ? R_ENDLESS : R_TRAP));
}
/* The runtime's functions (MemCard*, VSync, the BIOS's, critical sections) and PSY-Q's that talk to the hardware (rv.h's
 * RV_LIB): which and with what, compared like writes to the hardware. In a trial they do nothing and answer some number,
 * the same for both. (v: a number or an address, s: 8 bytes there: a rectangle, a string) */
static const struct { uint32_t a; const char* args; } asks[] = {
#define X(a, args) {0x##a, args},
    RV_LIB(X)
    X(8006044C, "vv") X(80060D38, "v") X(80061934, "v") X(80067FB4, "v") X(80068090, "v") X(800682CC, "v") X(80068568, "vsv") X(80068734, "vvv") X(80068928, "vvv")
    X(80068B1C, "vsvvv") X(80068D3C, "vsvvv") X(80068F5C, "vsvvvv") X(800691BC, "v") X(800691D0, "vvv") X(800692EC, "vsv") X(800694F4, "vs")
    X(800696B0, "v") X(8006973C, "v") X(80160C7C, "vv")
#undef X
};
static void noted(uint32_t v) { g_rt_rand_page[2] = (g_rt_rand_page[2] ^ v) * 16777619u; }
int rv_asks(uint32_t what) {
    static const int32_t some[] = {0, 0, 0, 1, 2, 6, -1};
    uint32_t* const p = g_rt_rand_page;
    const uint32_t sp = g_cpu.r[29];
    const char* args = "";
    for (unsigned k = 0; k < sizeof asks / sizeof *asks; k++) if (asks[k].a == what) args = asks[k].args;
    p[1]++;
    noted(what);
    for (int k = 0; args[k]; k++) {
        const uint32_t v = k < 4 ? g_cpu.r[4 + k] : LW(sp + 4 * k);
        const int local = v - (sp - STACK) < STACK + 0x1000 || (v >> 27 == 9 && v - RT_PTR(0) >= RAM_SIZE);
        noted(local ? 1 : v); /* (a variable on the stack: the C's is elsewhere) */
        if (args[k] == 's' && v >> 27 == 9) for (uint32_t b = 0; b < 8; b++) noted(LBU(v + b));
    }
    if (!g_rv_trial) return 0;
    const uint32_t n = ((what ^ p[3]) + ++p[5] * 2246822519u) * 2654435761u >> 8;
    g_cpu.r[2] = what == 0x80060D38u ? p[5] * (1 + (p[3] & 3)) : what >> 16 == 1 ? n & 1 : n % 10 < 7 ? (uint32_t)some[n % 10] : n / 10 % (n % 10 == 7 ? 128 : 0x10000);
    return 1;
}
void rv_null(uint32_t pc, uint32_t ea) { if (ea < 0x10000) g_rt_rand_page[4] = pc; }
#define NAPOT(p, bytes) ((uint32_t)(uintptr_t)(p) >> 2 | (((bytes) >> 3) - 1))
static void fences(void) {
    __asm__ volatile("csrw pmpaddr2, %0; csrw pmpaddr3, %1; csrw pmpaddr4, %2" : : "r"(NAPOT(g_ram, RAM_SIZE)), "r"(NAPOT(&g_rv_page, 4096)), "r"(NAPOT(stack, sizeof stack)));
    __asm__ volatile("csrw pmpaddr5, %0; csrw pmpaddr6, %1; csrw pmpaddr7, %2; csrw pmpaddr8, %3; csrw pmpaddr9, %4" : :
#ifdef RV_COUNT
                     "r"(NAPOT(g_rv_stretch, 0x200000)),
#else
                     "r"(NAPOT(stack, sizeof stack)),
#endif
                     "r"(NAPOT(g_rt_rand_page, 4096)), "r"(NAPOT(g_scratch, SCRATCH_SIZE)), "r"(NAPOT(g_rv_kept, 256)), "r"(NAPOT(0x4A000000u, 0x2000000)));
    __asm__ volatile("csrs pmpcfg0, %0; csrw pmpcfg1, %1; csrw pmpcfg2, %2; csrw mcounteren, 7" : : "r"(0x1B1F0000u), "r"(0x1B1B1B1Bu), "r"(0x1D1Bu)); /* (the rest to read and run) */
}
#define MTIMECMP ((volatile uint32_t*)0x02004000)
#define MTIME ((volatile uint32_t*)0x0200BFF8)
static void timer(uint32_t ticks) { /* (100 instructions each) */
    MTIMECMP[1] = 0xFFFFFFFFu;
    const uint64_t t = ((uint64_t)MTIME[1] << 32 | MTIME[0]) + ticks;
    MTIMECMP[0] = (uint32_t)t;
    MTIMECMP[1] = (uint32_t)(t >> 32);
    __asm__ volatile("csrw mie, %0" : : "r"(0x80));
}
#define LOG(...) do { if (!quiet) RT_LOG(__VA_ARGS__); } while (0)
/* The C with twelve arguments, and the game's $s0 to $s7 where the translator has them (rv_xlate.c's HM0): what it calls
 * may read one that nobody has set, like func_80057738 its $s4 (4, the main loop's) */
uint32_t rv_call_c(void* fn, const uint32_t* args, const uint32_t* s);
#define EACH(X) X(s2, 0) X(s3, 4) X(s4, 8) X(s5, 12) X(s6, 16) X(s7, 20) X(s8, 24) X(s9, 28)
#define KEEP_(r, o) " sw " #r ", 16+" #o "(sp)\n"
#define TAKE_(r, o) " lw " #r ", " #o "(a2)\n"
#define BACK_(r, o) " lw " #r ", 16+" #o "(sp)\n"
#define PUSH_(o) " lw t0, 32+" #o "(t2)\n sw t0, " #o "(sp)\n"
__asm__(".text\nrv_call_c:\n addi sp, sp, -64\n sw ra, 60(sp)\n" EACH(KEEP_) EACH(TAKE_) " mv t1, a0\n mv t2, a1\n" PUSH_(0) PUSH_(4) PUSH_(8) PUSH_(12)
        " lw a0, 0(t2)\n lw a1, 4(t2)\n lw a2, 8(t2)\n lw a3, 12(t2)\n lw a4, 16(t2)\n lw a5, 20(t2)\n lw a6, 24(t2)\n lw a7, 28(t2)\n jalr t1\n"
        EACH(BACK_) " lw ra, 60(sp)\n addi sp, sp, 64\n ret\n");
/* CFL="-DRV_SPEED -URV_COUNT" check.sh: how many instructions a call takes, the original and the C (QEMU's -icount). What
 * leads in and out of both is in it, some 60 and 40: func_8005DA3C, which is one load, says how many */
#ifdef RV_SPEED
static uint64_t spent[MOST][2];
static uint32_t instret(void) { uint32_t v; __asm__ volatile("csrr %0, minstret" : "=r"(v)); return v; }
#define TIMED(H, WHICH, CALL) do { const uint32_t t_ = instret(); CALL; spent[(H) - g_rv_hle][WHICH] += instret() - t_; } while (0)
#else
static uint64_t spent[MOST][2];
#define TIMED(H, WHICH, CALL) CALL
#endif
static uint32_t run_c(const RvHle* h) {
#ifdef RV_SELF /* (how much two runs of the original differ: what is no mistake) */
    g_rv_enter(g_rv_lo + h->orig);
    return g_cpu.r[2];
#endif
    extern int32_t leftOver;
    leftOver = (int32_t)g_cpu.r[10]; /* (include/text.h: what the original finds in t2) */
    uint32_t a[12];
    for (int k = 0; k < 12; k++) a[k] = k >= h->args ? 0xBAD00000u + (uint32_t)k : k < 4 ? g_cpu.r[4 + k] : LW(g_cpu.r[29] + 4 * k); /* (as many as native.us.txt says) */
    uint32_t v;
#ifdef RV_SPEED
    if (!g_rv_trial) { TIMED(h, 1, v = rv_call_c((void*)h->fn, a, &g_cpu.r[16])); return v; }
#endif
    v = rv_call_c((void*)h->fn, a, &g_cpu.r[16]);
    return v;
}
static const RvHle* what_h;
static int what_c;
static void trace_run(uint32_t pc);
static void go(void) {
    if (what_c == 1) leave(0, run_c(what_h));
    if (what_c == 2) { trace_run(what_h->addr); leave(0, 0); }
    g_rv_enter(g_rv_lo + what_h->orig);
    leave(0, g_cpu.r[2]);
}
static int attempt(const RvHle* h, int c, uint32_t* v) { /* c: 0 the original, 1 the C, 2 the original, traced */
    what_h = h;
    what_c = c;
    int r = setjmp(out);
    if (!r) {
        g_rv_guard = 1;
        g_rv_trial = c == 1 ? 2 : 1;
        timer(c ? 800000 : 200000);
        __asm__ volatile("csrw mepc, %0; csrc mstatus, %1; mv sp, %2; mret" : : "r"(go), "r"(0x1800), "r"(stack + sizeof stack));
        __builtin_unreachable();
    }
    __asm__ volatile("csrw mie, zero");
    g_rv_trial = g_rv_guard = 0;
    *v = result;
    return r - 1;
}
/* the C in place (not a trial: it gets to the hardware), and why it did not come back */
static int c_in_place(const RvHle* h, uint32_t* v) {
    int r = setjmp(out);
    if (!r) {
        g_rv_guard = 1;
        timer(8000000);
        __asm__ volatile("csrs mstatus, %0" : : "r"(8));
        *v = run_c(h);
        r = 1;
    }
    __asm__ volatile("csrc mstatus, %0; csrw mie, zero" : : "r"(8));
    g_rv_guard = 0;
    return r - 1;
}

/* ---- its blocks ---- */
#ifdef RV_COUNT
static struct { int from, to; } span[MOST];
static uint8_t* hit; /* by stretch: compared */
static void spans(void) {
    hit = calloc(g_rv_nstretch, 1);
    for (unsigned i = 0; i < g_rv_nhle; i++) {
        const uint32_t a = g_rv_hle[i].addr;
        span[i].from = -1;
        for (uint32_t k = 0; k < g_rv_nstretch; k++)
            if (g_rv_stretch[k].pc >= a && g_rv_stretch[k].pc < a + 0x8000 && rv_same_function(g_rv_stretch[k].pc, a)) {
                if (span[i].from < 0) span[i].from = (int)k;
                span[i].to = (int)k + 1;
            }
    }
}
static void blocks_clear(int i) { for (int k = span[i].from; k >= 0 && k < span[i].to; k++) g_rv_stretch[k].count = 0; }
static int blocks_ran(int i) { /* how many are new */
    int n = 0;
    for (int k = span[i].from; k >= 0 && k < span[i].to; k++) if (g_rv_stretch[k].count && !hit[k]) { hit[k] = 1; n++; }
    return n;
}
static int check_only(int k) { /* only what the compiler checks at a division */
    const uint32_t pc = g_rv_stretch[k].pc, end = (uint32_t)k + 1 < g_rv_nstretch ? g_rv_stretch[k + 1].pc : pc + 4;
    for (uint32_t a = pc; a < end; a += 4) {
        const uint32_t w = rv_word(a);
        if (w && !(W_OP(w) == 0 && W_FN(w) == 13) && !((W_OP(w) == 15 || W_OP(w) == 9) && W_RT(w) == 1) && !(W_OP(w) == 5 && W_RT(w) == 1)) return 0;
    }
    return 1;
}
static int blocks_left(int i) {
    int n = 0;
    for (int k = span[i].from; k >= 0 && k < span[i].to; k++) n += !hit[k] && !check_only(k);
    return n;
}
#else
static void spans(void) {}
#define blocks_clear(i) ((void)0)
#define blocks_ran(i) 0
#define blocks_left(i) 1
#endif

/* ---- the comparison ---- */
/* (2 MB, six times a trial: with QEMU's vector instructions, some times faster) */
static void copy(void* to, const void* from, uint32_t bytes) {
    uint32_t n = bytes / 8, k;
    __asm__ volatile(".option push\n .option arch, +v\n"
                     "1: vsetvli %0, %1, e64, m8, ta, ma\n vle64.v v0, (%2)\n vse64.v v0, (%3)\n"
                     " sub %1, %1, %0\n slli %0, %0, 3\n add %2, %2, %0\n add %3, %3, %0\n bnez %1, 1b\n .option pop"
                     : "=&r"(k), "+r"(n), "+r"(from), "+r"(to) : : "memory");
}
static uint32_t differs(const void* a, const void* b, uint32_t bytes) { /* where first (a multiple of 8); bytes: nowhere */
    uint32_t n = bytes / 8, at = 0, k, f;
    __asm__ volatile(".option push\n .option arch, +v\n"
                     "1: vsetvli %0, %1, e64, m4, ta, ma\n vle64.v v0, (%3)\n vle64.v v8, (%4)\n vmsne.vv v16, v0, v8\n vfirst.m %5, v16\n"
                     " bgez %5, 2f\n sub %1, %1, %0\n add %2, %2, %0\n slli %0, %0, 3\n add %3, %3, %0\n add %4, %4, %0\n bnez %1, 1b\n li %5, 0\n"
                     "2: add %2, %2, %5\n .option pop"
                     : "=&r"(k), "+r"(n), "+r"(at), "+r"(a), "+r"(b), "=&r"(f) : : "memory");
    return at * 8;
}
static void take(int m) { copy(mem[m], g_ram, RAM_SIZE); memcpy(mem[m] + RAM_SIZE / 4, g_scratch, SCRATCH_SIZE); }
static void give(int m) { copy(g_ram, mem[m], RAM_SIZE); memcpy(g_scratch, mem[m] + RAM_SIZE / 4, SCRATCH_SIZE); }
/* (xsp and tmp: the call can come from an interrupt while the renderer runs, which has its $sp and where it returns to there) */
typedef struct { Cpu cpu; RtGte gte; uint32_t xsp, tmp[4], seed; } Rest;
static Rest rest(void) {
    Rest r = {.cpu = g_cpu, .gte = g_gte, .xsp = g_rv_page.z.xsp, .seed = g_rt_rand_seed};
    memcpy(r.tmp, g_rv_page.z.tmp, sizeof r.tmp);
    return r;
}
static void rest_back(const Rest* r) {
    memcpy(g_rv_page.z.tmp, r->tmp, sizeof r->tmp);
    g_rv_page.z.xsp = r->xsp;
    g_cpu = r->cpu; g_gte = r->gte; g_rt_rand_seed = r->seed; g_io_writes[0] = g_io_writes[1] = g_rt_rand_page[5] = 0; memset(g_rt_rand_page + 8, 0, 1056);
    g_cpu.budget = 1 << 30; /* (no time passes: no interrupts) */
}
/* (the address of a variable of the C's: in a trial, or in a call in place) */
static int on_c_stack(uint32_t v) { return v - CODE_FN(stack) < sizeof stack || v - (CODE_FN(__builtin_frame_address(0)) - 0x4000) < 0x8000; }
/* memory now (the original's) against mem[1] (the C's); from: mem[] of before; what: "call 5" */
/* --ignore 800B7810: a word that is not compared (known to be garbage: what an original function leaves of its stack), of the
 * scratchpad, too (1F800270); 1F800000-1F8003FC: from there to there; gte: all of the GTE's registers, gte20: one, as
 * gte_differs numbers them (nobody reads it before it is set again); gte:80052618: all that function leaves there */
static struct { uint32_t from, to; } ignored[40];
static uint32_t no_gte[40];
static int nno_gte;
static uint32_t word_at(uint32_t a) { return a >> 24 == 0x1F ? RAM_SIZE + (a & (SCRATCH_SIZE - 4)) : a & (RAM_SIZE - 4); }
static int nignored;
static uint8_t gte_ignored[sizeof(RtGte) / 4];
void rv_check_ignore(const char* s) {
    if (!strcmp(s, "gte")) { memset(gte_ignored, 1, sizeof gte_ignored); return; }
    if (!strncmp(s, "gte:", 4)) { if (nno_gte < 40) no_gte[nno_gte++] = strtoul(s + 4, NULL, 16); return; }
    if (!strncmp(s, "gte", 3)) { const uint32_t k = strtoul(s + 3, NULL, 10); if (k < sizeof gte_ignored) gte_ignored[k] = 1; return; }
    char* e;
    const uint32_t a = strtoul(s, &e, 16);
    if (nignored < 40) { ignored[nignored].from = word_at(a); ignored[nignored++].to = word_at(*e == '-' ? strtoul(e + 1, NULL, 16) : a); }
}
static int compare(const RvHle* h, const char* what, uint32_t sp, uint32_t v, uint32_t cv, const uint32_t* c, int from) {
    int d = h->result && v != cv;
    if (d) LOG("CHECK %08X, %s: result %08X, the C's %08X", (unsigned)h->addr, what, (unsigned)v, (unsigned)cv);
    if (c[1] != g_io_writes[0] || c[2] != g_io_writes[1]) {
        d++;
        LOG("CHECK %08X, %s: %u writes to the hardware, the C's %u%s", (unsigned)h->addr, what, (unsigned)g_io_writes[0], (unsigned)c[1], c[1] == g_io_writes[0] ? ", other ones" : "");
    }
    if (c[0] != g_rt_rand_seed) { d++; LOG("CHECK %08X, %s: rand() not called as often", (unsigned)h->addr, what); }
    sp -= RT_PTR(0);
    for (uint32_t k = 0; k < W && d < 6; k++) {
        if (k < RAM_SIZE / 4 && !(k & 1)) k += differs(g_ram + 4 * k, &mem[1][k], RAM_SIZE - 4 * k) / 4;
        if (k == W) break;
        const uint32_t now = k < RAM_SIZE / 4 ? ((uint32_t*)g_ram)[k] : ((uint32_t*)g_scratch)[k - RAM_SIZE / 4];
        if (now == mem[1][k] || (4 * k < sp + 16 && 4 * k >= sp - STACK)) continue;
        for (int q = 0; q < nignored; q++) if (4 * k >= ignored[q].from && 4 * k <= ignored[q].to) goto next;
        if (mem[1][k] - CODE_FN(g_rv_kept) < 256) continue; /* (the address of a KEPT variable; the original's is on the stack) */
        /* (where hand-written code keeps the caller's registers: return addresses, $sp, 0x1F8001FC.., 0x1F800238.., and the address of
         * a variable of the caller's: only said) */
        if (k >= RAM_SIZE / 4 && (now - CODE_FN(g_rv_lo) < RV_CODE_BYTES || mem[1][k] - CODE_FN(g_rv_lo) < RV_CODE_BYTES || (4 * k - RAM_SIZE) - 0x1FC < 0x24 || (4 * k - RAM_SIZE) - 0x238 < 0x10 ||
                                  (now - RT_PTR(sp - STACK) < STACK && (mem[1][k] - RT_PTR(sp - STACK) < STACK || on_c_stack(mem[1][k]))))) { registers[h - g_rv_hle]++; continue; }
        d++;
        LOG("CHECK %08X, %s: at %08X %08X, the C's %08X (before %08X)", (unsigned)h->addr, what,
               (unsigned)(k < RAM_SIZE / 4 ? 0x80000000u + 4 * k : 0x1F800000u + 4 * k - RAM_SIZE), (unsigned)now, (unsigned)mem[1][k], (unsigned)mem[from][k]);
    next:;
    }
    return d;
}

/* --dump: the first call that differs: what the memory was before it, as the C leaves it, and as the original does (RAM and
 * the scratchpad: dump0.bin to dump2.bin), and the arguments and the GTE's control registers (dump.txt) */
int g_rv_dump;
static void dump(const uint32_t* r, uint32_t sp) {
    if (g_rv_dump != 1) return;
    g_rv_dump = 2;
    take(3);
    for (int k = 0; k < 3; k++) {
        char name[] = "dump0.bin";
        name[4] += k;
        FILE* f = fopen(name, "wb");
        if (f) { fwrite(mem[k == 2 ? 3 : k], 1, RAM_SIZE + SCRATCH_SIZE, f); fclose(f); }
    }
    FILE* f = fopen("dump.txt", "w");
    if (!f) return;
    for (int k = 0; k < 12; k++) fprintf(f, "%08X\n", (unsigned)(k < 4 ? r[4 + k] : mem[0][(sp + 4 * k - RT_PTR(0)) / 4]));
    for (int k = 0; k < 32; k++) fprintf(f, "%08X\n", (unsigned)rt_gte_cread((unsigned)k));
    fclose(f);
}
static int gte_differs(const RvHle* h, const char* what, const RtGte* o, const RtGte* c) { /* (its registers) */
    if (!memcmp(o, c, sizeof *o)) return 0;
    for (int q = 0; q < nno_gte; q++) if (no_gte[q] == h->addr) return 0;
    char more[256] = "";
    uint32_t first = 0, n = 0;
    for (uint32_t k = 0; k < sizeof *o / 4; k++)
        if (((const uint32_t*)o)[k] != ((const uint32_t*)c)[k] && !gte_ignored[k]) {
            if (!n++) first = k;
            else if (n < 40) snprintf(more + strlen(more), sizeof more - strlen(more), " %u", (unsigned)k);
        }
    if (!n) return 0;
    LOG("CHECK %08X, %s: the GTE's word %u%s%s: %08X, the C's %08X", (unsigned)h->addr, what, (unsigned)first, n > 1 ? ", and" : "", more, (unsigned)((const uint32_t*)o)[first], (unsigned)((const uint32_t*)c)[first]);
    return 1;
}

/* ---- what to change ---- */
typedef struct { uint8_t done, nk, nf, ng; int32_t k[60]; struct { int16_t off; uint8_t size; } f[80]; struct { uint32_t a; uint8_t size; } g[60]; } Uses;
static Uses* uses;
static uint32_t end_of(uint32_t a) { const int f = rv_function(a); return f + 1 < RV_FUNCS_N ? rv_funcs[f + 1] : a + 0x400; }
static const Uses* uses_of(int i) {
    Uses* const u = &uses[i];
    if (u->done) return u;
    u->done = 1;
    uint32_t c[32] = {0}, known = 1;
    for (uint32_t pc = g_rv_hle[i].addr; pc < end_of(g_rv_hle[i].addr); pc += 4) {
        const uint32_t w = rv_word(pc), rs = W_RS(w), rt = W_RT(w), op = W_OP(w);
        const int32_t im = W_IMM(w);
        int32_t k = 0;
        uint32_t rd, wr;
        const int kind = rv_info(w, &rd, &wr);
        if (op == 10 || op == 11 || (op == 9 && !rs)) k = im;
        else if (op == 12 || op == 13 || op == 14) k = (int32_t)(w & 0xFFFF);
        else if (op == 15 && (w & 0xFFFF) && ((w & 0xFFFF) < 0x8001 || (w & 0xFFFF) > 0x801F)) k = (int32_t)(w << 16);
        if (k && u->nk < 60) u->k[u->nk++] = k;
        if (op >= 32 && op < 48 && rs != 29) {
            const uint8_t size = op == 32 || op == 36 || op == 40 ? 1 : op == 33 || op == 37 || op == 41 ? 2 : 4;
            if (known >> rs & 1 && rs) { if (u->ng < 60) { u->g[u->ng].a = c[rs] + (uint32_t)im; u->g[u->ng++].size = size; } }
            else if (u->nf < 80) { u->f[u->nf].off = (int16_t)im; u->f[u->nf++].size = size; }
        }
        const uint32_t val = op == 15 ? w << 16 : op == 9 ? c[rs] + (uint32_t)im : c[rs] | (w & 0xFFFF);
        const int kn = op == 15 || ((op == 9 || op == 13) && (known >> rs & 1) && rs);
        known &= ~wr;
        if (kn && rt) { known |= 1u << rt; c[rt] = val; }
        if (kind == K_JAL || kind == K_JALR) known &= 0xF0FF0001u;
    }
    return u;
}
/* what the original itself (not what it calls) reads, writes and compares: one instruction after the other */
typedef struct {
    int nr, ns, nc;
    struct { uint32_t a, v; uint8_t size; } r[240];  /* read, and not written before */
    struct { uint32_t a; uint8_t size; } s[160];
    struct { uint32_t a, b; } c[120];                /* branches' and SLTs' two sides */
    uint32_t sp;
    uint32_t seen[2][512];                           /* (addresses, hashed: already there) */
} Trace;
#ifdef RV_COUNT
#define tr ((Trace*)((uint8_t*)g_rv_stretch + 0x180000)) /* (where a trial may write) */
#else
#define tr ((Trace*)stack)
#endif
static int size_of(uint32_t w) { const uint32_t k = W_OP(w) & 7; return k == 0 || k == 4 ? 1 : k == 1 || k == 5 ? 2 : 4; }
static int marked(uint32_t* b, uint32_t a) { /* (and marks it) */
    const uint32_t h = (a * 2654435761u) >> 18, was = b[h >> 5] >> (h & 31) & 1;
    b[h >> 5] |= 1u << (h & 31);
    return (int)was;
}
static void trace_op(uint32_t pc) {
    const uint32_t w = rv_word(pc), op = W_OP(w), a = g_cpu.r[W_RS(w)], b = g_cpu.r[W_RT(w)], ea = a + (uint32_t)W_IMM(w);
    if (op >= 32 && op < 48 && ea - (tr->sp - STACK) >= STACK + 16) {
        const int size = size_of(w);
        const uint32_t at = ea & ~(uint32_t)(size - 1) & 0x7FFFFFFFu;
        if (op >= 40) {
            marked(tr->seen[0], at & ~3u);
            if (!marked(tr->seen[1], at) && tr->ns < 160) { tr->s[tr->ns].a = at; tr->s[tr->ns++].size = (uint8_t)size; }
        } else if (at >= 0x10000 && !marked(tr->seen[0], at & ~3u) && tr->nr < 240) { /* (through null: nothing to change there) */
            tr->r[tr->nr].a = at;
            tr->r[tr->nr].v = size == 4 ? LW(at) : size == 2 ? LHU(at) : LBU(at);
            tr->r[tr->nr++].size = (uint8_t)size;
        }
    }
    if (tr->nc < 120) {
        if (op == 0 && (W_FN(w) == 42 || W_FN(w) == 43)) { tr->c[tr->nc].a = a; tr->c[tr->nc++].b = b; }
        if (op == 10 || op == 11) { tr->c[tr->nc].a = a; tr->c[tr->nc++].b = (uint32_t)W_IMM(w); }
    }
    rv_cexec(pc);
}
static void trace_run(uint32_t pc) {
    uint32_t* const r = g_cpu.r;
    memset(tr, 0, sizeof *tr);
    tr->sp = r[29];
    for (int steps = 0; steps < 60000; steps++) {
        const uint32_t w = rv_word(pc);
        uint32_t rd, wr;
        const int k = rv_info(w, &rd, &wr);
        if (k == K_OP || k == K_TRAP) { trace_op(pc); pc += 4; continue; }
        const uint32_t a = rv_ptr_site(pc) == P_SIGN ? r[W_RS(w)] << 1 : r[W_RS(w)], b = W_OP(w) == 4 || W_OP(w) == 5 ? r[W_RT(w)] : 0;
        int taken = 1;
        uint32_t t = k == K_BRANCH ? W_BT(w, pc) : k == K_J || k == K_JAL ? W_JT(w, pc) : a;
        if (k == K_BRANCH) {
            switch (W_OP(w)) {
            case 1: taken = (W_RT(w) & 1) ? (int32_t)a >= 0 : (int32_t)a < 0; break;
            case 4: taken = a == b; break;
            case 5: taken = a != b; break;
            case 6: taken = (int32_t)a <= 0; break;
            default: taken = (int32_t)a > 0;
            }
            if (tr->nc < 120) { tr->c[tr->nc].a = a; tr->c[tr->nc++].b = b; }
        }
        trace_op(pc + 4);
        if (k == K_JAL || k == K_JALR) { rt_dispatch(k == K_JAL ? t : rv_guest(t)); pc += 8; continue; }
        if (!taken) { pc += 8; continue; }
        if (k == K_JR) {
            if (W_RS(w) == 31) return;
            t = rv_guest(t);
        }
        if (!rv_same_function(t, pc)) { rt_dispatch(t); return; }
        pc = t;
    }
}

static uint32_t rnd_s = 1;
static uint32_t rnd(uint32_t n) { rnd_s ^= rnd_s << 13; rnd_s ^= rnd_s >> 17; rnd_s ^= rnd_s << 5; return n ? rnd_s % n : rnd_s; } /* (0: any word) */
static int ptr(uint32_t v) { return v - RT_PTR(0x10000) < RAM_SIZE - 0x10000; }
static char changed[200];
static void note(const char* f, ...) {
    va_list ap;
    va_start(ap, f);
    const size_t n = strlen(changed);
    vsnprintf(changed + n, sizeof changed - n, f, ap);
    va_end(ap);
}
static uint32_t other(const Uses* u, uint32_t v, int size) {
    switch (rnd(15)) {
    case 0: return 0;
    case 1: return v + 1;
    case 2: return v - 1;
    case 3: return -v;
    case 4: case 5: return v ^ 1u << rnd(8 * (uint32_t)size);
    case 6: return rnd(8);
    case 7: return rnd(0x2000) - 0x1000;
    case 8: case 9: case 10: return u->nk ? v ^ (uint32_t)u->k[rnd(u->nk)] : v ^ 1; /* (flags it asks for) */
    default:
        if (!u->nk) return rnd(16);
        v = (uint32_t)u->k[rnd(u->nk)];
        return v + (rnd(3) ? 0 : rnd(3) - 1);
    }
}
static int poke(const Uses* u, uint32_t a, int size) {
    a = rv_host(a);
    if (a - RT_PTR(0x71590) >= RAM_SIZE - 0x71590 - 0x100 && a - CODE_FN(g_scratch) >= SCRATCH_SIZE) return 0; /* (not the code) */
    a &= ~(uint32_t)(size - 1);
    uint32_t v = size == 4 ? *(uint32_t*)a : size == 2 ? *(uint16_t*)a : *(uint8_t*)a;
    if (size == 4 && ptr(v)) { if (rnd(8)) return 0; v = 0; }
    else v = other(u, v, size);
    if (size == 4) *(uint32_t*)a = v;
    else if (size == 2) *(uint16_t*)a = (uint16_t)v;
    else *(uint8_t*)a = (uint8_t)v;
    note(" %08X.%c=%X", (unsigned)rv_guest(a), size == 4 ? 'w' : size == 2 ? 'h' : 'b', (unsigned)(size == 4 ? v : v & ((1u << 8 * size) - 1)));
    return 1;
}
static uint32_t* arg(int k) { return k < 4 ? &g_cpu.r[4 + k] : (uint32_t*)(g_cpu.r[29] + 4 * k); }
static void change(const RvHle* h, const Uses* u) {
    for (int n = 1 + (int)rnd(3), t = 0; n > 0 && t < 40; t++) {
        const uint32_t w = rnd(10);
        if (w < 2 && h->args) { /* an argument */
            const int k = (int)rnd((uint32_t)h->args);
            uint32_t* const p = arg(k);
            if (ptr(*p)) { if (rnd(12)) continue; *p = 0; }
            else *p = other(u, *p, 4);
            note(" a%d=%X", k, (unsigned)*p);
            n--;
        } else if (w < 5 && u->ng) { /* a variable */
            const int k = (int)rnd(u->ng);
            n -= poke(u, u->g[k].a, u->g[k].size);
        } else if (u->nf) { /* a field: of what an argument or a variable points to, or something there */
            uint32_t p = h->args && rnd(3) ? *arg((int)rnd((uint32_t)h->args)) : 0;
            if (!ptr(p) && u->ng) { const uint32_t a = rv_host(u->g[rnd(u->ng)].a) & ~3u; p = ptr(a) ? *(uint32_t*)a : 0; }
            if (!ptr(p) && (p & 0xFFFFFF) > 0x71590 && (p & 0xFFFFFF) < RAM_SIZE) p = 0; /* (24 bits) */
            for (int deep = (int)rnd(3); deep > 0 && ptr(p); deep--) {
                const uint32_t q = *(uint32_t*)((p + (uint32_t)u->f[rnd(u->nf)].off) & ~3u & 0x7FFFFFFFu);
                if (ptr(q)) p = q;
            }
            const int k = (int)rnd(u->nf);
            if (ptr(p)) n -= poke(u, p + (uint32_t)u->f[k].off, u->f[k].size);
        }
    }
}

/* A trial's input: what is changed in memory and the arguments, and what the original did with it. One that reached
 * blocks nobody had is kept, and others go on from there. (Of one call: the memory is another one at the next) */
typedef struct {
    int n, group; /* (of the SETs) */
    struct { uint32_t a, v; uint8_t size; } m[24];
    uint32_t r[4];
    char text[160];
    Trace t;
} Input;
static Input in[12];
static int nin;
static void put(uint32_t a, uint32_t v, int size) {
    if (size == 4) *(uint32_t*)a = v;
    else if (size == 2) *(uint16_t*)a = (uint16_t)v;
    else *(uint8_t*)a = (uint8_t)v;
}
static uint32_t get(uint32_t a, int size) { return size == 4 ? *(uint32_t*)a : size == 2 ? *(uint16_t*)a : *(uint8_t*)a; }
static int data(uint32_t a) { return a - RT_PTR(0x71590) < RAM_SIZE - 0x71590 - 0x100 || a - CODE_FN(g_scratch) < SCRATCH_SIZE; }
static void set(Input* e, uint32_t a, uint32_t v, int size) {
    if (!data(a) || e->n == 24) return;
    if (size < 4) v &= (1u << 8 * size) - 1;
    e->m[e->n].a = a;
    e->m[e->n].v = v;
    e->m[e->n++].size = (uint8_t)size;
    put(a, v, size);
    note(" %08X.%c=%X", (unsigned)rv_guest(a), size == 4 ? 'w' : size == 2 ? 'h' : 'b', (unsigned)v);
}
/* one more change, by what the original did with this input */
static void vary(const RvHle* h, const Uses* u, Input* e) {
    const Trace* const t = &e->t;
    const uint32_t how_ = rnd(20);
    if (t->nr && how_ < 13) {
        const int k = (int)rnd((uint32_t)t->nr), size = t->r[k].size;
        const uint32_t v = get(t->r[k].a, size);
        if (size == 4 && ptr(v)) { if (!rnd(6)) set(e, t->r[k].a, 0, 4); return; }
        if (how_ < 6 && t->nc) { /* so that two sides are the same, or nearly: as far as they are apart */
            const int c = (int)rnd((uint32_t)t->nc);
            uint32_t d = t->c[c].b - t->c[c].a;
            if (!rnd(4)) d = (uint32_t)((int32_t)d >> (1 + rnd(12)));
            if (!rnd(4)) d <<= 1 + rnd(12);
            set(e, t->r[k].a, (rnd(2) ? v + d : v - d) + (rnd(2) ? 0 : rnd(3) - 1), size);
        } else if (how_ < 8) { /* as another one is */
            const int j = (int)rnd((uint32_t)t->nr);
            const uint32_t x = get(t->r[j].a, t->r[j].size);
            if (!ptr(x)) set(e, t->r[k].a, x + (rnd(2) ? 0 : rnd(3) - 1), size);
        } else set(e, t->r[k].a, other(u, v, size), size);
    } else if (h->args && how_ < 16) {
        const int k = (int)rnd((uint32_t)h->args);
        uint32_t* const p = arg(k);
        uint32_t v = other(u, *p, 4);
        if (t->nc && rnd(2)) { const int c = (int)rnd((uint32_t)t->nc); v = *p + (t->c[c].b - t->c[c].a) * (rnd(2) ? 1u : 0xFFFFFFFFu) + (rnd(2) ? 0 : rnd(3) - 1); }
        if (ptr(*p)) { if (rnd(12)) return; v = 0; }
        if (k >= 4) { set(e, (uint32_t)(uintptr_t)p, v, 4); return; }
        *p = e->r[k] = v;
        note(" a%d=%X", k, (unsigned)v);
    } else change(h, u); /* (not kept) */
}
/* Memory the original does not look at: what it writes is something else before (a store of what is there already would
 * not be seen), and so is what lies next to all it touches (a store or a load too many) */
static void disturb(const Trace* t) {
    for (int k = 0; k < t->ns; k++) if (data(t->s[k].a)) {
        int read = 0;
        for (int j = 0; j < t->nr; j++) read |= (t->r[j].a & ~3u) == (t->s[k].a & ~3u);
        if (!read) put(t->s[k].a, rnd(0), t->s[k].size);
    }
    for (int k = 0; k < 30 && t->nr + t->ns; k++) {
        const int j = (int)rnd((uint32_t)(t->nr + t->ns));
        const uint32_t a = ((j < t->nr ? t->r[j].a : t->s[j - t->nr].a) & ~3u) + 4 * rnd(41) - 80;
        int touched = !data(a) || ptr(*(uint32_t*)a);
        for (int i = 0; i < t->nr && !touched; i++) touched = (t->r[i].a & ~3u) == a;
        if (!touched) *(uint32_t*)a = rnd(3) ? rnd(0) : rnd(0x10000);
    }
}
/* --set 80086354.w=80086414: what a variable is in the trials (an address of RAM becomes the host's); 3.w=5: the fourth
 * argument. --sets FILE: a line for each group of them, a name and then the SETs; a trial has one of the groups (a name
 * "8003ACA4:near": only this function's have it) */
#define SETS 120000
#define GROUPS 1000
static struct { uint32_t a, v; char size; } *sets;
static int nsets, plain; /* (the call as it is: without them) */
static struct { int from, to; uint32_t only; char name[24]; } groups[GROUPS];
static int ngroups, group; /* (this trial's) */
void rv_check_set(const char* s) {
    unsigned a, v;
    char size;
    if (!sets) sets = malloc(SETS * sizeof *sets);
    if (!ngroups) ngroups = 1;
    if (nsets < SETS && sscanf(s, "%x.%c=%x", &a, &size, &v) == 3) { sets[nsets].a = a; sets[nsets].size = size; sets[nsets++].v = rv_host(v); }
    groups[ngroups - 1].to = nsets;
}
void rv_check_sets(const char* name) {
    static char line[12000];
    FILE* const f = fopen(name, "r");
    if (!f) { printf("FATAL: no %s\n", name); return; }
    if (!ngroups) ngroups = 1; /* (the first one is that of --set, or none) */
    while (fgets(line, sizeof line, f) && ngroups < GROUPS) {
        char* t = strtok(line, " \n");
        if (!t) continue;
        unsigned only = 0;
        if (strchr(t, ':') && sscanf(t, "%x:", &only) == 1) t = strchr(t, ':') + 1;
        groups[ngroups].from = groups[ngroups].to = nsets;
        groups[ngroups].only = only;
        snprintf(groups[ngroups++].name, sizeof groups[0].name, "%s", t);
        while ((t = strtok(NULL, " \n"))) rv_check_set(t);
    }
    fclose(f);
}
static void start(const Input* e, const Rest* r) {
    give(0);
    rest_back(r);
    for (int k = groups[e->group].from; k < groups[e->group].to && !plain; k++) if (sets[k].a >= 16) put(rv_host(sets[k].a), sets[k].v, sets[k].size == 'w' ? 4 : sets[k].size == 'h' ? 2 : 1);
    for (int k = 0; k < 4; k++) g_cpu.r[4 + k] = e->r[k];
    for (int k = 0; k < e->n; k++) put(e->m[k].a, e->m[k].v, e->m[k].size);
    for (int k = groups[e->group].from; k < groups[e->group].to && !plain; k++) if (sets[k].a < 16) *arg((int)sets[k].a) = sets[k].v;
    strcpy(changed, e->text);
    group = plain ? 0 : e->group;
}
static int traced(int i, Input* e, const Rest* r) { /* 0: the original is all right with it */
    uint32_t v;
    start(e, r);
    const int bad_ = attempt(&g_rv_hle[i], 2, &v);
    memcpy(&e->t, tr, sizeof e->t);
    return bad_;
}
/* the state of memory now: the original with it, the C with it; 1: the original reached something new */
static int trial(int i, uint32_t n, const char* what) {
    const RvHle* const h = &g_rv_hle[i];
    uint32_t v = 0, cv = 0;
    if (changed[0]) g_rt_rand_seed = rnd(0); /* (another rand() in each, or all trials of a call go the same way after one) */
    const Rest at = rest();
    g_rt_rand_page[3] = rnd(0) >> 3;
    take(3);
    tried[i]++;
    blocks_clear(i);
    g_rt_rand_page[4] = 0;
    const int end = attempt(h, 0, &v);
    ended[i][end]++;
    if (end) {
        const uint32_t pc = g_rt_rand_page[4];
        if (pc && rv_same_function(pc, h->addr)) for (int k = 0; k < 6; k++) { if (!null_at[i][k]) null_at[i][k] = pc; if (null_at[i][k] == pc) break; }
        return 0;
    }
    take(2);
    const uint32_t o[3] = {g_rt_rand_seed, g_io_writes[0], g_io_writes[1]};
    const RtGte ogte = g_gte;
    give(3);
    rest_back(&at);
    const int e = attempt(h, 1, &cv);
    valid[i]++;
    const int more = blocks_ran(i);
    char s[260];
    snprintf(s, sizeof s, "%s %u changed%s%s%s", what, (unsigned)n, groups[group].name[0] ? " " : "", groups[group].name, changed);
    if (e) {
        tbad[i]++;
        if (e == R_TRAP) LOG("CHECK %08X, %s: the C meets %s (%08X at %08X of the program: addr2line)", (unsigned)h->addr, s, how[e], (unsigned)trap_at, (unsigned)trap_pc);
        else LOG("CHECK %08X, %s: the C meets %s", (unsigned)h->addr, s, how[e]);
        return more;
    }
    const uint32_t c[3] = {g_rt_rand_seed, g_io_writes[0], g_io_writes[1]};
    memcpy(g_rt_rand_page, o, sizeof o);
    take(1);
    give(2);
    tbad[i] += (compare(h, s, at.cpu.r[29], v, cv, c, 3) | gte_differs(h, s, &ogte, &g_gte)) != 0;
    return more;
}
/* so many trials around one call (or arguments made up) */
static void trials(int i, uint32_t n, const Rest* r, const char* what, int count) {
    const RvHle* const h = &g_rv_hle[i];
    const Uses* const u = uses_of(i);
    const int synthetic = what[0] == 's';
    static int mine[GROUPS];
    int nmine = 0;
    for (int k = 0; k < ngroups; k++) if (!groups[k].only || groups[k].only == h->addr) mine[nmine++] = k;
    nin = 1;
    in[0].n = in[0].group = 0;
    in[0].text[0] = 0;
    for (int k = 0; k < 4; k++) in[0].r[k] = r->cpu.r[4 + k];
    for (int t = 0; synthetic; t++) { /* (other functions' arguments, until the original can do something with them) */
        if (t == 40) return;
        in[0].n = 0;
        in[0].text[0] = 0;
        start(&in[0], r);
        for (int k = 0; k < h->args; k++) {
            uint32_t p = 0;
            for (int q = 0; q < 50 && !p; q++) {
                const int j = q < 25 ? i + (int)rnd(41) - 20 : (int)rnd(g_rv_nhle); /* (its neighbors', or anybody's) */
                if (j >= 0 && j < (int)g_rv_nhle && g_rv_hle[j].args > 0 && calls[j]) p = given[j][rnd(4)];
                else if (u->ng) { const uint32_t a = rv_host(u->g[rnd(u->ng)].a) & ~3u; if (ptr(a)) p = rnd(2) ? a : *(uint32_t*)a; }
            }
            if (p - (g_cpu.r[29] - 0x8000) < 0x9000) p = 0; /* (not the stack: the C's is elsewhere) */
            if (!ptr(p) || rnd(10) < 3) p = other(u, rnd(64), 4);
            if (k < 4) { in[0].r[k] = p; note(" a%d=%X", k, (unsigned)p); }
            else set(&in[0], (uint32_t)(uintptr_t)arg(k), p, 4);
        }
        strcpy(in[0].text, changed);
        if (!traced(i, &in[0], r)) break;
    }
    if (!synthetic) traced(i, &in[0], r);
    for (int t = 0; t < count && tbad[i] < MOST_BAD && ended[i][R_ENDLESS] < 20 + valid[i] / 4; t++) {
        quiet = tbad[i] >= SHOWN;
        static Input e;
        const int each = nmine > 1 && t <= 3 * nmine; /* (each group as it is, then twice with a change) */
        const Input* const from = each ? &in[0] : &in[rnd(3) ? (uint32_t)nin - 1 - rnd((uint32_t)(nin > 3 ? 3 : nin)) : rnd((uint32_t)nin)];
        e = *from;
        if (nmine > 1 && from == &in[0]) e.group = mine[t % nmine];
        plain = !t && !synthetic;
        start(&e, r);
        plain = 0;
        if (!(each && t <= nmine) && (t || synthetic)) for (int k = (int)rnd(3); k >= 0; k--) vary(h, u, &e); /* (first the call as it is: the only comparison for the hardware's) */
        snprintf(e.text, sizeof e.text, "%s", changed);
        if (rnd(4) && !(each && t <= nmine)) disturb(&from->t);
        if (trial(i, n, what) && nin < 12) {
            in[nin] = e;
            if (!traced(i, &in[nin], r)) nin++;
        }
    }
}

static int wanted(uint32_t a) {
    for (int k = 0; k < g_rv_nonly; k++) if (g_rv_only[k] == a) return 1;
    return !g_rv_nonly;
}
/* --keep N: every Nth call of the functions that are compared, with the memory before it and what the original has changed in
 * it, into keep.bin; --replay FILE...: those calls again, with this build's C (no game runs): replay.sh */
int g_rv_keep;
typedef struct { uint32_t addr, n, result, instructions, changed; Rest r; RtGte after; } Kept;
static void keep(uint32_t at, uint32_t n, const Rest* r, uint32_t instructions) {
    static FILE* f;
    if (!g_rv_keep || n % (uint32_t)g_rv_keep) return;
    if (!f && !(f = fopen("keep.bin", "wb"))) return;
    Kept k = {.addr = at, .n = n, .result = g_cpu.r[2], .instructions = instructions, .r = *r, .after = g_gte};
    take(3);
    for (uint32_t w = 0; w < W; w++) if (mem[3][w] != mem[0][w]) { mem[4][k.changed++] = w; }
    fwrite(&k, sizeof k, 1, f);
    fwrite(mem[0], 4, W, f);
    fwrite(mem[4], 4, k.changed, f);
    for (uint32_t w = 0; w < k.changed; w++) mem[4][w] = mem[3][mem[4][w]];
    fwrite(mem[4], 4, k.changed, f);
    fflush(f);
}
void rv_check_replay(const char* name) {
    FILE* f = fopen(name, "rb");
    Kept k;
    uint32_t calls_ = 0, bad_ = 0;
    uint64_t o = 0, c_ = 0;
    if (!f) { printf("no %s\n", name); return; }
    __asm__ volatile("csrs mstatus, %0" : : "r"(1 << 9));
    while (fread(&k, sizeof k, 1, f) == 1) {
        int i = 0;
        while (i < (int)g_rv_nhle && g_rv_hle[i].addr != k.addr) i++;
        if (fread(mem[0], 4, W, f) != W || fread(mem[3], 4, k.changed, f) != k.changed || fread(mem[4], 4, k.changed, f) != k.changed) break;
        if (i == (int)g_rv_nhle || !wanted(k.addr)) continue;
        const RvHle* const h = &g_rv_hle[i];
        give(0);
        rest_back(&k.r);
        uint32_t cv = 0;
        spent[i][1] = 0;
        const int e = c_in_place(h, &cv);
        const uint32_t c[3] = {g_rt_rand_seed, g_io_writes[0], g_io_writes[1]};
        const RtGte cgte = g_gte;
        take(1);
        give(0);
        for (uint32_t w = 0; w < k.changed; w++) *(mem[3][w] < RAM_SIZE / 4 ? (uint32_t*)g_ram + mem[3][w] : (uint32_t*)g_scratch + mem[3][w] - RAM_SIZE / 4) = mem[4][w];
        char what[20];
        snprintf(what, sizeof what, "call %u", (unsigned)k.n);
        if (e) LOG("CHECK %08X, %s: the C meets %s (%08X at %08X of the program: addr2line)", (unsigned)k.addr, what, how[e], (unsigned)trap_at, (unsigned)trap_pc);
        g_io_writes[0] = c[1];
        g_io_writes[1] = c[2];
        const int d = e ? 1 : (compare(h, what, k.r.cpu.r[29], k.result, cv, c, 0) | gte_differs(h, what, &k.after, &cgte)) != 0;
        if (d) dump(k.r.cpu.r, k.r.cpu.r[29]);
        calls_++;
        bad_ += d;
        o += k.instructions;
        c_ += spent[i][1];
        printf("%08X %s: %u instructions, the C %u%s\n", (unsigned)k.addr, what, (unsigned)k.instructions, (unsigned)spent[i][1], d ? ", differs" : "");
    }
    printf("REPLAYED %s: %u calls, %u differ; %llu instructions, the C %llu\n", name, (unsigned)calls_, (unsigned)bad_, (unsigned long long)o, (unsigned long long)c_);
    fclose(f);
}
void rv_checked(uint32_t at) {
    int i = 0;
    while (g_rv_hle[i].addr != at) i++;
    const RvHle* const h = &g_rv_hle[i];
    if (inside) { g_rv_enter(g_rv_lo + h->orig); return; }
    if (!uses) {
        __asm__ volatile("csrs mstatus, %0" : : "r"(1 << 9)); /* (the vector unit on) */
        uses = calloc(g_rv_nhle, sizeof *uses);
        spans();
        fences();
    }
    const uint32_t n = calls[i]++;
    memcpy(given[i], &g_cpu.r[4], 16); /* (for those nobody calls) */
    static uint32_t all;
    const int some = g_rv_trials && rt_frame_count() >= g_rv_late && ++all % 3000 == 0;
    const int own = wanted(at) && (n < RV_CHECK || n % 64 == 0);
    quiet = bad[i] >= SHOWN;
    if (!own && !some) { g_rv_enter(g_rv_lo + h->orig); return; }
    const Rest r = rest();
    const int budget = g_cpu.budget, last = !h->twice; /* (what talks to the hardware runs once, after the trials: what it calls is compared there) */
    take(0);
    inside = 1;
    if (own && h->twice) { /* (what talks to the hardware is not run twice; in trials it can be) */
        rest_back(&r);
        extern uint32_t g_rv_checking;
        g_rv_checking = at;
        uint32_t cv = 0;
        const int e = c_in_place(h, &cv);
        const uint32_t c[3] = {g_rt_rand_seed, g_io_writes[0], g_io_writes[1]};
        const RtGte cgte = g_gte;
        g_rv_checking = 0;
        take(1);
        give(0);
        rest_back(&r);
        blocks_clear(i);
        const uint64_t before = spent[i][0];
        TIMED(h, 0, g_rv_enter(g_rv_lo + h->orig));
        blocks_ran(i);
        keep(at, n, &r, (uint32_t)(spent[i][0] - before));
        char what[20];
        snprintf(what, sizeof what, "call %u", (unsigned)n);
        compared[i]++;
        if (e) LOG("CHECK %08X, %s: the C meets %s (%08X at %08X of the program: addr2line)", (unsigned)at, what, how[e], (unsigned)trap_at, (unsigned)trap_pc);
        const uint32_t was = bad[i];
        bad[i] += e ? 1 : (compare(h, what, r.cpu.r[29], g_cpu.r[2], cv, c, 0) | gte_differs(h, what, &g_gte, &cgte)) != 0;
        if (bad[i] != was) dump(r.cpu.r, r.cpu.r[29]);
    } else if (!last) {
        rest_back(&r);
        g_rv_enter(g_rv_lo + h->orig);
    }
    const Rest after = rest();
    if (g_rv_trials) {
        take(4);
        rnd_s = 1 + at * 31 + n * 7919;
        if (own && (!(n & (n - 1)) || (n % 37 == 0 && blocks_left(i) && tried[i] < 60u * (uint32_t)g_rv_trials)))
            trials(i, n, &r, "call", n < 4 ? 4 * g_rv_trials : g_rv_trials);
        if (some) /* one that nobody has called yet */
            for (unsigned k = 0, j = all / 3000; k < g_rv_nhle; k++) {
                const unsigned q = (j + k) % g_rv_nhle;
                if (g_rv_hle[q].args < 0 || valid[q] > 40u * (uint32_t)g_rv_trials || tried[q] > 200u * (uint32_t)g_rv_trials || tbad[q] >= MOST_BAD || ended[q][R_ENDLESS] > 20 + valid[q] / 4 || !wanted(g_rv_hle[q].addr)) continue;
                rnd_s = 1 + g_rv_hle[q].addr * 31 + all;
                trials((int)q, all, &r, "synthetic call", 4 * g_rv_trials);
                break;
            }
        give(4);
    }
    rest_back(&after);
    g_cpu.budget = last ? budget : after.cpu.budget + budget - (1 << 30);
    inside = 0;
    if (last) g_rv_enter(g_rv_lo + h->orig);
}
/* what came of it */
void rv_check_report(void) {
    for (unsigned i = 0; i < g_rv_nhle; i++) {
        const RvHle* const h = &g_rv_hle[i];
        if (h->args < 0 || !wanted(h->addr)) continue;
        printf("COMPARED %08X: %u of %u, %u differ; %u trials of %u, %u differ\n", (unsigned)h->addr, (unsigned)compared[i], (unsigned)calls[i], (unsigned)bad[i],
               (unsigned)valid[i], (unsigned)tried[i], (unsigned)tbad[i]);
#ifdef RV_SPEED
        if (compared[i]) printf("SPEED %08X: %u calls, the original %u instructions each, the C %u\n", (unsigned)h->addr, (unsigned)compared[i],
                                (unsigned)(spent[i][0] / compared[i]), (unsigned)(spent[i][1] / compared[i]));
#endif
        printf("ENDED %08X: %u %u %u %u; registers %u; null", (unsigned)h->addr, (unsigned)ended[i][1], (unsigned)ended[i][2], (unsigned)ended[i][3], (unsigned)ended[i][4], (unsigned)registers[i]);
        for (int k = 0; k < 6 && null_at[i][k]; k++) printf(" %X", (unsigned)(null_at[i][k] & 0xFFFFF));
        printf("\n");
#ifdef RV_COUNT
        if (!hit) continue;
        printf("BLOCKS %08X:", (unsigned)h->addr);
        for (int k = span[i].from; k >= 0 && k < span[i].to; k++) if (hit[k] || !check_only(k)) printf(" %s%X", hit[k] ? "+" : "-", (unsigned)(g_rv_stretch[k].pc & 0xFFFFF));
        printf("\n");
#endif
    }
}
#endif
