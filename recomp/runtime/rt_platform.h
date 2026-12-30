/* What the recompiled game needs from the machine it runs on. The desktop
 * runner (recomp/host) and the Tab5 component (tab5-emu components/tpm)
 * implement these. */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int x, y;    /* top-left in VRAM, in 16-bit units */
    int w, h;    /* pixels */
    int rgb24;   /* 24-bit display mode */
    int enabled;
    /* GP1 07, the vertical display range: the picture (VRAM rows y ..
     * y + lines - 1) starts `top` lines down the h-line screen, the rest of
     * the screen is black (letterboxed cutscenes shrink it) */
    int top, lines;
    /* frameskip (rt_gpu_set_frameskip): the buffer shown was not drawn for
     * the game's latest frame in it; keep showing the previous picture */
    int stale;
} RtDisplay;

/* One raw 2352-byte sector of the disc (LBA 0 = 00:02:00). Returns 0 on
 * success. */
int plat_read_sector(uint32_t lba, uint8_t* out);
/* Sectors on the disc. */
uint32_t plat_disc_sectors(void);

/* Called at every emulated vertical blank, on the game's thread (input,
 * pacing). */
void plat_vblank(void);
/* Then, once the drawing queued before that vblank is in VRAM: present `d`
 * from g_rt_vram. On the game's thread, or on the GPU worker's with
 * rt_gpu_set_async(1). */
void plat_display_ready(const RtDisplay* d);
/* rt_gpu_set_async(n > 0) only: wake the GPU workers / wait a little (a
 * worker when idle, the game's thread when the queue is full or draining);
 * a worker that made room wakes the waiting game's thread. */
void plat_gpu_kick(void);
void plat_gpu_idle(void);
void plat_gpu_wake_producer(void);

/* Pad buttons for port 0/1, PlayStation bit layout, 1 = pressed:
 * 0 select, 3 start, 4 up, 5 right, 6 down, 7 left, 8 L2, 9 R2, 10 L1,
 * 11 R1, 12 triangle, 13 circle, 14 cross, 15 square. */
uint16_t plat_pad_buttons(int port);

/* Stereo 44.1 kHz audio from the SPU, interleaved L/R, as it is produced. */
void plat_audio(const int16_t* samples, int frames);
/* The SPU's mixing on another core: start job() there and return 1, or
 * return 0 and the runtime runs it in place (it then waits for nothing).
 * job() calls plat_audio and clears the flag plat_spu_wait watches. */
int plat_spu_async(void (*job)(void));
void plat_spu_wait(volatile int* busy); /* until *busy is 0 */
/* The GPU's linked lists (DrawOTag) walked on another core, for a platform
 * that called rt_gpu_set_list_walker(1): start job() there (again, if it is
 * running: it then runs once more) and return 1, or return 0 and the
 * runtime runs it in place. plat_list_wait waits a little for it (the
 * runtime checks its progress after each). */
int plat_list_async(void (*job)(void));
void plat_list_wait(void);

/* Microseconds since some fixed point; only used when the runtime paces
 * itself in real time (rt_set_realtime(1)). */
uint64_t plat_time_us(void);

/* Large allocations (guest RAM, VRAM, SPU, transfer buffers), zeroed:
 * PSRAM on the board. Released with plat_free by rt_shutdown(). */
void* plat_alloc(uint32_t size);
void plat_free(void* p);

/* Real time only: the game is this far ahead of the wall clock; sleep (about
 * that long; less is fine). */
void plat_sleep_us(uint32_t us);

/* The memory card in port 0/1: a 128 KB card image file (psyz/mcd.h; made,
 * formatted, the first time the game looks), or NULL for an empty port. */
const char* plat_memcard_path(int port);

#ifdef RT_RV
/* The game's code was written to these addresses (recomp/rv translates it when
 * it starts) and is to run now: the caches are the platform's. */
void plat_code_sync(void* code, uint32_t bytes);
#endif

/* Called on the game's thread while a pause is requested (rt_pause(1)):
 * block until it is lifted. */
void plat_pause_wait(void);

/* ---- what the runtime offers the platform ---- */

/* The executable is the one the runtime is for: SLUS_008.84, USA Rev 1. */
int rt_exe_ok(const uint8_t* exe, uint32_t size);
/* Load a PS-X EXE into guest RAM and run it. Returns only after
 * rt_request_exit(). */
void rt_boot(const uint8_t* exe, uint32_t size);
/* What rt_boot will take from plat_alloc: bytes, and in *count allocations.
 * The order of the allocations is fixed. */
uint32_t rt_mem_bytes(int* count);
/* Save states, which the platform takes while the game's thread waits in
 * plat_pause_wait (a snapshot of the runtime's statics, plat_alloc's memory
 * and that thread's stack, restored at the same addresses). The rasterizer's
 * caches are this run's heap memory: rt_snap_preserve lists the statics
 * that point at them (up to max), whose values the platform keeps across a
 * restore; then rt_snap_restored() marks the caches stale. */
int rt_snap_preserve(void*** out, int max);
/* What the state's return addresses point into, besides the program: a
 * checksum of the code translated in this run (0: none). A state loads only
 * where it is the same. */
uint32_t rt_code_id(void);
/* Everything of rt_boot's is in its place (plat_alloc has given all that it will, the code is translated), and the game
 * runs: before that nothing of a state can be compared, nor put back. */
int rt_booted(void);
void rt_snap_restored(void);
/* With the game stopped at its checkpoint: once rt_gpu_queue_empty() (the
 * workers drained the GPU queue), rt_snap_dead lists the plat_alloc'd ranges
 * whose contents the state does not need (a restore leaves them as they
 * are). */
int rt_gpu_queue_empty(void);
int rt_snap_dead(void** ptr, uint32_t* size, int max);
/* After rt_boot returned: release everything the runtime allocated. */
void rt_shutdown(void);
/* Ask the game's thread to leave rt_boot at its next poll. */
void rt_request_exit(void);
/* Pause the game's thread at its next poll (it calls plat_pause_wait()), or
 * let it go again; time does not advance while paused. */
void rt_pause(int on);
/* Emulated time advances with the work done (deterministic). 0: as fast as
 * the host can; 1: no faster than real time (the board), slower when the
 * host cannot keep up. */
void rt_set_realtime(int on);
/* Before rt_boot: run the GPU's command stream on n other threads (1 or 2),
 * which the platform gives to rt_gpu_worker_n(&stop, idx) (returns once
 * *stop is set): idx 1 always, idx 0 too with two workers, which then draw
 * a band of rows each. On the board, worker idx must run on core idx.
 * rt_gpu_worker(&stop) is rt_gpu_worker_n(&stop, 1). */
void rt_gpu_set_async(int n);
/* With one worker: the platform runs plat_list_async's jobs on another
 * core, so the game's thread hands DrawOTag's lists over unwalked. */
void rt_gpu_set_list_walker(int on);
/* Whole lists drawn front to back, each pixel once: the same picture for less
 * than half of the instructions. With one worker and the list walker, or with no worker.
 * Called before rt_boot (with the other settings) it gets its memory: 1.6 MB
 * of plat_alloc's, which rt_mem_bytes counts either way, and on the board
 * 10 KB of internal RAM (PSRAM if there is none). After that it can be turned
 * off and on at any time, from any thread: from the next list on. A save state
 * fits a run that had the same setting before rt_boot. */
void rt_gpu_set_front_to_back(int on);
/* For a platform that ends a game without rt_shutdown: gives those 10 KB back
 * to the heap, if they are taken. Only once no task draws any more; as often as
 * one likes. */
void Draw_FrontFree(void);
/* The helper: lists drawn front to back in bands, some of them by a task on
 * the other core that runs rt_gpu_helper(&stop) (it returns once *stop is
 * set, after the band it is in) below the game's thread: it gets what the
 * game leaves idle, and when it gets nothing the worker draws it all. It can
 * stop, be deleted and start again at any time, and has nothing in a save
 * state. rt_gpu_set_helper(0 or 1) at any time: whether it gets bands.
 * The platform's side, none of it needed without a helper: */
void rt_gpu_set_helper(int on);
void rt_gpu_helper(volatile int* stop);
void plat_gpu_helper_wake(void); /* there are bands */
void plat_gpu_helper_wait(void); /* on the helper: until then, or a while */
/* the worker waits (plat_gpu_idle; the helper calls plat_gpu_kick) for the
 * helper's last band: over the game's thread with it, and back */
void plat_gpu_boost_helper(int on);
void rt_gpu_worker_n(volatile int* stop, int idx);
void rt_gpu_worker(volatile int* stop);
extern uint32_t g_rt_gpu_split, g_rt_gpu_barriers; /* two workers: telemetry */
/* Frameskip, one worker only: when the game has queued three more vblanks
 * behind the frame the worker is about to draw, that frame's primitives into
 * the display buffers are dropped (VRAM transfers, fills, state and drawing
 * elsewhere in VRAM still run) and its buffer is presented as `stale`. At
 * most `max` frames in a row; 0 = off. g_rt_gpu_skipped counts them. */
void rt_gpu_set_frameskip(int max);
extern uint32_t g_rt_gpu_skipped;
extern uint64_t g_rt_gpu_wait_us[2];
extern uint64_t g_rt_gpu_prod_wait_us; /* the CPU's thread waiting for the queue */

void rt_gpu_display(RtDisplay* d);
/* Record the GPU's command stream of vblanks [from, from + frames) to a file
 * (with VRAM as it was at the start), and replay such a recording through
 * the rasterizer: microseconds per vblank, the mean of `reps` runs. Front to
 * back, three runs that are not timed come first: what is made of the texture
 * pages is not in it (README.md). */
void rt_gpu_record(const char* path, uint32_t from, uint32_t frames);
uint32_t rt_gpu_bench(const uint32_t* rec, uint32_t words, int reps);
/* (the platform's, if it wants to count something else than time: the drawing
 * that is timed goes on, 1, and stops, 0) */
void plat_gpu_bench_part(int on);
void rt_gpu_bench_mode(int skip); /* 1: no span pixels, 2: triangle setup only, 3: no triangles */
extern uint16_t* g_rt_vram; /* 1024 x 512, allocated by rt_boot */

uint32_t rt_frame_count(void);
/* the cutscene movies (rt_movie.c): on by default; off skips them, as a
 * benchmark's fixed timeline needs */
void rt_set_movies(int on);

/* Where the game thread's time went, in microseconds since boot. */
typedef struct {
    uint64_t gpu;    /* GP0 packets: the rasterizer, VRAM transfers */
    uint64_t spu;    /* SPU emulation (sample generation) */
    uint64_t cd;     /* sector reads */
    uint64_t vblank; /* plat_vblank */
    uint64_t sleep;  /* real time: waiting for the wall clock */
    /* the GPU's lists (rt_gpu_set_list_walker); each written by one thread */
    uint64_t list;           /* the walker: DrawOTag's lists into the queue */
    uint64_t list_room;      /* ... of it waiting for the worker to make room */
    uint64_t lists;          /* lists walked */
    uint64_t list_wait;      /* the game's thread waiting for the walker */
    uint64_t list_waits;     /* how often */
    uint64_t list_wait_ram;  /* ... of it before transfers into RAM */
    uint64_t list_ram_syncs; /* transfers into RAM that waited */
} RtProf;
extern RtProf g_rt_prof;
/* Debug: log the GPU state commands of one frame (vblank number). */
void rt_set_gpu_trace(uint32_t frame);

#ifdef __cplusplus
}
#endif
