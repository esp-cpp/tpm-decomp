/* The recompiled game on a bare RV32 machine (QEMU's virt, semihosting), to compare builds of its code: the
 * run is deterministic, so two builds that agree print the same lines.
 *
 *   args.txt: <SLUS_008.84> <disc.bin> [--frames N] [--every N] [--vram FILE] [--press F:MASK]... [--movies]
 *   --worker SKIP: the drawing on a worker, with the list walker and the frameskip, as on the board: a second stack that
 *     runs when the game waits for it, and now and then when it is woken
 *   --front: lists front to back (rt_gpu_set_front_to_back; with -DRT_FRONT_CHECK each is drawn both ways and compared)
 *   --helper SHARE, --hart: a helper for it (helper.c)
 *   --record FILE FROM N: the drawing of N frames, for rt_gpu_bench (up to eight, one after the other)
 *   --replay FILE MODE: no game, that drawing (rt_gpu_bench_mode) and how many instructions a frame it takes; more of them
 *
 * One line every N vblanks: a CRC of VRAM, of the SPU's output so far, of guest RAM (which differs between
 * builds that keep other return addresses on the guest's stack), the emulated time, the instructions run. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../runtime/recomp_rt.h"
#ifdef RT_RV
#include "../rv.h"
#endif
#include "../../runtime/rt_platform.h"
#include "../../runtime/rt_internal.h"
#include "helper.h"

/* (the runtime's switches: --env NAME for each to be 1) */
static const char* envs[8];
static int nenv;
char* bench_getenv(const char* n) {
    if (!strcmp(n, "RT_SITES_OUT")) return "sites.txt";
    for (int i = 0; i < nenv; i++) if (!strcmp(envs[i], n)) return "1"; return NULL; }

static uint64_t instret(void) {
    uint32_t h, l, h2;
    do { __asm__ volatile("rdinstreth %0; rdinstret %1; rdinstreth %2" : "=r"(h), "=r"(l), "=r"(h2)); } while (h != h2);
    return (uint64_t)h << 32 | l;
}

static FILE* disc;
static uint32_t disc_sectors, audio_crc, max_frames = 600, every = 60;
static const char* vram_file;
static struct { uint32_t frame; uint16_t buttons; } presses[600];
static int npresses;

static uint32_t crc_table[256];
static uint32_t crc(const void* data, size_t n, uint32_t c) {
    const uint8_t* p = data;
    if (!crc_table[1])
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t k = i;
            for (int j = 0; j < 8; j++) k = (k & 1) ? 0xEDB88320u ^ (k >> 1) : k >> 1;
            crc_table[i] = k;
        }
    c = ~c;
    while (n--) c = crc_table[(c ^ *p++) & 0xFF] ^ (c >> 8);
    return ~c;
}

/* --io FILE FROM N: the accesses to the hardware, to compare two builds' (linked with --wrap) */
static FILE* io;
static uint32_t io_from, io_n, io_at;
uint32_t __real_mem_read_slow(uint32_t a, int size);
void __real_mem_write_slow(uint32_t a, uint32_t v, int size);
static void io_log(char k, uint32_t a, uint32_t v, int size) {
    if (io && io_at++ >= io_from && io_at <= io_from + io_n)
        fprintf(io, "%c%d %08x %08x now %llu budget %d\n", k, size, (unsigned)a, (unsigned)v, (unsigned long long)g_now, (int)g_cpu.budget);
    if (io && io_at == io_from + io_n) { fclose(io); io = NULL; }
}
#ifdef RV_CHECK
extern int g_rv_trials, g_rv_nonly;
extern uint32_t g_rv_only[1200], g_rv_late;
extern void rv_check_report(void), rv_check_set(const char* s), rv_check_sets(const char* name), rv_check_ignore(const char* s), rv_check_replay(const char* name);
extern int g_rv_dump, g_rv_keep;
static int kept; /* --kept FILE...: the calls check.sh has kept (KEEP), again (replay.sh) */
#else
#define rv_trial_end(why) ((void)0)
volatile int g_rv_trial, g_rv_guard; /* (crt0.S) */
void rv_trial_trap(uint32_t cause, uint32_t why, uint32_t v) {}
#endif
#ifdef RV_CHECK
extern uint32_t g_rt_rand_page[1024];
#define g_io_writes (g_rt_rand_page + 1) /* how many, which (check.c; a trial can write there); [3]: a trial's number */
/* In a trial the SPU and the CD drive take everything: their registers, their DMA channels, their wait states. What a run
 * has written there it reads again (kept in the same page; check.c forgets it before each run), the rest is nothing, or
 * numbers: the same for both. The SPU's transfers are over at once; the drive has a sector */
static const struct { uint32_t at, bytes; } taken_at[] = {{0x1F801C00, 0x280}, {0x1F8010B0, 28}, {0x1F801014, 16}, {0x1F8010F0, 4}, {0x1F801800, 4}};
typedef struct { uint16_t v[0x160]; uint8_t written[0x160]; } Taken;
#define g_taken ((Taken*)(g_rt_rand_page + 8))
#define DMA3 (0x280 / 2) /* MADR, BCR, CHCR: two each */
#define DMA4 (DMA3 + 8)
static int reg_taken(uint32_t a) { /* a halfword's place; -1: other hardware */
    int k = 0;
    for (unsigned i = 0; i < sizeof taken_at / sizeof *taken_at; k += (int)taken_at[i++].bytes / 2)
        if ((a & 0x1FFFFFFF) - taken_at[i].at < taken_at[i].bytes) return k + (int)((a & 0x1FFFFFFF) - taken_at[i].at) / 2;
    return -1;
}
static uint32_t taken_read(uint32_t a) {
    const int k = reg_taken(a);
    const uint32_t h = ((a * 16777619u) ^ g_rt_rand_page[3]) * 2654435761u;
    if ((a & 0x1FFFFFFF) == 0x1F801800) return 0x58; /* (it has data, and takes parameters) */
    if (k == 0x1AE / 2 && g_taken->written[0x1AA / 2]) return g_taken->v[0x1AA / 2] & 0x3F; /* (SPUSTAT: what SPUCNT says) */
    if (g_taken->written[k]) return k == DMA3 + 5 || k == DMA4 + 5 ? g_taken->v[k] & ~0x100u : g_taken->v[k]; /* (CHCR: not busy) */
    return g_rt_rand_page[3] & 1 ? (h >> 16) & 0x7FFF : 0;
}
/* a sector's next words, to where src/stream.c wants them: its place (mostly the one that is expected, now and then the
 * piece's last), what the first one of a piece says, or any data */
static void taken_sector(void) {
    const uint32_t r = g_rt_rand_page[3], n = g_taken->v[DMA3 + 2], d = 0x800B2ED4 + 28 * (LW(RT_PTR(0x800B2EB4)) & 1);
    uint32_t to = RT_PTR(g_taken->v[DMA3] | (g_taken->v[DMA3 + 1] & 0x1F) << 16);
    if (n == 3 && !(r >> 8 & 7)) SW(RT_PTR(d + 24), LW(RT_PTR(d + 16)));
    for (uint32_t i = 0; i < n; i++, to += 4)
        SW(to, n == 3 && !i && (r >> 4 & 7) ? (LW(RT_PTR(d + 16)) & 0xFFFFFF) | 2u << 24 : n == 4 && i == 1 && (r >> 11 & 1) ? 0 : n == 4 ? r * (i + 1) >> 11 : r * (i + 1));
}
#define TAKEN(a) (reg_taken(a) >= 0)
#else
static uint32_t g_io_writes[2];
#define TAKEN(a) 0
#define taken_read(a) 0
#endif
uint32_t __wrap_mem_read_slow(uint32_t a, int size) {
    if (g_rv_trial && TAKEN(a)) return size == 4 ? taken_read(a) | taken_read(a + 2) << 16 : taken_read(a);
    rv_trial_end(3);
    const uint32_t v = __real_mem_read_slow(a, size);
    io_log('R', a, v, size);
    return v;
}
void __wrap_mem_write_slow(uint32_t a, uint32_t v, int size) {
    if (!TAKEN(a)) rv_trial_end(3);
    g_io_writes[0]++;
    g_io_writes[1] = (((g_io_writes[1] ^ (a & 0x1FFFFFFF)) * 16777619u) ^ v) * 16777619u;
    if (g_rv_trial) {
#ifdef RV_CHECK
        const int at = reg_taken(a);
        for (int k = 0; k < (size == 4 ? 2 : 1); k++) { g_taken->v[at + k] = (uint16_t)(v >> 16 * k); g_taken->written[at + k] = 1; }
        if (at == DMA3 + 4) taken_sector();
#endif
        return;
    }
    io_log('W', a, v, size);
    __real_mem_write_slow(a, v, size);
}

#ifdef RT_TRACE_CALLS
/* --calls FILE FROM TO: the functions entered between two times */
static FILE* calls;
static uint64_t calls_from, calls_to;
void rt_trace_call(uint32_t a) {
    if (!calls || g_now < calls_from) return;
    fprintf(calls, "%08x now %llu budget %d\n", (unsigned)a, (unsigned long long)g_now, (int)g_cpu.budget);
    if (g_now >= calls_to) { fclose(calls); exit(0); }
}
#endif
/* --snap FILE FROM: guest RAM and the scratchpad with each line from a frame on (ramdiff.py); --polls FROM TO N: at every
 * Nth poll between two times instead */
static FILE* snap;
static uint32_t watch, watch_was; /* --watch ADDR: when a word changes (at the next poll) */
static uint32_t snap_from, snap_n, snap_every;
static uint64_t snap_t0, snap_t1;
static void snapshot(uint32_t n) {
    const uint32_t h[4] = {n, (uint32_t)g_now, (uint32_t)(uintptr_t)g_ram, (uint32_t)(uintptr_t)g_scratch};
    fwrite(h, 1, sizeof h, snap);
    fwrite(g_ram, 1, RAM_SIZE, snap);
    fwrite(g_scratch, 1, SCRATCH_SIZE, snap);
    fflush(snap);
}
/* --ram FILE FROM TO: guest RAM at each poll between two times (g_now): a checksum a page; and the RAM itself at the
 * first poll from FROM on to FILE.0 */
static FILE* ramlog;
static const char* ram_name;
static uint64_t ram_from, ram_to;
void __real_rt_poll(void);
uint64_t poll_in; /* the instructions in it, interrupts' code included */
void __wrap_rt_poll(void) {
    rv_trial_end(2);
#ifdef RV_COUNT
    const uint64_t i0 = instret() - (g_rt_prof.gpu + g_rt_prof.spu + g_rt_prof.cd);
#endif
    if (watch) {
        const uint32_t v = LW(watch);
        if (v != watch_was) printf("WATCH %08x: %08x now %llu\n", (unsigned)watch, (unsigned)v, (unsigned long long)g_now);
        watch_was = v;
    }
    if (snap && snap_every && g_now >= snap_t0) {
        if (snap_n++ % snap_every == 0) snapshot(snap_n - 1);
        if (g_now >= snap_t1) { fclose(snap); exit(0); }
    }
    if (ram_name && g_now >= ram_from) {
        if (!ramlog) {
            char n[64];
            snprintf(n, sizeof n, "%s.0", ram_name);
            FILE* f = fopen(n, "wb");
            fwrite(g_ram, 1, RAM_SIZE, f);
            fclose(f);
            ramlog = fopen(ram_name, "wb");
        }
        uint32_t c[514] = {(uint32_t)g_now, (uint32_t)(g_now >> 32)};
        for (int p = 0; p < 512; p++) {
            uint32_t h = 0;
            const uint32_t* w = (const uint32_t*)(g_ram + 4096 * p);
            for (int i = 0; i < 1024; i++) h = (h << 5 | h >> 27) * 5u + w[i];
            c[2 + p] = h;
        }
        fwrite(c, 1, sizeof c, ramlog);
        if (g_now >= ram_to) { fclose(ramlog); exit(0); }
    }
    __real_rt_poll();
#ifdef RV_COUNT
    poll_in += instret() - (g_rt_prof.gpu + g_rt_prof.spu + g_rt_prof.cd) - i0;
#endif
}

int plat_read_sector(uint32_t lba, uint8_t* out) {
    if (lba >= disc_sectors || fseek(disc, (long)lba * 2352, SEEK_SET)) return -1;
    return fread(out, 1, 2352, disc) == 2352 ? 0 : -1;
}
uint32_t plat_disc_sectors(void) { return disc_sectors; }
/* Each block has 16 KB before and behind it that nothing may write to: looked at with every frame */
#define GUARD 16384u
#define GUARD_WORD 0x5AC3A53Cu
static struct { uint32_t* p; uint32_t size; int told; } blocks[32];
void* plat_alloc(uint32_t size) {
    size = (size + 127u) & ~127u;
    uint8_t* p = aligned_alloc(128, size + 2 * GUARD);
    if (!p) return NULL;
    for (uint32_t i = 0; i < GUARD / 4; i++) ((uint32_t*)p)[i] = ((uint32_t*)(p + GUARD + size))[i] = GUARD_WORD;
    memset(p + GUARD, 0, size);
    for (int i = 0; i < 32; i++) if (!blocks[i].p) { blocks[i].p = (uint32_t*)(p + GUARD); blocks[i].size = size; blocks[i].told = 0; break; }
    return p + GUARD;
}
void plat_free(void* p) {
    if (!p) return;
    for (int i = 0; i < 32; i++) if (blocks[i].p == p) blocks[i].p = NULL;
    free((uint8_t*)p - GUARD);
}
static void guards(uint32_t frame) {
    for (int b = 0; b < 32; b++) {
        if (!blocks[b].p || blocks[b].told > 5) continue;
        for (int behind = 0; behind < 2; behind++) {
            uint32_t* const g = behind ? blocks[b].p + blocks[b].size / 4 : blocks[b].p - GUARD / 4;
            int first = -1, last = 0;
            for (uint32_t i = 0; i < GUARD / 4; i++) if (g[i] != GUARD_WORD) { if (first < 0) first = (int)i; last = (int)i; }
            if (first < 0) continue;
            printf("GUARD frame %u: block %d (%u bytes) %s: words %d to %d were written, the first %08x\n", (unsigned)frame, b, (unsigned)blocks[b].size,
                   behind ? "behind" : "before", behind ? first : first - (int)(GUARD / 4), behind ? last : last - (int)(GUARD / 4), (unsigned)g[first]);
            blocks[b].told++;
            for (uint32_t i = 0; i < GUARD / 4; i++) g[i] = GUARD_WORD;
        }
    }
}
void plat_sleep_us(uint32_t us) { (void)us; }
/* the worker (--worker): its registers and the game's, whoever does not run */
static uint32_t other[14], worker_stack[16384] __attribute__((aligned(16)));
static int has_worker;
extern int psyz_host_core; /* (rt_gpu.c: which worker runs; 1, and 0 for the game's thread) */
__attribute__((naked, noinline)) static void swap(uint32_t* o) {
    __asm__("lw t0, 0(a0); sw ra, 0(a0); mv ra, t0; lw t0, 4(a0); sw sp, 4(a0); mv sp, t0;"
            "lw t0, 8(a0); sw s0, 8(a0); mv s0, t0; lw t0, 12(a0); sw s1, 12(a0); mv s1, t0;"
            "lw t0, 16(a0); sw s2, 16(a0); mv s2, t0; lw t0, 20(a0); sw s3, 20(a0); mv s3, t0;"
            "lw t0, 24(a0); sw s4, 24(a0); mv s4, t0; lw t0, 28(a0); sw s5, 28(a0); mv s5, t0;"
            "lw t0, 32(a0); sw s6, 32(a0); mv s6, t0; lw t0, 36(a0); sw s7, 36(a0); mv s7, t0;"
            "lw t0, 40(a0); sw s8, 40(a0); mv s8, t0; lw t0, 44(a0); sw s9, 44(a0); mv s9, t0;"
            "lw t0, 48(a0); sw s10, 48(a0); mv s10, t0; lw t0, 52(a0); sw s11, 52(a0); mv s11, t0; ret");
}
static void switch_thread(void) {
    psyz_host_core ^= 1;
    swap(other);
}
static void worker_main(void) {
    static volatile int stop;
    rt_gpu_worker_n(&stop, 1);
}
static void worker_start(int skip) {
    has_worker = 1;
    other[0] = (uint32_t)(uintptr_t)worker_main;
    other[1] = (uint32_t)(uintptr_t)(worker_stack + 16384);
    rt_gpu_set_async(1);
    rt_gpu_set_list_walker(1);
    rt_gpu_set_frameskip(skip);
}
void plat_gpu_kick(void) {
    static uint32_t r = 1;
    if (helper_kicks()) return;
    if (has_worker && !psyz_host_core && ((r = r * 1664525u + 1013904223u) >> 16) % 5 == 0) switch_thread();
}
void plat_gpu_idle(void) {
    if (!helper_waited_for() && has_worker) switch_thread();
}
void plat_gpu_wake_producer(void) {}
void plat_pause_wait(void) {}
int plat_spu_async(void (*job)(void)) { (void)job; return 0; } /* (one core: everything in place) */
void plat_spu_wait(volatile int* busy) { (void)busy; }
int plat_list_async(void (*job)(void)) { (void)job; return 0; }
void plat_list_wait(void) {}
static const char* card; /* --card FILE: a memory card */
const char* plat_memcard_path(int port) { return port ? NULL : card; }
static FILE* audio_file; /* --audio FILE: what is heard (44100 Hz, 16 bits, stereo), from the start */
void plat_audio(const int16_t* s, int frames) {
    audio_crc = crc(s, (size_t)frames * 4, audio_crc);
    if (audio_file) fwrite(s, 4, (size_t)frames, audio_file);
}
uint64_t plat_time_us(void) { return helper_clock(); } /* (only g_rt_prof's: what drawing and sound take) */
uint16_t plat_pad_buttons(int port) {
    if (port) return 0;
    uint32_t f = rt_frame_count();
    uint16_t b = 0;
    for (int i = 0; i < npresses; i++)
        if (f >= presses[i].frame && f < presses[i].frame + 10) b |= presses[i].buttons;
    return b;
}
static void front_report(void) {
#ifdef RT_FRONT_CHECK
    extern uint32_t g_rt_front_batches, g_rt_front_prims, g_rt_front_bad, g_rt_front_not, g_rt_front_helped;
    printf("FRONT: %u batches of %u primitives drawn both ways, %u differ (%u could only be drawn in order; %u bands were the helper's)\n",
           (unsigned)g_rt_front_batches, (unsigned)g_rt_front_prims, (unsigned)g_rt_front_bad, (unsigned)g_rt_front_not,
           (unsigned)g_rt_front_helped);
#endif
}
static uint32_t words[16]; /* --word ADDR: printed with each line */
static int nwords;
static int level = -1; /* --level N: what the title's menu starts (D_800B3BDA: it puts 0 there, and gives it back in the end) */
/* how long the sound effects' voices are heard: a build with decompiled functions is not at the same time as one
 * without, so its sound is another one, but this has to be about the same (func_800127D0 once cut them all off) */
static uint32_t voices_on, voice_was[24];
static int count_voices; /* --voices: (looking at them makes the SPU mix in other steps: not in a comparison frame by frame) */
static uint64_t voices_heard;
static void voices(void) {
    for (int v = 6; v < 24; v++) {
        const uint32_t e = __real_mem_read_slow(0x1F801C00u + 16u * (uint32_t)v + 12, 2) & 0xFFFF; /* (its envelope) */
        voices_on += e && !voice_was[v];
        voices_heard += e != 0;
        voice_was[v] = e;
    }
}
static struct { uint32_t frame, a, v; } put_at[16]; /* --at FRAME:800B6AD8=3: a word of the game's from there on is that (once) */
static int nput;
static struct Record { const char* file; uint32_t from, n; } record[8];
static int nrecord;
void plat_vblank(void) {
    helper_vblank();
    for (int i = 0; i < nrecord; i++) if (rt_frame_count() + 1 == record[i].from) rt_gpu_record(record[i].file, record[i].from, record[i].n);
    for (int i = 0; i < nput; i++) if (rt_frame_count() == put_at[i].frame) SW(put_at[i].a, put_at[i].v);
    if (count_voices) voices();
    if (level >= 0 && rt_frame_count() < 1100) g_ram[0xB3BDA] = (uint8_t)level; }
#ifdef IN_COUNT /* (rv_in.c) */
extern uint32_t g_in_count[];
void in_counts(void) {
    for (int f = 0; f < RV_FUNCS_N; f++) if (g_in_count[f] > 20000) printf("IN %08X %u\n", (unsigned)rv_funcs[f], (unsigned)g_in_count[f]);
}
#else
#define in_counts() ((void)0)
#endif
void plat_display_ready(const RtDisplay* d) {
    static uint32_t f;
    static uint64_t last, last_other;
    (void)d;
    f++;
    guards(f);
    if (f % every == 0 || f >= max_frames) {
        const uint64_t n = instret();
        printf("F %5u vram %08x audio %08x ram %08x now %llu  %.1f M instructions, %.1f the game's\n", (unsigned)f,
               (unsigned)crc(g_rt_vram, 1024 * 512 * 2, 0), (unsigned)audio_crc, (unsigned)crc(g_ram, RAM_SIZE, 0),
               (unsigned long long)g_now, (double)(n - last) / 1e6,
               (double)(n - last - (g_rt_prof.gpu + g_rt_prof.spu + g_rt_prof.cd - last_other)) / 1e6);
        last_other = g_rt_prof.gpu + g_rt_prof.spu + g_rt_prof.cd;
        if (snap && !snap_every && f >= snap_from) snapshot(f);
        if (nwords) {
            printf("   words");
            for (int i = 0; i < nwords; i++) printf(" %08x", (unsigned)LW(words[i]));
            printf("\n");
        }
        last = instret();
        fflush(stdout);
    }
    if (f >= max_frames) {
        helper_report();
        front_report();
        in_counts();
        if (count_voices) printf("VOICES: %u sounds, heard for %llu frames\n", (unsigned)voices_on, (unsigned long long)voices_heard);
#ifdef RV_COUNT
        FILE* o = fopen("counts.txt", "w"); /* for counts.py */
        for (uint32_t i = 0; i < g_rv_nstretch; i++) {
            const RvStretch* q = &g_rv_stretch[i];
            if (q->count) fprintf(o, "S %x %x %x %u\n", (unsigned)q->pc, (unsigned)q->start, (unsigned)q->end, (unsigned)q->count);
        }
        extern RvStretch g_rv_gte[2000];
        extern uint32_t g_rv_ngte;
        for (uint32_t i = 0; i < g_rv_ngte; i++) fprintf(o, "G %x %x\n", (unsigned)g_rv_gte[i].pc, (unsigned)g_rv_gte[i].start);
#ifndef RV_CHECK
        for (int k = 0; k < 2; k++)
            for (int i = 0; i < 1 << 19; i++) if (g_rv_count[k][i]) fprintf(o, "%c %x %u\n", k ? 'I' : 'X', 0x80000000u + 4 * i, (unsigned)g_rv_count[k][i]);
#endif
        fclose(o);
#ifndef RV_CHECK
        extern uint64_t g_rv_in[3], poll_in;
        printf("in: one instruction %.0f M, the interpreter %.0f M, polls (with the interrupts' code) %.0f M\n", (double)g_rv_in[0] / 1e6, (double)g_rv_in[1] / 1e6, (double)poll_in / 1e6);
#endif
#endif
        if (vram_file) {
            FILE* o = fopen(vram_file, "wb");
            if (o) { fwrite(g_rt_vram, 2, 1024 * 512, o); fclose(o); }
        }
#ifdef RV_CHECK
        rv_check_report();
#endif
        exit(0);
    }
}

#ifdef RT_RV
/* (rv.code, rv.map: the code and where each label's is, for dis.py) */
void plat_code_sync(void* code, uint32_t bytes) {
    __asm__ volatile("fence.i");
    if (code != g_rv_lo) return; /* (rv_stamp's words in the game's RAM) */
#ifndef RV_INTERP
    FILE* f = fopen("rv.code", "wb");
    if (f) { fwrite(code, 1, bytes, f); fclose(f); }
    f = fopen("rv.map", "w");
    if (!f) return;
    fprintf(f, "%08x\n", (unsigned)(uintptr_t)code);
    for (int i = 0; i < RV_SEGS; i++)
        for (uint32_t a = g_rv_seg[i].lo; a < g_rv_seg[i].hi; a += 4)
            if (g_rv_seg[i].map[(a - g_rv_seg[i].lo) >> 2]) fprintf(f, "%08x %x\n", (unsigned)a, (unsigned)g_rv_seg[i].map[(a - g_rv_seg[i].lo) >> 2]);
    for (uint32_t a = RV_RG1_LO; a < RV_RG1_HI; a += 4)
        if (g_rv_rg1[(a - RV_RG1_LO) >> 2]) fprintf(f, "%08x %x\n", (unsigned)a, (unsigned)g_rv_rg1[(a - RV_RG1_LO) >> 2]);
    fclose(f);
#endif
}
#endif

static int replay(const char* file, int mode) {
    FILE* f = fopen(file, "rb");
    if (!f) { printf("no %s\n", file); return 1; }
    fseek(f, 0, SEEK_END);
    const uint32_t bytes = (uint32_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    uint32_t* rec = malloc(bytes);
    if (!rec || fread(rec, 1, bytes, f) != bytes) return 1;
    fclose(f);
    rt_gpu_bench_mode(mode);
    const uint32_t n = rt_gpu_bench(rec, bytes / 4, 1); /* (a frame of the game's: two vblanks) */
    printf("R %s mode %d: %u instructions a frame, vram %08x\n", file, mode, (unsigned)n * 2, (unsigned)crc(g_rt_vram, 1024 * 512 * 2, 0));
    helper_report();
    front_report();
    free(rec);
    return 0;
}

int main(void) {
#ifdef RT_RV
    /* nothing at the PlayStation's addresses (256 MB, 16 MB): an access there traps, as on the board */
    __asm__ volatile("csrw pmpaddr0, %0; csrw pmpaddr1, %1; csrw pmpcfg0, %2" : :
                     "r"(0x80000000u >> 2 | 0x1FFFFFFu), "r"(0x1FFFFFu), "r"(0x9898u));
#endif
    static char buf[1 << 17];
    static char* a[4000];
    int n = 0;
    FILE* f = fopen("args.txt", "r");
    if (!f) { printf("no args.txt\n"); return 1; }
    while (fgets(buf + strlen(buf), (int)(sizeof buf - strlen(buf)), f)) {} /* one argument a line */
    fclose(f);
    for (char* t = strtok(buf, "\n"); t && n < 4000; t = strtok(NULL, "\n")) a[n++] = t;
    if (n == 4000 || strlen(buf) + 2 > sizeof buf) { printf("FATAL: too many arguments\n"); return 1; }
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (n > 2 && !strcmp(a[0], "--helper")) { helper_start(atoi(a[1])); n -= 2; memmove(a, a + 2, (size_t)n * sizeof *a); }
    if (n > 1 && !strcmp(a[0], "--hart")) { helper_hart(); n--; memmove(a, a + 1, (size_t)n * sizeof *a); }
    for (int i = 0; i + 2 < n && !strcmp(a[i], "--replay"); i += 3) {
        if (replay(a[i + 1], atoi(a[i + 2]))) return 1;
        if (i + 3 >= n) return 0;
    }
    rt_set_movies(0);
    for (int i = 2; i < n; i++) {
        if (!strcmp(a[i], "--frames")) max_frames = (uint32_t)atoi(a[++i]);
        else if (!strcmp(a[i], "--every")) every = (uint32_t)atoi(a[++i]);
        else if (!strcmp(a[i], "--vram")) vram_file = a[++i];
        else if (!strcmp(a[i], "--movies")) rt_set_movies(1);
        else if (!strcmp(a[i], "--front")) rt_gpu_set_front_to_back(1);
        else if (!strcmp(a[i], "--worker")) worker_start(atoi(a[++i]));
        else if (!strcmp(a[i], "--helper")) helper_start(atoi(a[++i]));
        else if (!strcmp(a[i], "--hart")) helper_hart();
        else if (!strcmp(a[i], "--snap") && i + 2 < n) { snap = fopen(a[i + 1], "wb"); snap_from = (uint32_t)atoi(a[i + 2]); i += 2; }
        else if (!strcmp(a[i], "--watch")) watch = strtoul(a[++i], NULL, 16);
        else if (!strcmp(a[i], "--polls") && i + 3 < n) {
            snap_t0 = strtoull(a[i + 1], NULL, 0);
            snap_t1 = strtoull(a[i + 2], NULL, 0);
            snap_every = (uint32_t)atoi(a[i + 3]);
            i += 3;
        }
        else if (!strcmp(a[i], "--ram") && i + 3 < n) {
            ram_name = a[i + 1];
            ram_from = strtoull(a[i + 2], NULL, 0);
            ram_to = strtoull(a[i + 3], NULL, 0);
            i += 3;
        }
#ifdef RT_TRACE_CALLS
        else if (!strcmp(a[i], "--calls") && i + 3 < n) {
            calls = fopen(a[i + 1], "w");
            calls_from = strtoull(a[i + 2], NULL, 0);
            calls_to = strtoull(a[i + 3], NULL, 0);
            i += 3;
        }
#endif
#ifdef RT_RV
        else if (!strcmp(a[i], "--interp") && i + 2 < n) {
#ifndef RV_INTERP
            extern uint32_t g_rv_interp_range[2];
            g_rv_interp_range[0] = strtoul(a[i + 1], NULL, 16);
            g_rv_interp_range[1] = strtoul(a[i + 2], NULL, 16);
#endif
            i += 2;
        }
#endif
#ifdef RV_CHECK
        else if (!strcmp(a[i], "--set")) rv_check_set(a[++i]);
        else if (!strcmp(a[i], "--sets")) rv_check_sets(a[++i]);
        else if (!strcmp(a[i], "--ignore")) rv_check_ignore(a[++i]);
        else if (!strcmp(a[i], "--trials")) g_rv_trials = atoi(a[++i]);
        else if (!strcmp(a[i], "--dump")) g_rv_dump = 1;
        else if (!strcmp(a[i], "--keep")) g_rv_keep = atoi(a[++i]);
        else if (!strcmp(a[i], "--kept")) kept = 1;
        else if (kept) rv_check_replay(a[i]);
        else if (!strcmp(a[i], "--late")) g_rv_late = strtoul(a[++i], NULL, 10);
        else if (!strcmp(a[i], "--only")) { if (g_rv_nonly < 1200) g_rv_only[g_rv_nonly++] = strtoul(a[++i], NULL, 16); }
#endif
        else if (!strcmp(a[i], "--audio")) audio_file = fopen(a[++i], "wb");
        else if (!strcmp(a[i], "--card")) card = a[++i];
        else if (!strcmp(a[i], "--at") && nput < 16) {
            unsigned f = 0, at = 0, v = 0;
            sscanf(a[++i], "%u:%x=%x", &f, &at, &v);
            put_at[nput].frame = f; put_at[nput].a = at; put_at[nput++].v = v;
        }
        else if (!strcmp(a[i], "--voices")) count_voices = 1;
        else if (!strcmp(a[i], "--record") && i + 3 < n) {
            if (nrecord < 8) record[nrecord++] = (struct Record){a[i + 1], (uint32_t)atoi(a[i + 2]), (uint32_t)atoi(a[i + 3])};
            i += 3;
        }
        else if (!strcmp(a[i], "--level")) level = atoi(a[++i]);
        else if (!strcmp(a[i], "--word") && nwords < 16) words[nwords++] = strtoul(a[++i], NULL, 16);
        else if (!strcmp(a[i], "--env") && nenv < 8) envs[nenv++] = a[++i];
        else if (!strcmp(a[i], "--io") && i + 3 < n) {
            io = fopen(a[i + 1], "w");
            io_from = (uint32_t)atoi(a[i + 2]);
            io_n = (uint32_t)atoi(a[i + 3]);
            i += 3;
        }
        else if (!strcmp(a[i], "--press")) {
            char* c = strchr(a[++i], ':');
            if (c && npresses < 600) {
                presses[npresses].frame = (uint32_t)atoi(a[i]);
                presses[npresses++].buttons = (uint16_t)strtoul(c + 1, NULL, 0);
            }
        }
    }
#ifdef RV_CHECK
    if (kept) return 0;
#endif
    f = fopen(a[0], "rb");
    if (!f) { printf("no %s\n", a[0]); return 1; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* exe = malloc((size_t)size);
    if (fread(exe, 1, (size_t)size, f) != (size_t)size) return 1;
    fclose(f);
    if (!rt_exe_ok(exe, (uint32_t)size)) { printf("%s: another executable\n", a[0]); return 1; }
    disc = fopen(a[1], "rb");
    if (!disc) { printf("no %s\n", a[1]); return 1; }
    fseek(disc, 0, SEEK_END);
    disc_sectors = (uint32_t)(ftell(disc) / 2352);
    rt_boot(exe, (uint32_t)size);
    return 0;
}
