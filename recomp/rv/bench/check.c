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

enum { MOST = 1200, W = (RAM_SIZE + SCRATCH_SIZE) / 4 };
uint32_t rv_word(uint32_t pc);
extern uint32_t g_rt_rand_page[1024];
#define g_rt_rand_seed g_rt_rand_page[0]
#define g_io_writes (g_rt_rand_page + 1) /* (bench_main.c) */
int g_rv_trials;           /* of each call that gets some */
uint32_t g_rv_only[256];   /* these functions; none: all */
int g_rv_nonly;
static uint32_t calls[MOST], compared[MOST], bad[MOST], tried[MOST], valid[MOST], tbad[MOST];
static int inside; /* (what it calls is not tested in there) */
static uint32_t mem[5][W]; /* before, the C's, the original's, a trial's start, after */
static uint32_t given[MOST][4]; /* the arguments each had last */

/* ---- one run, that may end badly: in user mode, where only the game's memory can be written ---- */
volatile int g_rv_trial; /* 1: the original's, 2: the C's (its own variables have addresses of the host's) */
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
#define NAPOT(p, bytes) ((uint32_t)(uintptr_t)(p) >> 2 | (((bytes) >> 3) - 1))
static void fences(void) {
    __asm__ volatile("csrw pmpaddr2, %0; csrw pmpaddr3, %1; csrw pmpaddr4, %2" : : "r"(NAPOT(g_ram, RAM_SIZE)), "r"(NAPOT(&g_rv_page, 4096)), "r"(NAPOT(stack, sizeof stack)));
    __asm__ volatile("csrw pmpaddr5, %0; csrw pmpaddr6, %1; csrw pmpaddr7, %2" : :
#ifdef RV_COUNT
                     "r"(NAPOT(g_rv_stretch, 0x200000)),
#else
                     "r"(NAPOT(stack, sizeof stack)),
#endif
                     "r"(NAPOT(g_rt_rand_page, 4096)), "r"(NAPOT(0x4A000000u, 0x2000000)));
    __asm__ volatile("csrs pmpcfg0, %0; csrw pmpcfg1, %1; csrw mcounteren, 7" : : "r"(0x1B1F0000u), "r"(0x1D1B1B1Bu)); /* (the rest to read and run) */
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
typedef uint32_t (*Fn)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
static uint32_t run_c(const RvHle* h) {
    uint32_t a[12];
    for (int k = 0; k < 12; k++) a[k] = k < 4 ? g_cpu.r[4 + k] : LW(g_cpu.r[29] + 4 * k);
    return ((Fn)h->fn)(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11]);
}
static const RvHle* what_h;
static int what_c;
static void go(void) {
    if (what_c) leave(0, run_c(what_h));
    g_rv_enter(g_rv_lo + what_h->orig);
    leave(0, g_cpu.r[2]);
}
static int attempt(const RvHle* h, int c, uint32_t* v) {
    what_h = h;
    what_c = c;
    int r = setjmp(out);
    if (!r) {
        g_rv_trial = 1 + c;
        timer(c ? 800000 : 200000);
        __asm__ volatile("csrw mepc, %0; csrc mstatus, %1; mv sp, %2; mret" : : "r"(go), "r"(0x1800), "r"(stack + sizeof stack));
        __builtin_unreachable();
    }
    __asm__ volatile("csrw mie, zero");
    g_rv_trial = 0;
    *v = result;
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
typedef struct { Cpu cpu; RtGte gte; uint32_t seed; } Rest;
static Rest rest(void) { return (Rest){g_cpu, g_gte, g_rt_rand_seed}; }
static void rest_back(const Rest* r) { g_cpu = r->cpu; g_gte = r->gte; g_rt_rand_seed = r->seed; g_io_writes[0] = g_io_writes[1] = 0; g_cpu.budget = 1 << 30; } /* (no time passes: no interrupts) */
/* memory now (the original's) against mem[1] (the C's); from: mem[] of before; what: "call 5" */
static int compare(const RvHle* h, const char* what, uint32_t sp, uint32_t v, uint32_t cv, const uint32_t* c, int from) {
    int d = h->result && v != cv;
    if (d) RT_LOG("CHECK %08X, %s: result %08X, the C's %08X", (unsigned)h->addr, what, (unsigned)v, (unsigned)cv);
    if (c[1] != g_io_writes[0] || c[2] != g_io_writes[1]) {
        d++;
        RT_LOG("CHECK %08X, %s: %u writes to the hardware, the C's %u%s", (unsigned)h->addr, what, (unsigned)g_io_writes[0], (unsigned)c[1], c[1] == g_io_writes[0] ? ", other ones" : "");
    }
    if (c[0] != g_rt_rand_seed) { d++; RT_LOG("CHECK %08X, %s: rand() not called as often", (unsigned)h->addr, what); }
    sp -= RT_PTR(0);
    for (uint32_t k = 0; k < W && d < 6; k++) {
        if (k < RAM_SIZE / 4 && !(k & 1)) k += differs(g_ram + 4 * k, &mem[1][k], RAM_SIZE - 4 * k) / 4;
        if (k == W) break;
        const uint32_t now = k < RAM_SIZE / 4 ? ((uint32_t*)g_ram)[k] : ((uint32_t*)g_scratch)[k - RAM_SIZE / 4];
        if (now == mem[1][k] || (4 * k < sp + 16 && 4 * k >= sp - 0x4000)) continue;
        /* (where hand-written code keeps the caller's registers: return addresses, $sp, 0x1F8001FC..) */
        if (k >= RAM_SIZE / 4 && (now - CODE_FN(g_rv_lo) < RV_CODE_BYTES || mem[1][k] - CODE_FN(g_rv_lo) < RV_CODE_BYTES || (4 * k - RAM_SIZE) - 0x1FC < 0x24)) continue;
        d++;
        RT_LOG("CHECK %08X, %s: at %08X %08X, the C's %08X (before %08X)", (unsigned)h->addr, what,
               (unsigned)(k < RAM_SIZE / 4 ? 0x80000000u + 4 * k : 0x1F800000u + 4 * k - RAM_SIZE), (unsigned)now, (unsigned)mem[1][k], (unsigned)mem[from][k]);
    }
    return d;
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
static uint32_t rnd_s = 1;
static uint32_t rnd(uint32_t n) { rnd_s ^= rnd_s << 13; rnd_s ^= rnd_s >> 17; rnd_s ^= rnd_s << 5; return n ? rnd_s % n : 0; }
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

/* from mem[0] and r, something changed */
static void trial(int i, uint32_t n, const Rest* r, const char* what, int t) {
    const RvHle* const h = &g_rv_hle[i];
    uint32_t v = 0, cv = 0;
    give(0);
    rest_back(r);
    changed[0] = 0;
    if (what[0] == 's') { /* (nobody's call: other functions' arguments) */
        for (int k = 0; k < h->args; k++) {
            uint32_t p = 0;
            for (int q = 0; q < 50 && !p; q++) {
                const int j = i + (int)rnd(41) - 20;
                if (j >= 0 && j < (int)g_rv_nhle && g_rv_hle[j].args > 0 && calls[j]) p = given[j][rnd(4)];
                else if (uses_of(i)->ng) { const uint32_t a = rv_host(uses[i].g[rnd(uses[i].ng)].a) & ~3u; if (ptr(a)) p = rnd(2) ? a : *(uint32_t*)a; }
            }
            if (p - (g_cpu.r[29] - 0x8000) < 0x9000) p = 0; /* (not the stack: the C's is elsewhere) */
            if (!ptr(p) || rnd(10) < 3) p = other(uses_of(i), rnd(64), 4);
            *arg(k) = p;
            note(" a%d=%X", k, (unsigned)p);
        }
        if (rnd(3)) change(h, uses_of(i));
    } else if (h->twice || t) change(h, uses_of(i)); /* (the hardware's: once as it is) */
    const Rest at = rest();
    g_rt_rand_page[3] = rnd(0) >> 3;
    take(3);
    tried[i]++;
    blocks_clear(i);
    if (attempt(h, 0, &v)) return;
    take(2);
    const uint32_t o[3] = {g_rt_rand_seed, g_io_writes[0], g_io_writes[1]};
    give(3);
    rest_back(&at);
    const int e = attempt(h, 1, &cv);
    valid[i]++;
    blocks_ran(i);
    char s[260];
    snprintf(s, sizeof s, "%s %u changed%s", what, (unsigned)n, changed);
    if (e) {
        tbad[i]++;
        if (e == R_TRAP) RT_LOG("CHECK %08X, %s: the C meets %s (%08X at %08X of the program: addr2line)", (unsigned)h->addr, s, how[e], (unsigned)trap_at, (unsigned)trap_pc);
        else RT_LOG("CHECK %08X, %s: the C meets %s", (unsigned)h->addr, s, how[e]);
        return;
    }
    const uint32_t c[3] = {g_rt_rand_seed, g_io_writes[0], g_io_writes[1]};
    memcpy(g_rt_rand_page, o, sizeof o);
    take(1);
    give(2);
    tbad[i] += compare(h, s, at.cpu.r[29], v, cv, c, 3) != 0;
}

static int wanted(uint32_t a) {
    for (int k = 0; k < g_rv_nonly; k++) if (g_rv_only[k] == a) return 1;
    return !g_rv_nonly;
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
    const int some = g_rv_trials && ++all % 3000 == 0;
    const int own = wanted(at) && bad[i] < 4 && (n < RV_CHECK || n % 64 == 0);
    if (!own && !some) { g_rv_enter(g_rv_lo + h->orig); return; }
    const Rest r = rest();
    const int budget = g_cpu.budget;
    take(0);
    inside = 1;
    if (own && h->twice) { /* (what talks to the hardware is not run twice; in trials it can be) */
        rest_back(&r);
        extern uint32_t g_rv_checking;
        g_rv_checking = at;
        const uint32_t cv = run_c(h), c[3] = {g_rt_rand_seed, g_io_writes[0], g_io_writes[1]};
        g_rv_checking = 0;
        take(1);
        give(0);
        rest_back(&r);
        blocks_clear(i);
        g_rv_enter(g_rv_lo + h->orig);
        blocks_ran(i);
        char what[20];
        snprintf(what, sizeof what, "call %u", (unsigned)n);
        compared[i]++;
        bad[i] += compare(h, what, r.cpu.r[29], g_cpu.r[2], cv, c, 0) != 0;
    } else {
        rest_back(&r);
        g_rv_enter(g_rv_lo + h->orig);
    }
    const Rest after = rest();
    if (g_rv_trials) {
        take(4);
        rnd_s = 1 + at * 31 + n * 7919;
        if (own && (!(n & (n - 1)) || (n % 37 == 0 && blocks_left(i) && tried[i] < 60u * (uint32_t)g_rv_trials)))
            for (int t = 0; t < g_rv_trials && tbad[i] < 4; t++) trial(i, n, &r, "call", t);
        if (some) /* one that nobody has called yet */
            for (unsigned k = 0, j = all / 3000; k < g_rv_nhle; k++) {
                const unsigned q = (j + k) % g_rv_nhle;
                if (g_rv_hle[q].args < 0 || calls[q] || !wanted(g_rv_hle[q].addr) || tried[q] > 60u * (uint32_t)g_rv_trials) continue;
                rnd_s = 1 + g_rv_hle[q].addr * 31 + all;
                for (int t = 0; t < 2 * g_rv_trials && tbad[q] < 4; t++) trial((int)q, all, &r, "synthetic call", t);
                break;
            }
        give(4);
    }
    rest_back(&after);
    g_cpu.budget = after.cpu.budget + budget - (1 << 30);
    inside = 0;
}
/* what came of it */
void rv_check_report(void) {
    for (unsigned i = 0; i < g_rv_nhle; i++) {
        const RvHle* const h = &g_rv_hle[i];
        if (h->args < 0 || !wanted(h->addr)) continue;
        printf("COMPARED %08X: %u of %u, %u differ; %u trials of %u, %u differ\n", (unsigned)h->addr, (unsigned)compared[i], (unsigned)calls[i], (unsigned)bad[i],
               (unsigned)valid[i], (unsigned)tried[i], (unsigned)tbad[i]);
#ifdef RV_COUNT
        if (!hit) continue;
        printf("BLOCKS %08X:", (unsigned)h->addr);
        for (int k = span[i].from; k >= 0 && k < span[i].to; k++) if (hit[k] || !check_only(k)) printf(" %s%X", hit[k] ? "+" : "-", (unsigned)(g_rv_stretch[k].pc & 0xFFFFF));
        printf("\n");
#endif
    }
}
#endif
