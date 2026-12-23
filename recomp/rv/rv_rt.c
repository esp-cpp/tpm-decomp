/* The runtime's side of the translated code (rv.h): calls through pointers, the runtime calling the game, and the
 * interpreter for what the code leaves out: accesses to the hardware's registers, rare instructions. */
#include "rv.h"

#include <stdlib.h>
#include <string.h>

#include "rt_internal.h"
#include "rt_platform.h"

RvPage g_rv_page __attribute__((aligned(4096)));
RvSeg g_rv_seg[RV_SEGS];
uint8_t *g_rv_lo, *g_rv_hi;
void (*g_rv_enter)(const void* host);
void (*g_rv_call)(void);

/* ---- instructions ---- */
int rv_info(uint32_t w, uint32_t* reads, uint32_t* writes) {
    const uint32_t s = 1u << W_RS(w), t = 1u << W_RT(w), d = 1u << W_RD(w);
    uint32_t r = 0, wr = 0;
    int k = K_OP;
    switch (W_OP(w)) {
    case 0:
        switch (W_FN(w)) {
        case 0: case 2: case 3: r = t; wr = d; break;
        case 8: r = s; k = K_JR; break;
        case 9: r = s; wr = d; k = K_JALR; break;
        case 12: case 13: k = K_TRAP; r = 0xFFFFFFFFu; wr = 1u << 2; break;
        case 16: case 18: wr = d; break;
        case 17: case 19: r = s; break;
        case 24: case 25: case 26: case 27: r = s | t; break;
        case 4: case 6: case 7: case 32: case 33: case 34: case 35: case 36: case 37: case 38: case 39: case 42: case 43:
            r = s | t; wr = d; break;
        default: k = K_TRAP; r = 0xFFFFFFFFu;
        }
        break;
    case 1:
        if ((W_RT(w) & ~17u) == 0) { k = K_BRANCH; r = s; if (W_RT(w) & 16) wr = 1u << 31; }
        else { k = K_TRAP; r = 0xFFFFFFFFu; }
        break;
    case 2: k = K_J; break;
    case 3: k = K_JAL; wr = 1u << 31; break;
    case 4: case 5: k = K_BRANCH; r = s | t; break;
    case 6: case 7: k = K_BRANCH; r = s; break;
    case 15: wr = t; break;
    case 8: case 9: case 10: case 11: case 12: case 13: case 14: r = s; wr = t; break;
    case 32: case 33: case 35: case 36: case 37: r = s; wr = t; break;
    case 34: case 38: r = s | t; wr = t; break;
    case 40: case 41: case 42: case 43: case 46: r = s | t; break;
    case 16:
        if (W_RS(w) == 0) wr = t;
        else if (W_RS(w) == 4) r = t;
        else if (!(W_RS(w) == 16 && W_FN(w) == 16)) { k = K_TRAP; r = 0xFFFFFFFFu; }
        break;
    case 18:
        if (W_RS(w) & 16) break;
        switch (W_RS(w)) {
        case 0: case 2: wr = t; break;
        case 4: case 6: r = t; break;
        default: k = K_TRAP; r = 0xFFFFFFFFu;
        }
        break;
    case 50: case 58: r = s; break;
    default: k = K_TRAP; r = 0xFFFFFFFFu;
    }
    *reads = r & ~1u;
    *writes = wr & ~1u;
    return k;
}

uint32_t rv_alu(uint32_t w, uint32_t a, uint32_t b) {
    const uint32_t im = (uint32_t)W_IMM(w), iu = w & 0xFFFF;
    switch (W_OP(w)) {
    case 0:
        switch (W_FN(w)) {
        case 0: return b << W_SA(w);
        case 2: return b >> W_SA(w);
        case 3: return (uint32_t)((int32_t)b >> W_SA(w));
        case 4: return b << (a & 31);
        case 6: return b >> (a & 31);
        case 7: return (uint32_t)((int32_t)b >> (a & 31));
        case 32: case 33: return a + b;
        case 34: case 35: return a - b;
        case 36: return a & b;
        case 37: return a | b;
        case 38: return a ^ b;
        case 39: return ~(a | b);
        case 42: return (int32_t)a < (int32_t)b;
        default: return a < b;
        }
    case 8: case 9: return a + im;
    case 10: return (int32_t)a < (int32_t)im;
    case 11: return a < im;
    case 12: return a & iu;
    case 13: return a | iu;
    case 14: return a ^ iu;
    default: return iu << 16;
    }
}

int rv_in(const uint32_t (*r)[2], int n, uint32_t pc) {
    for (int i = 0; i < n; i++)
        if (pc >= r[i][0] && pc < r[i][1]) return 1;
    return 0;
}
int rv_is_plain(uint32_t pc) { return rv_in(rv_plain_sp, RV_PLAIN_SP_N, pc); }
static int find(const uint32_t* t, int n, uint32_t a) { /* the last one <= a */
    int lo = 0, hi = n;
    while (lo < hi) {
        const int m = (lo + hi) / 2;
        if (t[m] <= a) lo = m + 1;
        else hi = m;
    }
    return lo - 1;
}
int rv_function(uint32_t a) { return find(rv_funcs, RV_FUNCS_N, a); }
int rv_same_function(uint32_t a, uint32_t b) { return rv_function(a) == rv_function(b); }
static int listed(const uint32_t* t, int n, uint32_t a) {
    const int k = find(t, n, a);
    return k >= 0 && t[k] == a;
}
int rv_flag_live(uint32_t pc) { return listed(rv_flag_live_at, RV_FLAG_LIVE_AT_N, pc); }
int rv_ptr_site(uint32_t pc) {
    return listed(rv_ptr24_at, RV_PTR24_AT_N, pc) ? P_POINTER : listed(rv_tag_at, RV_TAG_AT_N, pc) ? P_TAG_RS :
           listed(rv_tag_at, RV_TAG_AT_N, pc + 1) ? P_TAG_RT : listed(rv_link_at, RV_LINK_AT_N, pc) ? P_LINK :
           listed(rv_sign_at, RV_SIGN_AT_N, pc) ? P_SIGN : listed(rv_mark_at, RV_MARK_AT_N, pc) ? P_MARK :
           listed(rv_marked_at, RV_MARKED_AT_N, pc) ? P_MARKED : P_NONE;
}

/* ---- where the code is ---- */
static const void* host_of(uint32_t t, int rg) { /* for code of region rg */
    if (t - CODE_FN(g_rv_lo) < (uint32_t)(g_rv_hi - g_rv_lo)) return (const void*)(uintptr_t)t; /* a $ra of the code's */
    t = (rv_guest(t) & 0x1FFFFFFFu) | 0x80000000u;
    if (rv_region(t)) {
        if (rg) return !(t & 3) && g_rv_rg1[(t - RV_RG1_LO) >> 2] ? g_rv_lo + g_rv_rg1[(t - RV_RG1_LO) >> 2] : NULL;
        for (int i = 0; i < g_rv_ngate; i++) if (g_rv_gate[i].addr == t) return g_rv_lo + g_rv_gate[i].at;
        return NULL;
    }
    for (int i = 0; i < RV_SEGS; i++) {
        const RvSeg* s = &g_rv_seg[i];
        if (t - s->lo < s->hi - s->lo && !(t & 3) && s->map[(t - s->lo) >> 2]) return g_rv_lo + s->map[(t - s->lo) >> 2];
    }
    return NULL;
}
static int in_code(uint32_t t) {
    for (int i = 0; i < RV_SEGS; i++)
        if (t - g_rv_seg[i].lo < g_rv_seg[i].hi - g_rv_seg[i].lo) return !(t & 3);
    return 0;
}
int rv_ra_is(uint32_t guest) { return g_cpu.r[31] == CODE_FN(host_of(guest, 0)); }

const char* rt_name(uint32_t a) {
    static char buf[4][16];
    static int k;
    k = (k + 1) & 3;
    snprintf(buf[k], sizeof buf[k], "%08X", (unsigned)a);
    return buf[k];
}
int rt_dispatch_known(uint32_t t) { return host_of(t, 0) != NULL; }
void rt_dispatch(uint32_t t) {
    if (t == 0xA0 || t == 0xB0 || t == 0xC0) { rt_bios(t, g_cpu.r[9]); return; }
    const void* h = host_of(t, 0);
    if (!h) rt_fatal("call to %08X: no code there (ra %08X)", (unsigned)t, (unsigned)g_cpu.r[31]);
    g_rv_enter(h);
}

#define X(a, name, wrap) +1
enum { RV_HLES = 0 RV_HLE(X) }; /* (the decompiled functions are after them in g_rv_hle) */
#undef X
const void* rv_indirect(uint32_t t, int rg) {
    if (t == 0xA0 || t == 0xB0 || t == 0xC0) {
        rt_bios(t, g_cpu.r[9]);
        t = g_cpu.r[31];
    }
    const void* h = host_of(t, rg);
    if (h) return h;
    for (unsigned i = RV_HLES; i < g_rv_nhle; i++) /* (C stored a decompiled function's own address: include_asm.h's FN) */
        if (CODE_FN(g_rv_hle[i].fn) == t) return g_rv_lo + g_rv_hle[i].thunk;
    t = rv_guest(t);
    if (in_code(t)) return rv_interp(t);
#ifdef RV_CHECK
    extern uint32_t g_rv_checking;
    RT_LOG("CHECK %08X: FATAL in the C's run", (unsigned)g_rv_checking);
#endif
    rt_fatal("jump to %08X: no code there (ra %08X)", (unsigned)t, (unsigned)g_cpu.r[31]);
}

/* the replaced functions, and the originals some of those call */
#define X(a, name, wrap) void hle_##name(void);
RV_HLE(X)
#undef X
#define X(a, name, args, result, twice) void name(void);
RV_NATIVE(X)
#undef X
#define X(a, name, wrap) {a, hle_##name, wrap, -1},
#ifndef RV_CHECK
#define Y(a, name, args, result, twice) {a, name, 0, args, result, twice},
#else
#define Y(a, name, args, result, twice) {a, name, 1, args, result, twice, check_##name},
static void checked(uint32_t a);
#define Z(a, name, args, result, twice) static void check_##name(void) { checked(a); }
RV_NATIVE(Z)
#endif
RvHle g_rv_hle[] = {RV_HLE(X) RV_NATIVE(Y)};
#undef X
#undef Y
const unsigned g_rv_nhle = sizeof g_rv_hle / sizeof g_rv_hle[0];
static void original(uint32_t a) {
    for (unsigned i = 0; i < g_rv_nhle; i++)
        if (g_rv_hle[i].addr == a) { g_rv_enter(g_rv_lo + g_rv_hle[i].orig); return; }
}
void o_8006044C(void) { original(0x8006044Cu); }
void o_80060D38(void) { original(0x80060D38u); }
#ifdef RV_CHECK
/* testing: each decompiled function and the translated one it replaces, one after the other from the same memory. What
 * they leave behind has to be the same (the original's stays); below $sp, and in the arguments' places over it, nobody
 * looks. RV_CHECK: so many calls of each, then every 64th */
static uint32_t calls[1000], compared[1000], bad[1000];
uint32_t g_rv_checking; /* the function whose C runs */
void rv_checked(void) { /* what came of it */
    for (unsigned i = RV_HLES; i < g_rv_nhle; i++)
        RT_LOG("COMPARED %08X: %u of %u, %u differ", (unsigned)g_rv_hle[i].addr, (unsigned)compared[i], (unsigned)calls[i], (unsigned)bad[i]);
}
static void checked(uint32_t at) {
    static uint32_t* mem[2]; /* before, and the C's */
    static int inside; /* (what it calls is not tested in there) */
    int i = 0;
    while (g_rv_hle[i].addr != at) i++;
    const RvHle* const h = &g_rv_hle[i];
    enum { W = (RAM_SIZE + SCRATCH_SIZE) / 4 };
    if (inside) { g_rv_enter(g_rv_lo + h->orig); return; }
    const uint32_t n = calls[i]++;
    if (h->twice && bad[i] < 4 && (n < RV_CHECK || n % 64 == 0)) {
        for (int k = 0; k < 2; k++) if (!mem[k]) mem[k] = malloc(4 * W);
#define COPY(to, from, m, bytes) ((to) ? memcpy(mem[m], from, bytes) : memcpy(from, mem[m], bytes))
#define ALL(to, m) (COPY(to, g_ram, m, RAM_SIZE), (to) ? memcpy(mem[m] + RAM_SIZE / 4, g_scratch, SCRATCH_SIZE) : memcpy(g_scratch, mem[m] + RAM_SIZE / 4, SCRATCH_SIZE))
        const Cpu cpu = g_cpu;
        const RtGte gte = g_gte;
        extern uint32_t g_rt_rand_seed; /* (the BIOS's rand) */
        const uint32_t seed = g_rt_rand_seed;
        ALL(1, 0);
        inside = 1;
        g_cpu.budget = 1 << 30; /* (no time passes: no interrupts) */
        g_rv_checking = at;
        uint32_t a[12];
        for (int k = 0; k < 12; k++) a[k] = k < 4 ? cpu.r[4 + k] : LW(cpu.r[29] + 4 * k);
        const uint32_t v = ((uint32_t(*)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t))h->fn)(
            a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11]);
        g_rv_checking = 0;
        ALL(1, 1);
        ALL(0, 0);
        g_cpu = cpu;
        g_gte = gte;
        g_rt_rand_seed = seed;
        g_cpu.budget = 1 << 30;
        g_rv_enter(g_rv_lo + h->orig);
        g_cpu.budget += cpu.budget - (1 << 30);
        inside = 0;
        const uint32_t sp = cpu.r[29] - RT_PTR(0);
        int d = h->result && v != g_cpu.r[2];
        if (d) RT_LOG("CHECK %08X, call %u: result %08X, the C's %08X", (unsigned)h->addr, (unsigned)n, (unsigned)g_cpu.r[2], (unsigned)v);
        for (uint32_t k = 0; k < W && d < 6; k++) {
            const uint32_t now = k < RAM_SIZE / 4 ? ((uint32_t*)g_ram)[k] : ((uint32_t*)g_scratch)[k - RAM_SIZE / 4];
            if (now == mem[1][k] || (4 * k < sp + 16 && 4 * k >= sp - 0x4000)) continue;
            /* (where hand-written code keeps the caller's registers: return addresses, $sp, 0x1F8001FC..) */
            if (k >= RAM_SIZE / 4 && (now - CODE_FN(g_rv_lo) < RV_CODE_BYTES || mem[1][k] - CODE_FN(g_rv_lo) < RV_CODE_BYTES || (4 * k - RAM_SIZE) - 0x1FC < 0x24)) continue;
            d++;
            RT_LOG("CHECK %08X, call %u: at %08X %08X, the C's %08X (before %08X)", (unsigned)h->addr, (unsigned)n,
                   (unsigned)(k < RAM_SIZE / 4 ? 0x80000000u + 4 * k : 0x1F800000u + 4 * k - RAM_SIZE), (unsigned)now, (unsigned)mem[1][k], (unsigned)mem[0][k]);
        }
        compared[i]++;
        bad[i] += d != 0;
        return;
    }
    g_rv_enter(g_rv_lo + h->orig);
}
#endif
/* the movie player's decoder (rt_movie.c) */
void f_80161C94(void) { rt_dispatch(0x80161C94u); }
void f_80161CE0(void) { rt_dispatch(0x80161CE0u); }
void f_80161D08(void) { rt_dispatch(0x80161D08u); }

/* ---- the interpreter ---- */
/* A function's first two words are not the game's any more: AUIPC x6, JALR x6 to g_rv_call. The interpreter has them
 * from here. (Not the hand-written code's: that keeps tables between its functions, and reads them) */
#define RV_STAMP0 0x00000317u
#define RV_STAMP1 0x00030367u
static uint32_t (*stamped)[2]; /* by its number in rv_funcs; 0 0: not stamped */
static uint32_t word(uint32_t pc) {
    const uint32_t w = *(const uint32_t*)(g_ram + (pc & (RAM_SIZE - 1)));
    if (((w & 0xFFF) == RV_STAMP0 || (w & 0xFFFFF) == RV_STAMP1) && stamped && pc < rv_code[1][1]) {
        const int f = rv_function(pc);
        if (pc - rv_funcs[f] < 8 && stamped[f][0]) return stamped[f][(pc - rv_funcs[f]) >> 2];
    }
    return w;
}
static void rv_stamp(void) {
    if (!stamped) stamped = calloc(RV_FUNCS_N, sizeof *stamped);
    if (!stamped) rt_fatal("no memory");
    for (int f = 0; f < RV_FUNCS_N; f++) {
        const uint32_t a = rv_funcs[f];
        uint32_t* const p = (uint32_t*)(g_ram + (a & (RAM_SIZE - 1)));
        const uint32_t d = CODE_FN(g_rv_call) - CODE_FN(p);
        if (a >= rv_code[1][1] || rv_in(rv_hand, RV_HAND_N, a) || rv_region(a) || !host_of(a, 0) || (f + 1 < RV_FUNCS_N && rv_funcs[f + 1] - a < 8)) continue;
        memcpy(stamped[f], p, 8);
        p[0] = RV_STAMP0 | ((d + 0x800) & 0xFFFFF000u);
        p[1] = RV_STAMP1 | (d & 0xFFF) << 20;
    }
    plat_code_sync(g_ram + (rv_code[0][0] & (RAM_SIZE - 1)), rv_code[1][1] - rv_code[0][0]);
}

#ifdef RV_STRICT
/* testing: a pointer that is still the PlayStation's (it works here, in C, and nowhere else) */
static uint32_t guest_of(uint32_t h) { /* the label whose code is there */
    for (int i = 0; i < RV_SEGS; i++)
        for (uint32_t a = g_rv_seg[i].lo; a < g_rv_seg[i].hi; a += 4)
            if (g_rv_seg[i].map[(a - g_rv_seg[i].lo) >> 2] == h - CODE_FN(g_rv_lo)) return a;
    return h;
}
static void strict(uint32_t pc, uint32_t w, uint32_t ea) {
    static uint32_t seen[2000];
    static int n;
    if (!(W_IS_LOAD(w) && W_OP(w) != 18 && W_OP(w) != 16) && !(W_OP(w) >= 40 && W_OP(w) <= 46) && W_OP(w) != 50 && W_OP(w) != 58) return;
    if (rv_guest(ea) - rv_code[0][0] < rv_code[0][1] - rv_code[0][0] && !rv_in(rv_data_in_code, RV_DATA_IN_CODE_N, rv_guest(ea))) {
        static int m;
        static uint32_t had[64]; for (int i = 0; i < m; i++) if (had[i] == (rv_guest(ea) & ~63u)) return; if (m < 64) had[m++] = rv_guest(ea) & ~63u, RT_LOG("CODE %08X (function %08X): %08X", (unsigned)pc, (unsigned)rv_funcs[rv_function(pc)], (unsigned)rv_guest(ea));
    }
    if (ea - RT_PTR(0) < RAM_SIZE || (ea & 0x7FFFFFFFu) - CODE_FN(g_scratch) < SCRATCH_SIZE || (ea & 0x1FFFFFFFu) - 0x1F801000u < 0x2000u) return;
    const uint32_t f = rv_funcs[rv_function(pc)], key = ea < 0x1000 ? pc : f; /* (null: each place) */
    for (int i = 0; i < n; i++) if (seen[i] == key) return;
    if (n < 2000) seen[n++] = key;
    RT_LOG("%s %08X (function %08X, from %08X): %08X", ea < 0x1000 ? "NULL" : "STRICT", (unsigned)pc, (unsigned)f, (unsigned)guest_of(g_cpu.r[31]), (unsigned)ea);
}
/* and one whose top byte the game looks at (all of it by the interpreter: bench's --interp 80010000 80180000) */
static int is_ptr(uint32_t v) { return v - RT_PTR(0) < RAM_SIZE || v - CODE_FN(g_scratch) < SCRATCH_SIZE; }
static void strict_top(uint32_t pc, uint32_t w) {
    static uint32_t seen[1000];
    static int n;
    const uint32_t a = g_cpu.r[W_RS(w)], b = g_cpu.r[W_RT(w)];
    const int op = (int)W_OP(w), fn = (int)W_FN(w), pa = is_ptr(a), pb = is_ptr(b);
    const char* what = NULL;
    if (rv_ptr_site(pc) || !w) return;
    if (op == 1 || op == 6 || op == 7) { if (pa) what = "SIGN"; }
    else if (op == 43 && pb && ((a + (uint32_t)W_IMM(w)) & (RAM_SIZE - 1)) - 0x86824u < 0x20B0u) what = "LINK"; /* (the lists' heads) */
    else if (op == 0 && (fn == 2 || fn == 3) && pb && W_SA(w) > 15) what = "SHIFT";
    else if (op == 0 && fn == 0 && pb && W_SA(w)) what = "LEFT";
    else if (op == 0 && fn >= 32 && fn <= 39 && fn != 34 && fn != 35 && (pa || pb)) {
        const uint32_t o = pa ? b : a;
        if (pa && pb ? fn != 36 : fn == 36 ? (o >> 24) != 0xFF : !(o & 0xFFFFFF) && o) what = fn == 36 ? "AND" : "TOP";
    } else if (((op == 0 && (fn == 42 || fn == 43)) && pa != pb) || ((op == 10 || op == 11) && pa)) what = "LESS";
    else if (op == 0 && fn >= 24 && fn <= 27 && (pa || pb)) what = "MULDIV";
    if (!what) return;
    for (int i = 0; i < n; i++) if (seen[i] == pc) return;
    if (n < 1000) seen[n++] = pc;
    RT_LOG("%s %08X (function %08X): %08X %08X", what, (unsigned)pc, (unsigned)rv_funcs[rv_function(pc)], (unsigned)a, (unsigned)b);
}
#else
#define strict(pc, w, ea) ((void)0)
#define strict_top(pc, w) ((void)0)
#endif
/* a load's or a COP move's result, or an ALU one's (into *v: 1), or its effect (0) */
static int exec(uint32_t pc, uint32_t w, uint32_t* v) {
    uint32_t* const r = g_cpu.r;
    const uint32_t a = r[W_RS(w)], b = r[W_RT(w)], ea = a + (uint32_t)W_IMM(w);
    strict(pc, w, ea);
    strict_top(pc, w);
    switch (W_OP(w)) {
    case 0:
        switch (W_FN(w)) {
        case 12: rt_syscall(pc); return 0;
        case 13: rt_break(pc, w); return 0;
        case 16: *v = g_cpu.hi; return 1;
        case 18: *v = g_cpu.lo; return 1;
        case 17: g_cpu.hi = a; return 0;
        case 19: g_cpu.lo = a; return 0;
        case 24: { const int64_t m = (int64_t)(int32_t)a * (int32_t)b; g_cpu.lo = (uint32_t)m; g_cpu.hi = (uint32_t)(m >> 32); return 0; }
        case 25: { const uint64_t m = (uint64_t)a * b; g_cpu.lo = (uint32_t)m; g_cpu.hi = (uint32_t)(m >> 32); return 0; }
        case 26: DIV(a, b, &g_cpu.hi, &g_cpu.lo); return 0;
        case 27: DIVU(a, b, &g_cpu.hi, &g_cpu.lo); return 0;
        case 0: case 2: case 3: case 4: case 6: case 7: case 32: case 33: case 34: case 35: case 36: case 37: case 38:
        case 39: case 42: case 43: {
            const int p = rv_ptr_site(pc);
            *v = rv_alu(w, p == P_TAG_RS ? a & 0xFFFFFF : a, p == P_TAG_RT ? b & 0xFFFFFF : b);
            if (*v && p == P_POINTER) *v |= RV_PTR24;
            return 1;
        }
        }
        break;
    case 8: case 9: case 10: case 11: case 12: case 13: case 14: *v = rv_alu(w, a, b); return 1;
    case 15: *v = RV_RAW_LUI(pc, w) ? rv_alu(w, 0, 0) : rv_host(rv_alu(w, 0, 0)); return 1;
    case 32: *v = LB(ea); return 1;
    case 33: *v = LH(ea); return 1;
    case 34: *v = LWL(ea, b); return 1;
    case 35: *v = LW(ea); if (rv_ptr_site(pc) == P_MARK) *v |= 0x80000000u; return 1;
    case 36: *v = LBU(ea); return 1;
    case 37: *v = LHU(ea); return 1;
    case 38: *v = LWR(ea, b); return 1;
    case 40: SB(ea, b); return 0;
    case 41: SH(ea, b); return 0;
    case 42: SWL(ea, b); return 0;
    case 43: {
        const int p = rv_ptr_site(pc);
        SW(ea, p == P_LINK ? b & 0xFFFFFF : p == P_MARK ? b | 0x80000000u : b);
        return 0;
    }
    case 46: SWR(ea, b); return 0;
    case 50: rt_gte_write(W_RT(w), LW(ea)); return 0;
    case 58: SW(ea, rt_gte_read(W_RT(w))); return 0;
    case 16:
        if (W_RS(w) == 0) { *v = rt_mfc0(W_RD(w)); return 1; }
        if (W_RS(w) == 4) { rt_mtc0(W_RD(w), b); return 0; }
        if (W_RS(w) == 16 && W_FN(w) == 16) { rt_rfe(); return 0; }
        break;
    case 18:
        if (W_RS(w) & 16) { rt_gte_cmd(w & 0x1FFFFFF); return 0; }
        switch (W_RS(w)) {
        case 0: *v = rt_gte_read(W_RD(w)); return 1;
        case 2: *v = rt_gte_cread(W_RD(w)); return 1;
        case 4: rt_gte_write(W_RD(w), b); return 0;
        case 6: rt_gte_cwrite(W_RD(w), b); return 0;
        }
    }
    rt_invalid(pc, w);
    return 0;
}
static int dest(uint32_t w) {
    uint32_t r, wr;
    rv_info(w, &r, &wr);
    return wr ? __builtin_ctz(wr) : 0;
}
static void step(uint32_t pc) {
    const uint32_t w = word(pc);
    uint32_t v;
    if (exec(pc, w, &v) && dest(w)) g_cpu.r[dest(w)] = v;
}

uint32_t rv_io_lb(uint32_t a, uint32_t v) { return LB(a); }
uint32_t rv_io_lh(uint32_t a, uint32_t v) { return LH(a); }
uint32_t rv_io_lw(uint32_t a, uint32_t v) { return LW(a); }
uint32_t rv_io_lbu(uint32_t a, uint32_t v) { return LBU(a); }
uint32_t rv_io_lhu(uint32_t a, uint32_t v) { return LHU(a); }
uint32_t rv_io_sb(uint32_t a, uint32_t v) { SB(a, v); return 0; }
uint32_t rv_io_sh(uint32_t a, uint32_t v) { SH(a, v); return 0; }
uint32_t rv_io_sw(uint32_t a, uint32_t v) { SW(a, v); return 0; }

/* (the routines with $sp as a data register keep it in xsp; g_cpu's is the stack's) */
static uint32_t sp_in(int plain) {
    const uint32_t sp = g_cpu.r[29];
    if (plain) g_cpu.r[29] = g_rv_page.z.xsp;
    return sp;
}
static void sp_out(int plain, uint32_t sp) {
    if (!plain) return;
    g_rv_page.z.xsp = g_cpu.r[29];
    g_cpu.r[29] = sp;
}
#ifdef RV_COUNT /* bench: how often the interpreter runs from where */
uint32_t g_rv_count[2][1 << 19];
#define COUNT(k, pc) (g_rv_count[k][((pc) & (RAM_SIZE - 1)) >> 2]++)
/* the instructions in them (0 cexec, 1 interp, 2 indirect) */
uint64_t g_rv_in[3];
static uint32_t now_(void) { uint32_t l; __asm__ volatile("rdinstret %0" : "=r"(l)); return l; }
#define OTHERS ((uint32_t)(g_rt_prof.gpu + g_rt_prof.spu + g_rt_prof.cd))
#define TIMED(k, x) do { const uint32_t t_ = now_() - OTHERS; x; g_rv_in[k] += now_() - OTHERS - t_; } while (0)
#else
#define COUNT(k, pc) ((void)0)
#define TIMED(k, x) x
#endif
void rv_cexec(uint32_t pc) {
#ifdef RT_TRACE_CALLS
    if (pc & 1) { rt_trace_call(pc - 1); return; }
#endif
    COUNT(0, pc);
    const int plain = rv_is_plain(pc);
    const uint32_t sp = sp_in(plain);
    TIMED(0, step(pc));
    sp_out(plain, sp);
}

static const void* interp(uint32_t pc) {
    uint32_t* const r = g_cpu.r;
    const int plain = rv_is_plain(pc), rg = rv_region(pc);
    const uint32_t sp = sp_in(plain);
    const void* h = NULL;
    COUNT(1, pc);
    for (int first = 1;; first = 0) {
        if (!first && (h = host_of(pc, rg))) break;
        const uint32_t w = word(pc);
        uint32_t rd, wr, v = 0;
        const int k = rv_info(w, &rd, &wr);
        if (k == K_OP || k == K_TRAP) {
            const uint32_t w2 = word(pc + 4);
            uint32_t rd2, wr2;
            const int k2 = rv_info(w2, &rd2, &wr2);
            if (W_IS_LOAD(w) && k2 == K_OP && (wr & rd2) && !host_of(pc + 4, rg) &&
                !((W_OP(w) == 34 || W_OP(w) == 38) && (W_OP(w2) == 34 || W_OP(w2) == 38) && W_RT(w) == W_RT(w2))) {
                /* the load delay: the next instruction still sees the old value */
                const int d = dest(w);
                exec(pc, w, &v);
                step(pc + 4);
                if (!(wr2 >> d & 1)) r[d] = v;
                pc += 8;
                continue;
            }
            step(pc);
            pc += 4;
            continue;
        }
        /* a control transfer and its slot */
        const uint32_t a = rv_ptr_site(pc) == P_SIGN ? r[W_RS(w)] << 1 : r[W_RS(w)], b = r[W_RT(w)];
        strict_top(pc, w);
        uint32_t t = 0;
        int taken = 1;
        switch (k) {
        case K_BRANCH:
            t = W_BT(w, pc);
            switch (W_OP(w)) {
            case 1: taken = (W_RT(w) & 1) ? (int32_t)a >= 0 : (int32_t)a < 0; break;
            case 4: taken = a == b; break;
            case 5: taken = a != b; break;
            case 6: taken = (int32_t)a <= 0; break;
            default: taken = (int32_t)a > 0;
            }
            break;
        case K_J: case K_JAL: t = W_JT(w, pc); break;
        default: t = a;
        }
        step(pc + 4);
        if (!taken) { pc += 8; continue; }
        const int link = k == K_JAL || (k == K_JALR && W_RD(w) == 31) || (k == K_BRANCH && (W_RT(w) & 16) && W_OP(w) == 1);
        if (link) r[31] = CODE_FN(host_of(pc + 8, rg));
        if (k == K_JR || k == K_JALR) {
            sp_out(plain, sp);
            return rv_indirect(t, rg);
        }
        if (!link && t <= pc && rv_same_function(t, pc) && --g_cpu.budget < 0) rt_poll();
        pc = t;
    }
    sp_out(plain, sp);
    return h;
}

const void* rv_interp(uint32_t pc) {
    const void* h;
    TIMED(1, h = interp(pc));
    return h;
}

/* ---- start ---- */
/* Instructions of the game's that only make sense with the PlayStation's addresses, and what they are instead. The
 * start: the heap's first address without its segment (sll, srl by 3), and the bytes up to 2 MB from it. */
static const uint32_t patches[][2] = {
    {0x8005E218, 0}, {0x8005E21C, 0}, {0x8005E228, 0x3C038020}, {0x8005E250, 0}, {0x8005E254, 0}, {0x8005E258, 0x3C038020},
    {0x8002CB90, 0x3C040000}, /* (the packets' addresses given KSEG0's top bit, for a while) */
};
/* FMV.CPE has been loaded */
void rv_overlay_loaded(void) {
    for (int i = 0; i < RV_OVERLAY_PTRS_N; i++) {
        uint32_t* const p = (uint32_t*)(g_ram + (rv_overlay_ptrs[i] & (RAM_SIZE - 1)));
        *p = rv_host(*p);
    }
}
/* the pointers in data of the game's (guest addresses) */
static void rv_relocate(uint32_t from, uint32_t to) {
    for (uint32_t a = from; a < to; a += 4) {
        uint32_t* const p = (uint32_t*)(g_ram + (a & (RAM_SIZE - 1)));
        if (*p - 0x80010000u < RAM_SIZE - 0x10000u && !listed(rv_numbers, RV_NUMBERS_N, a)) *p = RT_PTR(*p);
    }
}
/* FMV.CPE, by the game's own file table (tools/recomp.py's disc_file) */
static uint8_t* overlay(uint32_t* bytes) {
    enum { TABLE = 0x800715A0, FILE_SECTORS = 0x8007793C };
    const uint32_t file000 = LW(FILE_SECTORS);
    for (uint32_t a = TABLE;; a += 24) {
        const uint32_t w = LW(a), size = LW(a + 4);
        const char* name = (const char*)g_ram + ((a + 8) & (RAM_SIZE - 1));
        if (name[0] <= 32 || name[0] > 126) return NULL;
        if (strncmp(name, "FMV.CPE", 16)) continue;
#define BCD(b) (((b) >> 4 & 15) * 10 + ((b) & 15))
        uint32_t lba = file000 + (BCD(w) * 60 + BCD(w >> 8)) * 75 + BCD(w >> 16) - 150;
        uint8_t* out = malloc((size + 2048 + 3) & ~3u);
        static uint8_t sector[2352];
        if (!out) return NULL;
        for (uint32_t n = 0; n < size; n += 2048, lba++) {
            if (plat_read_sector(lba, sector)) { free(out); return NULL; }
            memcpy(out + n, sector + 24, 2048);
        }
        memset(out + size, 0, 4);
        *bytes = (size + 3) & ~3u;
        return out;
    }
}
void rv_boot(void) {
    if ((RT_PTR(0) ^ CODE_FN(g_scratch)) >> 23 || RT_PTR(0) >> 22 & 3 || RT_PTR(0) >> 27 != 9)
        rt_fatal("guest RAM at %08X, the scratchpad at %08X: not where the game's pointers can be", (unsigned)RT_PTR(0), (unsigned)CODE_FN(g_scratch));
    uint32_t n = 0;
    uint8_t* o = overlay(&n);
    for (unsigned i = 0; i < sizeof patches / sizeof patches[0]; i++) *(uint32_t*)(g_ram + (patches[i][0] & (RAM_SIZE - 1))) = patches[i][1];
    if (!o) RT_LOG("no FMV.CPE on the disc: no movies");
    if (rv_translate(o, n)) rt_fatal("the game's code could not be translated");
    free(o);
    rv_stamp(); /* (the rest of the code stays: the interpreter reads it) */
    for (int k = 0; k < RV_DATA_IN_CODE_N; k++) if (rv_data_in_code[k][0] < 0x80160000u) rv_relocate(rv_data_in_code[k][0], rv_data_in_code[k][1]);
    rv_relocate(rv_code[0][1], rv_code[1][0]);
    rv_relocate(rv_code[1][1], 0x80086800u);
}
