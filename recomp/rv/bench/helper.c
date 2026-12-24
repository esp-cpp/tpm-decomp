/* The drawing's helper (rt_gpu_helper) on the bench's machine, two ways:
 *
 * --helper SHARE: on the one hart there is, as if it were on another core. Each of the two has a clock of its own, in
 *   instructions, and the one that is behind runs, for some thousands of them (the timer's interrupt changes over, anywhere).
 *   The helper runs SHARE % of the time, in pieces of 2 to 5 ms of the board's, and until it is done when it is boosted.
 *   plat_time_us is the clock of who asks: what a list takes is what it would with two cores. 0: any share, pieces and
 *   changes from 100 instructions on, to try what can go wrong. -1: it gets no bands.
 * --hart: on a second hart (HARTS=2 run.sh, a build with -DBENCH_HARTS): two real ones, and no two runs the same.
 *
 * Now and then at a vblank the helper is stopped and started again, or gets no bands. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../runtime/rt_platform.h"
#include "helper.h"

#define MS 190000 /* the board's instructions in one (400 MHz, 2.1 cycles each) */
#ifdef BENCH_HARTS
static int core_of[2];
int* bench_core(void) { uint32_t h; __asm__("csrr %0, mhartid" : "=r"(h)); return &core_of[h & 1]; }
#define THIS_CORE (*bench_core())
#else
extern int psyz_host_core;
#define THIS_CORE psyz_host_core
#endif

typedef struct {
    uint32_t x[32], f[32], fcsr, mepc, mstatus; /* (helper_trap knows where) */
    int core;
    uint64_t at, ran; /* its clock; what it has run */
} Thread;
static Thread thread[2]; /* the bench's own (the game, a worker), the helper */
static uint32_t helper_stack[4096] __attribute__((aligned(16)));
uint32_t helper_trap_stack[1024] __attribute__((aligned(16)));
static int cur, simulated, share, second;
static volatile int sleeps, woken, waits, boosted; /* the helper; the worker, for it */
static uint64_t since, piece, piece_end, waited, late;
static uint32_t seed = 1;
static uint32_t rnd(uint32_t n) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed % n; }

static uint64_t instret(void) {
    uint32_t h, l, h2;
    do { __asm__ volatile("rdinstreth %0; rdinstret %1; rdinstreth %2" : "=r"(h), "=r"(l), "=r"(h2)); } while (h != h2);
    return (uint64_t)h << 32 | l;
}
static int this_hart(void) { uint32_t h; __asm__("csrr %0, mhartid" : "=r"(h)); return (int)h; }
static uint32_t irq_off(void) { uint32_t m; __asm__ volatile("csrrci %0, mstatus, 8" : "=r"(m)); return m & 8; }
static void irq_back(uint32_t m) { __asm__ volatile("csrs mstatus, %0" : : "r"(m)); }

/* when it can run on, from when it wants to: in one of its pieces */
static uint64_t in_piece(uint64_t at) {
    if (boosted || share == 100) return at;
    while (at >= piece_end) {
        const int s = share ? share : 5 + (int)rnd(90);
        const uint32_t n = share ? 2 * MS + rnd(3 * MS) : 100 + rnd(rnd(4) ? 5000 : MS);
        piece = piece_end + (uint64_t)n * (100 - s) / s;
        piece_end = piece + n;
    }
    return at < piece ? piece : at;
}
static void timer(uint64_t in) { /* (100 instructions a tick) */
    volatile uint32_t* const cmp = (volatile uint32_t*)0x2004000;
    volatile uint32_t* const now = (volatile uint32_t*)0x200BFF8;
    const uint64_t t = ((uint64_t)now[1] << 32 | now[0]) + in / 100 + 1;
    cmp[1] = ~0u;
    cmp[0] = (uint32_t)t;
    cmp[1] = (uint32_t)(t >> 32);
}
/* a trap: who runs on */
__attribute__((used)) Thread* helper_sched(uint32_t cause) {
    Thread *const me = &thread[cur], *const a = &thread[0], *const b = &thread[1];
    const uint64_t n = instret() - since - 160; /* (less the changing over itself) */
    me->at += n;
    me->ran += n;
    me->core = THIS_CORE;
    if (cause == 11) me->mepc += 4;
    else if (cause != 0x80000007u) {
        printf("TRAP at %08x cause %x in thread %d\n", (unsigned)me->mepc, (unsigned)cause, cur);
        exit(99);
    }
    if (sleeps && waits) { /* (nobody woke the worker: its tick does) */
        waits = 0;
        late++;
        a->at = (a->at > b->at ? a->at : b->at) + MS;
    }
    const uint32_t q = share ? 20000 : 100 + rnd(rnd(3) ? 1000 : 50000);
    uint64_t left = 0;
    cur = 0;
    if (!sleeps) {
        const uint64_t start = in_piece(b->at);
        if (waits || start <= a->at) {
            cur = 1;
            b->at = start;
            left = waits ? ~0ull : a->at - start + q;
            if (!boosted && share != 100 && piece_end - start < left) left = piece_end - start;
        } else {
            left = start - a->at + q;
        }
    }
    if (left && left != ~0ull) {
        timer(left);
        __asm__ volatile("csrw mie, %0" : : "r"(0x80));
    } else {
        __asm__ volatile("csrw mie, zero");
    }
    THIS_CORE = thread[cur].core;
    since = instret();
    return &thread[cur];
}
__asm__(".text\n.balign 4\n.globl helper_trap\nhelper_trap:\n"
        "csrrw t0, mscratch, t0\n"
        "sw x1, 4(t0)\nsw x2, 8(t0)\nsw x3, 12(t0)\nsw x4, 16(t0)\nsw x6, 24(t0)\nsw x7, 28(t0)\n"
        ".irp r,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\nsw x\\r, 4*\\r(t0)\n.endr\n"
        "csrr t1, mscratch\nsw t1, 20(t0)\ncsrw mscratch, t0\n"
        ".irp r,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\nfsw f\\r, 128+4*\\r(t0)\n.endr\n"
        "csrr t1, fcsr\nsw t1, 256(t0)\ncsrr t1, mepc\nsw t1, 260(t0)\ncsrr t1, mstatus\nsw t1, 264(t0)\n"
        ".option push\n.option norelax\nla gp, __global_pointer$\nla sp, helper_trap_stack + 4096\n.option pop\n"
        "csrr a0, mcause\ncall helper_sched\nmv t0, a0\ncsrw mscratch, t0\n"
        "lw t1, 256(t0)\ncsrw fcsr, t1\nlw t1, 260(t0)\ncsrw mepc, t1\nlw t1, 264(t0)\ncsrw mstatus, t1\n"
        ".irp r,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\nflw f\\r, 128+4*\\r(t0)\n.endr\n"
        "lw x1, 4(t0)\nlw x2, 8(t0)\nlw x3, 12(t0)\nlw x4, 16(t0)\nlw x6, 24(t0)\nlw x7, 28(t0)\n"
        ".irp r,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\nlw x\\r, 4*\\r(t0)\n.endr\n"
        "lw t0, 20(t0)\nmret\n");
static void yield(void) { __asm__ volatile("ecall" : : : "memory"); }

/* ---- the helper's life ---- */
static volatile int stop, out = 1;
static void helper_main(void) {
    for (;;) {
        out = 0;
        rt_gpu_helper(&stop);
        out = 1;
        while (stop) plat_gpu_helper_wait();
    }
}
void plat_gpu_helper_wake(void) {
    __atomic_store_n(&woken, 1, __ATOMIC_SEQ_CST);
    if (!simulated || !sleeps) return;
    const uint32_t m = irq_off();
    sleeps = 0;
    const uint64_t now = helper_clock();
    if (thread[1].at < now) thread[1].at = now;
    irq_back(m);
    yield();
}
void plat_gpu_helper_wait(void) {
    if (simulated) {
        const uint32_t m = irq_off();
        if (!woken) sleeps = 1;
        woken = 0;
        irq_back(m);
        if (sleeps) yield();
        return;
    }
    for (int i = 0; i < 200 && !__atomic_exchange_n(&woken, 0, __ATOMIC_SEQ_CST); i++) {}
}
void plat_gpu_boost_helper(int on) {
    boosted = on;
    if (simulated && on && thread[1].at < helper_clock()) thread[1].at = helper_clock();
}
/* the worker waits for the helper (1), or for something else (0) */
int helper_waited_for(void) {
    if (!boosted) return 0;
    if (simulated) {
        const uint64_t t = helper_clock();
        waits = 1;
        yield();
        waited += helper_clock() - t;
    }
    return 1;
}
/* plat_gpu_kick from the helper (1), or somebody else */
int helper_kicks(void) {
    if (second) return this_hart();
    if (!simulated || !cur) return 0;
    const uint32_t m = irq_off();
    const uint64_t now = helper_clock();
    if (waits && thread[0].at < now) thread[0].at = now;
    waits = 0;
    irq_back(m);
    return 1;
}
uint64_t helper_clock(void) {
    if (!simulated) return instret();
    const uint32_t m = irq_off();
    const uint64_t t = thread[cur].at + instret() - since;
    irq_back(m);
    return t;
}
/* stopped, started, with bands or without */
void helper_vblank(void) {
    if (!(simulated || second) || share || rnd(8)) return;
    if (rnd(2)) {
        rt_gpu_set_helper((int)rnd(3));
        return;
    }
    stop = !stop;
    if (stop) while (!out) plat_gpu_helper_wake();
    else plat_gpu_helper_wake();
}
void helper_report(void) {
    if (!simulated && !second) return;
    unsigned free = 0;
    while (free < 4096 && helper_stack[free] == 0x57A0C) free++;
    printf("HELPER used %u bytes of its stack\n", 4 * (4096 - free));
    if (!simulated) return;
    yield(); /* (counts what ran) */
    printf("HELPER ran %.1f M instructions, the rest %.1f M; waited for %.2f M; %u times until the tick\n", (double)thread[1].ran / 1e6,
           (double)thread[0].ran / 1e6, (double)waited / 1e6, (unsigned)late);
    thread[0].ran = thread[1].ran = waited = 0;
}

void helper_start(int percent) {
    for (int i = 0; i < 4096; i++) helper_stack[i] = 0x57A0C;
    simulated = 1;
    share = percent;
    Thread* const h = &thread[1];
    h->mepc = (uint32_t)(uintptr_t)helper_main;
    h->x[2] = (uint32_t)(uintptr_t)(helper_stack + 4096);
    __asm__ volatile("mv %0, gp" : "=r"(h->x[3]));
    __asm__ volatile("csrr %0, mstatus" : "=r"(h->mstatus));
    h->mstatus |= 0x1880; /* (machine mode, its interrupts on) */
    extern char helper_trap[];
    since = piece_end = instret();
    thread[0].at = since;
    __asm__ volatile("csrw mscratch, %0; csrw mtvec, %1; csrs mstatus, 8" : : "r"(&thread[0]), "r"(helper_trap));
    rt_gpu_set_helper(percent >= 0);
    yield();
}
uint32_t helper_hart_to[2]; /* its stack and its function (crt0.S) */
#ifdef BENCH_HARTS
void helper_hart(void) {
    for (int i = 0; i < 4096; i++) helper_stack[i] = 0x57A0C;
    second = 1;
    rt_gpu_set_helper(1);
    helper_hart_to[0] = (uint32_t)(uintptr_t)(helper_stack + 4096);
    helper_hart_to[1] = (uint32_t)(uintptr_t)helper_main;
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    *(volatile uint32_t*)0x2000004 = 1;
    while (out) {}
}
#else
void helper_hart(void) { printf("FATAL: --hart is for a build with -DBENCH_HARTS\n"); exit(1); }
#endif
