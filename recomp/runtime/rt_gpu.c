/* The GPU's two ports (GP0 commands / GP1 control) in front of psyz's
 * software rasterizer (soft_raster.inc.c, the same core the MGS and SOTN
 * ports use). The rasterizer draws primitives; this file splits the word
 * stream into packets, runs VRAM transfers, keeps the display state and
 * answers GPUSTAT / GPUREAD. */
#include <psyz.h>
#include <libgpu.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "draw.h"
#include "rt_internal.h"
#include "rt_platform.h"

/* VRAM (1 MB) comes from plat_alloc at boot, like the rest of the big
 * buffers: the board hands its memory to one game at a time. */
u16* g_rt_vram;
#ifndef SOFT_RASTER_IRAM
#define SOFT_RASTER_IRAM /* internal RAM is the board's scarce memory */
#endif
#if defined(ESP_PLATFORM) && defined(TPM_SPAN_IRAM)
#include "esp_attr.h"
#define SOFT_SPAN_IRAM IRAM_ATTR
#endif

#define SOFT_RASTER_STANDALONE
#define SOFT_RASTER_NO_FALLBACK
#ifndef ESP_PLATFORM
#define SOFT_RASTER_HOST_CORES /* two workers on threads: per-thread state */
__thread int psyz_host_core;
#endif
#ifdef ESP_PLATFORM
#define SOFT_RASTER_RECIP      /* RV32: no 64-bit divide (GCC nested function) */
#define SOFT_RASTER_NO_STATS   /* psyz's per-row / per-primitive counters (MGS's
                                * telemetry) cost the board ~3% of its drawing */
#define SOFT_RASTER_FLOAT_GRAD /* ...and the P4 has an FPU: gradients in float
                                * (exact fix-up included; the MGS port's setting) */
#endif
#ifdef RT_TILED_TEX
/* texels from an 8x8-tiled shadow of VRAM (psyz's SOFT_TILED_TEX). Measured
 * on the board: 27.6 ms per vblank of the level recording against 25.0
 * without; the re-tiling and dirty marking cost more than the cache lines
 * it saves on this game's textures. Off. */
#define SOFT_TILED_TEX
#endif
/* the core's ESP32 diagnostics name the MGS port's VRAM: point them at ours */
#define g_RawVram g_rt_vram
#include "platform/soft_raster.inc.c"
#include "platform/soft_front.inc.c"
#undef g_RawVram

#ifdef ESP_PLATFORM
/* psyz's own frame-buffer feedback test is the MGS port's (its frame buffer
 * layout): this file makes its own, below */
void Psyz_GpuBarrier(void) {}
#endif

/* telemetry symbols the rasterizer core references */
unsigned sotn_prim_cycles;
unsigned sotn_prim_census[8];
unsigned sotn_prim_cycles_by[8];
unsigned sotn_poly_kind[4];
unsigned sotn_move_count;
unsigned sotn_exeque_count;
unsigned sotn_push_count;
unsigned sotn_pkt_drops;

void Draw_Reset(void) {
    vram = g_rt_vram;
    Draw_TiledInit();
    for (int c = 0; c < 2; c++) {
        SoftState* s = &st_c[c];
        s->x0 = 0;
        s->x1 = VRAM_W - 1;
        s->ox = s->oy = 0;
        s->area_y0 = s->band_y0 = 0;
        s->area_y1 = s->band_y1 = VRAM_H - 1;
        s->y0 = 0;
        s->y1 = VRAM_H - 1;
        s->mask_or = 0;
        s->mask_check = 0;
        tw_c[c].uand = tw_c[c].vand = 0xFF;
        tw_c[c].uor = tw_c[c].vor = 0;
    }
}


/* ---- state ----
 * The GP0 stream is parsed where it is executed. With two workers (see
 * rt_gpu_set_async) both parse and execute the whole stream, each drawing
 * only its band of rows; everything below that is per worker lives in a
 * Parser, indexed like the rasterizer's own per-core state (soft_core()). */
static void gpu_drain(void);
#ifndef RING_WORDS
#define RING_WORDS (1u << 16)
#endif
/* Transfers to and from VRAM go through a buffer. With one smaller than VRAM (at least two rows of 1024 pixels) they do so
 * some rows at a time */
#ifndef XFER_PIXELS
#define XFER_PIXELS (VRAM_W * VRAM_H)
#endif
#define XFER_BYTES (XFER_PIXELS * 2 + 4)
static uint32_t* ring;             /* the async queue: entries of words (below) */
static uint32_t ring_w, ring_r[2]; /* words; producer / each worker (published) */
static uint32_t ring_r_local[2];   /* each worker's own position */
static int async_on;               /* 0: drawing on the CPU's thread; 1, 2 workers */
static volatile int prod_wait;     /* the CPU's thread waits for ring space */
/* DrawOTag's lists, walked on the platform's walker (gpu_list_defer): the
 * packets go into lbuf, which the worker reads where the ring says Q_LIST */
#ifndef LBUF_WORDS
#define LBUF_WORDS (1u << 16)
#endif
#define LBUF_MASK (LBUF_WORDS - 1)
#define LIST_JOBS 8u
static uint32_t* lbuf;
static uint32_t lbuf_w, lbuf_r;      /* words; the walker's / the worker's (published) */
static uint32_t list_req, list_done; /* lists handed over / walked (published) */
static uint32_t list_addr[LIST_JOBS];
/* the 4 KB pages of main RAM that walked lists' packets were in (bits only
 * ever set: the walker ORs in a walk's pages (atomically) when the walk is
 * done or has to wait; the game's thread reads them atomically, unordered):
 * a transfer into RAM waits for the walks only if it writes one of them.
 * What this cannot see is a list in pages no earlier list used, sent but
 * not walked yet, overwritten by a transfer in the next few milliseconds:
 * in TPM the packet buffers stay where they are (host model over the bench
 * with the latest possible walks: 14164 transfers let through, none into a
 * pending list's packets). */
static uint32_t list_pages[0x200000u / 4096u / 32u];
static int lbuf_wait;                /* the walker waits for room (the worker wakes it; atomics only) */
static uint32_t ot_lo[4], ot_hi[4];  /* the tables the game clears (DMA6) */
static int list_walker;              /* the platform has a walker */
/* whole lists front to back (rt_gpu_set_front_to_back; "front to back", below) */
#ifndef FRONT_PRIMS
#define FRONT_PRIMS 8192u
#endif
#ifndef FRONT_ARENA
#define FRONT_ARENA (1u << 16) /* words */
#endif
#ifndef HELPER_ARENA
#define HELPER_ARENA (1u << 14) /* the helper's (it draws a band at a time) */
#endif
#ifndef FRONT_PAGES
#define FRONT_PAGES 20 /* texture pages (the levels have up to 17) */
#endif
#define FRONT_BYTES                                                            \
    (FRONT_PAGES * FRONT_PAGE + (FRONT_ARENA + HELPER_ARENA) * 4 + FRONT_PRIMS * sizeof(FrontPrim))
static int front_want; /* asked for */
static int front_on;   /* ... and possible: any thread can turn it off and on */
static int front_now;  /* what the worker made of it, at the last list: it does what goes with it (what is written to
                        * VRAM followed, fills that wait) */
static uint8_t* front_memory; /* the pages, the arenas, the primitives */
#ifdef RT_FRONT_CHECK
static u16 *check_was, *check_want; /* VRAM before a batch, and as it should be after it */
#endif
static FrontPrim* front_prim;
static void* helper_on; /* NULL: no helper (rt_gpu_set_helper; a pointer, as those rt_snap_preserve keeps are) */
static u32* front_arena;
static FILE* rec_f;                  /* recording the stream (below) */
uint64_t g_rt_gpu_prod_wait_us;    /* ... and its time doing so (benchmarks) */

typedef struct {
    uint32_t cmd[16];
    int cmd_len, cmd_need;
    int poly_line; /* receiving a polyline: vertices until 0x5xxx5xxx */
    uint32_t pl_color, pl_prev_color, pl_prev_xy;
    int pl_have_prev, pl_expect_color, pl_gouraud;
    /* CPU -> VRAM (A0) and VRAM -> CPU (C0); only the lead worker keeps
     * the data, the other counts the words */
    RECT xfer_rect;
    uint32_t xfer_words, xfer_pos;
    int xfer_in, xfer_out;
    int xfer_have; /* pixels in the buffer (out: from its start on, the ones that are read already, too) */
    int xfer_rows; /* rows of the rectangle that are done */
    uint32_t gpuread_latch;
    uint32_t stat_draw; /* GPUSTAT bits 0-10 from E1 + mask bits */
    uint32_t e2, e3, e4, e5;
    int ax0, ay0, ax1, ay1; /* the draw area */
    uint32_t tpage;         /* E1 */
    /* a fill of the whole draw area that waits for the list after it (front to
     * back: it then only fills what the list leaves). It is done before all
     * else that touches VRAM or the area; what reads the area is not collected
     * (front_takes), so nothing sees that it is missing. */
    int fill;
    RECT fill_rect;
    uint32_t fill_colour;
} Parser;
static Parser P[2];
static uint16_t* xfer_buf;
static uint32_t dma_dir;
static int disp_off = 1, disp_x, disp_y, disp_mode, field;
static int disp_y1 = 16, disp_y2 = 256; /* GP1 07, scanlines (NTSC: 16..256) */
/* frameskip (below) */
static int fs_max, fs_skipping, fs_run, fs_dropped, fs_drew;
static uint32_t vbl_queued, vbl_done;
typedef struct {
    int x0, y0, x1, y1; /* a draw area the game used (E3 / E4) */
    int shown;          /* the display has started inside it */
    int stale;          /* primitives into it were dropped since its E3 */
} FsBuf;
#define FS_BUFS 4
static FsBuf fs_buf[FS_BUFS];
static int fs_cur = -1, fs_next;
static void fs_reset(void);

/* the worker that does what only one may (VRAM moves and transfers, the
 * display), and whose parser the CPU's thread reads back */
static inline int lead_idx(void) { return async_on ? 1 : 0; }
static inline Parser* me(void) { return &P[soft_core()]; }
static inline int is_lead(void) { return soft_core() == lead_idx(); }

/* ---- two workers: bands and rendezvous ----
 * Worker 1 draws the top `split` rows of the draw area (and every VRAM row
 * above), worker 0 the rest. The split moves at vblanks, a few rows at a
 * time, toward equal busy times; both read it only between the vblank's two
 * rendezvous, so they always agree on who owns a row. */
static int nworkers;
static int split = 120;
static uint64_t busy_us[2], wait_us[2];
uint32_t g_rt_gpu_split, g_rt_gpu_barriers; /* telemetry */
uint64_t g_rt_gpu_wait_us[2];               /* each worker's time at rendezvous */

static void apply_band(Parser* p) {
    if (nworkers != 2) {
        Draw_SetBand(0, VRAM_H - 1);
        return;
    }
    int s = p->ay0 + split;
    if (s > VRAM_H) s = VRAM_H;
    if (soft_core() == 1) Draw_SetBand(0, s - 1);
    else Draw_SetBand(s, VRAM_H - 1);
}

uint32_t g_bar_why[4]; /* debug: feedback, load, move/store, vblank */
static volatile int bar_count;
static volatile unsigned bar_gen;
static void barrier_(int counted);
static void gpu_barrier(void) { barrier_(1); }
static void barrier_(int counted) {
    if (nworkers != 2) return;
    const unsigned gen = __atomic_load_n(&bar_gen, __ATOMIC_ACQUIRE);
    if (__atomic_add_fetch(&bar_count, 1, __ATOMIC_ACQ_REL) == 2) {
        __atomic_store_n(&bar_count, 0, __ATOMIC_RELAXED);
        __atomic_store_n(&bar_gen, gen + 1, __ATOMIC_RELEASE);
        if (soft_core() == 1) g_rt_gpu_barriers++;
        return;
    }
    const uint64_t t0 = plat_time_us();
    uint32_t n = 0;
    while (__atomic_load_n(&bar_gen, __ATOMIC_ACQUIRE) == gen) {
        if ((++n & 0xFFF) == 0 && plat_time_us() - t0 > 2000000) {
            RT_LOG("gpu: worker %d alone at a rendezvous for 2 s", soft_core());
            break;
        }
    }
    const uint64_t waited = plat_time_us() - t0;
    if (counted) wait_us[soft_core()] += waited; /* not work */
    g_rt_gpu_wait_us[soft_core()] += waited;
}

void rt_gpu_display(RtDisplay* d) {
    static const int hres[4] = {256, 320, 512, 640};
    d->x = disp_x;
    d->y = disp_y;
    d->w = (disp_mode & 0x40) ? 368 : hres[disp_mode & 3];
    d->h = (disp_mode & 0x04) && (disp_mode & 0x20) ? 480 : 240;
    d->rgb24 = (disp_mode >> 4) & 1;
    d->enabled = !disp_off;
    const int scale = d->h == 480 ? 2 : 1;
    int top = (disp_y1 - 16) * scale, lines = (disp_y2 - disp_y1) * scale;
    if (top < 0) top = 0;
    if (top > d->h) top = d->h;
    if (lines < 0) lines = 0;
    if (top + lines > d->h) lines = d->h - top;
    d->top = top;
    d->lines = lines;
    d->stale = 0;
}

void gpu_reset(void) {
    Draw_Reset();
    memset(P, 0, sizeof P);
    for (int i = 0; i < 2; i++) {
        P[i].ax1 = VRAM_W - 1;
        P[i].ay1 = VRAM_H - 1;
    }
    split = 120;
    disp_off = 1;
    if (!xfer_buf) xfer_buf = (uint16_t*)plat_alloc(XFER_BYTES);
    if (!xfer_buf) rt_fatal("no memory for VRAM transfers");
}

int gpu_alloc(void) {
    if (!g_rt_vram) g_rt_vram = (u16*)plat_alloc(VRAM_W * VRAM_H * 2);
#ifdef SOFT_TILED_TEX
    {
        /* the rasterizer's tiled texture shadow, from the same pool */
        void** ts = Draw_TiledSlot();
        if (!*ts) *ts = plat_alloc(VRAM_W * VRAM_H * 2);
        if (!*ts) return 0;
    }
#endif
    if (async_on && !ring) ring = (uint32_t*)plat_alloc(RING_WORDS * sizeof(uint32_t));
    front_on = 0;
    ring_w = ring_r[0] = ring_r[1] = 0;
    lbuf_w = lbuf_r = list_req = list_done = 0;
    memset(list_pages, 0, sizeof list_pages);
    memset(ot_lo, 0, sizeof ot_lo);
    memset(ot_hi, 0, sizeof ot_hi);
    vbl_queued = vbl_done = 0;
    fs_skipping = fs_run = fs_dropped = fs_drew = 0;
    fs_reset();
    return g_rt_vram != NULL;
}

static int front_can(void) { return front_want && front_memory && nworkers != 2 && Draw_FrontInit(); }
static void front_parts(void) { /* front_memory: the texture pages, the arenas, the primitives */
    Draw_FrontTexels(front_memory, FRONT_PAGES);
    front_arena = (u32*)(front_memory + FRONT_PAGES * FRONT_PAGE);
    front_prim = (FrontPrim*)(front_arena + FRONT_ARENA + HELPER_ARENA);
}
/* The walked lists, and what front to back needs. After everything else: a save state does without them (rt_snap_dead), so
 * that they may be outside of the platform's block, if that has not got room for all */
void gpu_alloc_front(void) {
    if (((async_on && list_walker) || (!async_on && front_want)) && !lbuf)
        lbuf = (uint32_t*)plat_alloc(LBUF_WORDS * sizeof(uint32_t));
    if (front_want && lbuf && !front_memory) {
        front_memory = (uint8_t*)plat_alloc(FRONT_BYTES);
        if (front_memory) front_parts();
    }
#ifdef RT_FRONT_CHECK
    /* (gpu_mem_bytes does not count these) */
    if (front_memory && !check_was) check_was = (u16*)plat_alloc(VRAM_W * VRAM_H * 2);
    if (front_memory && !check_want) check_want = (u16*)plat_alloc(VRAM_W * VRAM_H * 2);
#endif
    front_now = 0;
    front_on = front_can();
}

/* what gpu_alloc, gpu_reset and gpu_alloc_front take from plat_alloc: (bytes, count) */
uint32_t gpu_mem_bytes(int* count) {
    uint32_t n = VRAM_W * VRAM_H * 2;              /* VRAM */
    n += XFER_BYTES;                               /* transfers */
    n += RING_WORDS * sizeof(uint32_t);            /* the async queue (if any) */
    n += LBUF_WORDS * sizeof(uint32_t);            /* the walked lists (if any) */
    n += FRONT_BYTES;                              /* front to back (if it is) */
    *count += 5;
#ifdef SOFT_TILED_TEX
    n += VRAM_W * VRAM_H * 2;                      /* the tiled texture shadow */
    *count += 1;
#endif
    return n;
}

/* Save states (the platform's): the rasterizer's caches are heap memory of
 * this run, held in statics a restore overwrites. The platform keeps these
 * pointers across the restore, then rt_snap_restored() marks every cache
 * stale (their contents describe the VRAM before it). */
int rt_snap_preserve(void*** out, int max) {
    int n = 0;
#ifdef ESP_PLATFORM
    int mips = 0;
    void** mip = Draw_MipSlot(&mips);
    for (int i = 0; i < mips && n < max; i++) out[n++] = &mip[i];
    if (n < max) out[n++] = Draw_MipGenSlot();
    if (n < max) out[n++] = Draw_TiledSlot();
    if (n < max) out[n++] = Draw_FrontSlot();
    if (n < max) out[n++] = &helper_on;
    if (n < max) out[n++] = (void**)&lbuf;
    if (n < max) out[n++] = (void**)&front_memory; /* (outside of the platform's block, where that has no room for it) */
#else
    (void)out;
    (void)max;
#endif
    return n;
}
void rt_snap_restored(void) {
    if (front_memory) front_parts();
    front_now = 0;
    front_on = front_can(); /* (the state's run may have had the memory for it, and this one not) */
    Draw_FrontForget();
#ifdef ESP_PLATFORM
    Draw_FlushCaches();
#endif
}
static inline uint32_t ring_tail(void);
/* the GPU queue holds nothing (the workers drained it) */
int rt_gpu_queue_empty(void) {
    return !async_on || !ring ||
           (ring_tail() == ring_w && __atomic_load_n(&list_done, __ATOMIC_ACQUIRE) == list_req &&
            __atomic_load_n(&lbuf_r, __ATOMIC_ACQUIRE) == lbuf_w);
}
/* plat_alloc'd ranges a state need not hold right now: the queue once it is
 * empty, and the transfer buffer past the transfer in progress (if any) */
int rt_snap_dead(void** ptr, uint32_t* size, int max) {
    int n = 0;
    if (ring && rt_gpu_queue_empty() && n < max) {
        ptr[n] = ring;
        size[n++] = RING_WORDS * sizeof(uint32_t);
        if (lbuf && n < max) {
            ptr[n] = lbuf;
            size[n++] = LBUF_WORDS * sizeof(uint32_t);
        }
        if (front_memory && n < max) { /* (nothing, or made from VRAM) */
            ptr[n] = front_memory;
            size[n++] = FRONT_BYTES;
        }
    }
    uint32_t live = 0;
    for (int i = 0; i < 2; i++)
        if (P[i].xfer_in || P[i].xfer_out) {
            const uint32_t b = P[i].xfer_words * 4;
            if (b > live) live = b;
        }
    const uint32_t all = XFER_BYTES;
    if (live > all) live = all;
    if (xfer_buf && live < all && n < max) {
        ptr[n] = (uint8_t*)xfer_buf + live;
        size[n++] = all - live;
    }
    return n;
}

void gpu_free(void) {
    gpu_drain();
    plat_free(ring);
    ring = NULL;
    plat_free(lbuf);
    lbuf = NULL;
    plat_free(front_memory);
    front_memory = NULL;
#ifdef RT_FRONT_CHECK
    plat_free(check_was);
    plat_free(check_want);
    check_was = check_want = NULL;
#endif
    front_on = front_now = 0;
#ifdef SOFT_TILED_TEX
    {
        void** ts = Draw_TiledSlot(); /* (plat_alloc's, not the caches' own) */
        plat_free(*ts);
        *ts = NULL;
    }
#endif
#ifdef ESP_PLATFORM
    Draw_FreeCaches();
    Draw_FrontFree();
#endif
    plat_free(xfer_buf);
    plat_free(g_rt_vram);
    xfer_buf = NULL;
    g_rt_vram = NULL;
    vram = NULL;
}

void gpu_vblank(void) { field ^= 1; }

/* primitives were drawn: what is made of VRAM's palettes, and of its textures
 * (front to back, below), follows it */
static void area_drawn(const Parser* p) {
    const int w = p->ax1 - p->ax0 + 1, h = p->ay1 - p->ay0 + 1;
    if (front_now) Draw_FrontWritten(p->ax0, p->ay0, w, h);
    else Draw_PalettesWritten(p->ax0, p->ay0, w, h);
}

/* the fill that waits, now */
static void fill_now(Parser* p) {
    if (!p->fill) return;
    p->fill = 0;
    Draw_FrontWritten(p->fill_rect.x, p->fill_rect.y, p->fill_rect.w, p->fill_rect.h);
    Draw_ClearImage(&p->fill_rect, p->fill_colour & 0xFF, (p->fill_colour >> 8) & 0xFF, (p->fill_colour >> 16) & 0xFF);
}

static int s11v(uint32_t v) { return (int)(((v & 0x7FF) ^ 0x400) - 0x400); }

/* the next rows of a transfer's rectangle, `rows` of them if there are as many */
static RECT xfer_part(const Parser* p, int rows) {
    RECT r = p->xfer_rect;
    r.y = (short)((r.y + p->xfer_rows) & (VRAM_H - 1));
    if (rows > r.h - p->xfer_rows) rows = r.h - p->xfer_rows;
    r.h = (short)rows;
    return r;
}
/* out of VRAM: the next rows into the buffer; xfer_have: how many of its pixels are read already */
static void xfer_more(Parser* p) {
    const RECT r = xfer_part(p, (int)(XFER_PIXELS / (uint32_t)p->xfer_rect.w));
    if (r.h > 0) Draw_StoreImage(&r, (u_long*)xfer_buf);
    xfer_buf[r.w * r.h] = 0; /* (of an odd number the last word's other half) */
    p->xfer_rows += r.h;
    p->xfer_have = 0;
}
static uint32_t xfer_next(Parser* p) {
    const int in = (int)(XFER_PIXELS / (uint32_t)p->xfer_rect.w) * p->xfer_rect.w; /* (what a full buffer has) */
    if (p->xfer_have >= in && p->xfer_rows < p->xfer_rect.h) xfer_more(p);
    return xfer_buf[p->xfer_have++];
}

/* words in a GP0 packet, from its first word */
static int packet_len(uint32_t w) {
    uint32_t c = w >> 24;
    if (c >= 0x20 && c < 0x40) {
        int n = (c & 8) ? 4 : 3;
        int tex = (c & 4) != 0, gou = (c & 0x10) != 0;
        return 1 + n * (1 + tex) + (gou ? n - 1 : 0);
    }
    if (c >= 0x40 && c < 0x60) return (c & 0x10) ? 4 : 3; /* single lines */
    if (c >= 0x60 && c < 0x80) {
        int tex = (c & 4) != 0;
        int var = ((c >> 3) & 3) == 0;
        return 2 + tex + var;
    }
    if (c >= 0x80 && c < 0xA0) return 4;
    if (c >= 0xA0 && c < 0xE0) return 3;
    if (c == 0x02) return 3;
    return 1;
}

static void draw_line(uint32_t c0, uint32_t xy0, uint32_t c1, uint32_t xy1, int semi) {
    u_long pk[4];
    pk[0] = (u_long)((c0 & 0xFFFFFF) | ((0x50u | (semi ? 2 : 0)) << 24));
    pk[1] = xy0;
    pk[2] = c1 & 0xFFFFFF;
    pk[3] = xy1;
    Draw_PushPrim(pk, 4);
}

/* A textured primitive whose texture page overlaps the draw area samples
 * pixels this frame is drawing: with two workers, both must have drawn
 * everything before it. Decided from the stream alone, so both agree. */
static int samples_draw_area(const Parser* p, uint32_t tpage) {
    const int px = (int)(tpage & 0xF) * 64, py = (int)((tpage >> 4) & 1) * 256;
    const int bpp = (tpage >> 7) & 3;
    const int w = bpp == 0 ? 64 : bpp == 1 ? 128 : 256;
    return px + w > p->ax0 && px <= p->ax1 && py + 256 > p->ay0 && py <= p->ay1;
}

/* rt_set_gpu_trace(n): log the state commands of frame n, with the number of
 * primitives between them (comparing a board against the desktop) */
static uint32_t trace_frame = 0xFFFFFFFFu, trace_prims;
void rt_set_gpu_trace(uint32_t frame) { trace_frame = frame; }
static void trace_packet(const Parser* p, uint32_t c) {
    if (rt_frame_count() != trace_frame || !is_lead()) return;
    if (c >= 0x20 && c < 0x80) {
        if (trace_prims++ < 6 && c < 0x40) {
            printf("[gpu] f%u prim", (unsigned)trace_frame);
            for (int i = 0; i < p->cmd_len; i++) printf(" %08X", (unsigned)p->cmd[i]);
            printf(" | ofs %d,%d clip %d..%d\n", st.ox, st.oy, st.y0, st.y1);
        }
        return;
    }
    printf("[gpu] f%u +%u prims | %02X %08X %08X %08X | band %d..%d area %d..%d clip %d..%d\n",
           (unsigned)trace_frame, (unsigned)trace_prims, (unsigned)c, (unsigned)p->cmd[0],
           (unsigned)(p->cmd_len > 1 ? p->cmd[1] : 0), (unsigned)(p->cmd_len > 2 ? p->cmd[2] : 0),
           st.band_y0, st.band_y1, st.area_y0, st.area_y1, st.y0, st.y1);
    trace_prims = 0;
}

/* g_rt_prof.gpu: the drawing's time. On a worker, its busy spells (timed
 * per ring drain: a clock read per packet cost the board ~1 us each);
 * synchronously, per packet. */
static void exec_packet_(Parser* p);
static int timing_packets = 1;
static void exec_packet(Parser* p) {
    if (!timing_packets) {
        exec_packet_(p);
        return;
    }
    uint64_t t0 = plat_time_us();
    exec_packet_(p);
    g_rt_prof.gpu += plat_time_us() - t0;
}
/* ---- frameskip (rt_gpu_set_frameskip) ----
 * Decided by the worker at each vblank marker for the drawing up to the next
 * one (the game queues a frame's whole list between two vblanks). Only
 * primitives into a display buffer are dropped: the draw areas the game set
 * are remembered, and one is a display buffer once a vblank's display
 * address fell inside it (not at its corner: letterboxed cutscenes start the
 * display lower down). A buffer is `stale` from a dropped primitive until the
 * game starts drawing it again (E3) in a drawn frame. */
uint32_t g_rt_gpu_skipped;
void rt_gpu_set_frameskip(int max) { fs_max = max < 0 ? 0 : max; }

static void fs_area_start(int x, int y) {
    int b = -1;
    for (int i = 0; i < FS_BUFS; i++)
        if (fs_buf[i].x0 == x && fs_buf[i].y0 == y) b = i;
    if (b < 0) {
        b = fs_next;
        fs_next = (fs_next + 1) % FS_BUFS;
        fs_buf[b].x0 = x;
        fs_buf[b].y0 = y;
        fs_buf[b].x1 = VRAM_W - 1;
        fs_buf[b].y1 = VRAM_H - 1;
        fs_buf[b].shown = fs_buf[b].stale = 0;
    }
    fs_cur = b;
    if (!fs_skipping) fs_buf[b].stale = 0; /* drawn afresh from here */
}
static void fs_reset(void) {
    for (int i = 0; i < FS_BUFS; i++) {
        fs_buf[i].x0 = fs_buf[i].y0 = -1;
        fs_buf[i].shown = fs_buf[i].stale = 0;
    }
    fs_cur = -1;
    fs_next = 0;
}

static void exec_packet_(Parser* p) {
    uint32_t* cmd = p->cmd;
    uint32_t c = cmd[0] >> 24;
    trace_packet(p, c);
    if (p->fill && ((c > 0x01 && c < 0xE0) || c == 0xE3 || c == 0xE4)) fill_now(p);
    if (c >= 0x20 && c < 0x80) {
        if (fs_max && fs_cur >= 0 && fs_buf[fs_cur].shown) {
            if (fs_skipping) {
                fs_buf[fs_cur].stale = fs_dropped = 1;
                return;
            }
            fs_drew = 1;
        }
        if (nworkers == 2 && (c & 4)) {
            /* polygons carry their texpage in the second texcoord word */
            uint32_t tp = c < 0x40 ? cmd[(c & 0x10) ? 5 : 4] >> 16 : p->tpage;
            if (samples_draw_area(p, tp)) { if (is_lead()) g_bar_why[0]++; gpu_barrier(); }
        }
        u_long pk[16];
        for (int i = 0; i < p->cmd_len; i++) pk[i] = cmd[i];
        Draw_PushPrim(pk, p->cmd_len);
        area_drawn(p);
        return;
    }
    if (c == 0x02) { /* fill: ignores draw area, offset and mask; band-clipped */
        RECT r;
        r.x = (short)(cmd[1] & 0x3F0);
        r.y = (short)((cmd[1] >> 16) & 0x1FF);
        r.w = (short)(((cmd[2] & 0x3FF) + 15) & ~15);
        r.h = (short)((cmd[2] >> 16) & 0x1FF);
        if (fs_max && fs_skipping && nworkers == 1) {
            /* a dropped frame's clear of a display buffer: dropped with it */
            for (int i = 0; i < FS_BUFS; i++) {
                FsBuf* f = &fs_buf[i];
                if (f->shown && r.x >= f->x0 && r.x + r.w - 1 <= f->x1 && r.y >= f->y0 &&
                    r.y + r.h - 1 <= f->y1) {
                    f->stale = fs_dropped = 1;
                    return;
                }
            }
        }
        if (front_now && !rec_f && r.x == p->ax0 && r.y == p->ay0 && r.x + r.w - 1 == p->ax1 && r.y + r.h - 1 == p->ay1) {
            p->fill = 1;
            p->fill_rect = r;
            p->fill_colour = cmd[0];
            return;
        }
        if (front_now) Draw_FrontWritten(r.x, r.y, r.w, r.h);
        Draw_ClearImage(&r, cmd[0] & 0xFF, (cmd[0] >> 8) & 0xFF, (cmd[0] >> 16) & 0xFF);
        return;
    }
    if (c >= 0x80 && c < 0xA0) { /* VRAM -> VRAM: one worker, the rows of both */
        RECT r;
        r.x = (short)(cmd[1] & 0x3FF);
        r.y = (short)((cmd[1] >> 16) & 0x1FF);
        r.w = (short)(cmd[3] & 0x3FF ? cmd[3] & 0x3FF : 0x400);
        r.h = (short)((cmd[3] >> 16) & 0x1FF ? (cmd[3] >> 16) & 0x1FF : 0x200);
        if (is_lead()) g_bar_why[2]++;
        gpu_barrier();
        if (front_now) Draw_FrontWritten(cmd[2] & 0x3FF, (cmd[2] >> 16) & 0x1FF, r.w, r.h);
        if (is_lead()) Draw_MoveImage(&r, cmd[2] & 0x3FF, (cmd[2] >> 16) & 0x1FF);
        gpu_barrier();
        return;
    }
    if (c >= 0xA0 && c < 0xE0) {
        RECT* r = &p->xfer_rect;
        r->x = (short)(cmd[1] & 0x3FF);
        r->y = (short)((cmd[1] >> 16) & 0x1FF);
        r->w = (short)(((cmd[2] & 0xFFFF) - 1) & 0x3FF) + 1;
        r->h = (short)((((cmd[2] >> 16) & 0xFFFF) - 1) & 0x1FF) + 1;
        p->xfer_words = ((uint32_t)r->w * r->h + 1) / 2;
        p->xfer_pos = 0;
        p->xfer_have = p->xfer_rows = 0;
        if (c < 0xC0) {
            p->xfer_in = 1;
        } else {
            gpu_barrier();
            if (is_lead()) {
                p->xfer_have = p->xfer_rows = 0;
                xfer_more(p);
                p->xfer_out = 1;
            }
            gpu_barrier();
        }
        return;
    }
    switch (c) {
    case 0xE1:
        p->stat_draw = (p->stat_draw & ~0x7FFu) | (cmd[0] & 0x7FF);
        p->tpage = cmd[0] & 0xFFFF;
        {
            uint32_t w = cmd[0];
            Draw_SetTexpageMode((ParamDrawTexpageMode*)&w);
        }
        break;
    case 0xE2:
        p->e2 = cmd[0] & 0xFFFFF;
        Draw_SetTextureWindowE2(p->e2);
        break;
    case 0xE3:
        p->e3 = cmd[0] & 0xFFFFF;
        p->ax0 = p->e3 & 0x3FF;
        p->ay0 = (p->e3 >> 10) & 0x1FF;
        if (fs_max) fs_area_start(p->ax0, p->ay0);
        Draw_SetAreaStart(p->ax0, p->ay0);
        apply_band(p);
        break;
    case 0xE4:
        p->e4 = cmd[0] & 0xFFFFF;
        p->ax1 = p->e4 & 0x3FF;
        p->ay1 = (p->e4 >> 10) & 0x1FF;
        Draw_SetAreaEnd(p->ax1, p->ay1);
        if (fs_max && fs_cur >= 0) {
            fs_buf[fs_cur].x1 = p->ax1;
            fs_buf[fs_cur].y1 = p->ay1;
        }
        break;
    case 0xE5:
        p->e5 = cmd[0] & 0x3FFFFF;
        Draw_SetOffset(s11v(p->e5), s11v(p->e5 >> 11));
        break;
    case 0xE6:
        p->stat_draw = (p->stat_draw & ~0x1800u) | ((cmd[0] & 3) << 11);
        Draw_SetMask(cmd[0] & 1, (cmd[0] >> 1) & 1);
        break;
    default:
        break; /* 00 nop, 01 cache, 1F irq, E0/E7 */
    }
}

static void gp0_exec(Parser* p, uint32_t w) {
    if (p->xfer_in) {
        const int lead = is_lead();
        if (lead) {
            xfer_buf[p->xfer_have] = (uint16_t)w;
            xfer_buf[p->xfer_have + 1] = (uint16_t)(w >> 16);
        }
        p->xfer_have += 2;
        if (++p->xfer_pos >= p->xfer_words || p->xfer_have + 2 > XFER_PIXELS) {
            if (p->xfer_pos >= p->xfer_words) p->xfer_in = 0;
            /* one worker writes it, and nobody draws past it before then:
             * it may be a texture the other band's next primitive reads, or
             * a picture the other worker is about to draw over */
            if (lead) g_bar_why[1]++;
            gpu_barrier();
            if (lead) {
                uint64_t t0 = timing_packets ? plat_time_us() : 0;
                const RECT r = xfer_part(p, p->xfer_have / p->xfer_rect.w);
                if (front_now) Draw_FrontWritten(r.x, r.y, r.w, r.h);
                Draw_LoadImage(&r, (u_long*)xfer_buf);
                if (timing_packets) g_rt_prof.gpu += plat_time_us() - t0;
            }
            gpu_barrier();
            /* (the beginning of a row stays for the next part) */
            const int went = p->xfer_have / p->xfer_rect.w * p->xfer_rect.w;
            p->xfer_rows += p->xfer_have / p->xfer_rect.w;
            p->xfer_have -= went;
            if (lead && p->xfer_in) memmove(xfer_buf, xfer_buf + went, (size_t)p->xfer_have * 2);
        }
        return;
    }
    if (p->poly_line) {
        if ((w & 0xF000F000u) == 0x50005000u) { /* (where a corner or a colour would come) */
            p->poly_line = 0;
            return;
        }
        if (p->pl_expect_color) {
            p->pl_color = w;
            p->pl_expect_color = 0;
            return;
        }
        if (p->pl_have_prev) {
            fill_now(p);
            draw_line(p->pl_prev_color, p->pl_prev_xy, p->pl_color, w, (p->cmd[0] >> 25) & 1);
            area_drawn(p);
        }
        p->pl_prev_color = p->pl_color;
        p->pl_prev_xy = w;
        p->pl_have_prev = 1;
        p->pl_expect_color = p->pl_gouraud;
        return;
    }
    if (p->cmd_len == 0) {
        uint32_t c = w >> 24;
        if (c >= 0x40 && c < 0x60 && (c & 0x08)) { /* polyline */
            p->cmd[0] = w;
            p->poly_line = 1;
            p->pl_gouraud = (c & 0x10) != 0;
            p->pl_color = w;
            p->pl_have_prev = 0;
            p->pl_expect_color = 0;
            return;
        }
        p->cmd_need = packet_len(w);
    }
    p->cmd[p->cmd_len++] = w;
    if (p->cmd_len >= p->cmd_need) {
        exec_packet(p);
        p->cmd_len = 0;
    }
}

/* GP1, the drawing side: what the command stream's parser and the GP0
 * state own (runs where GP0 runs) */
static void gp1_exec(Parser* p, uint32_t w) {
    uint32_t c = (w >> 24) & 0x3F;
    switch (c) {
    case 0x00:
        p->cmd_len = 0;
        p->poly_line = p->xfer_in = p->xfer_out = 0;
        p->stat_draw = 0;
        break;
    case 0x01:
        p->cmd_len = 0;
        p->poly_line = p->xfer_in = 0;
        break;
    case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16: case 0x17:
    case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E: case 0x1F:
        switch (w & 7) {
        case 2: p->gpuread_latch = p->e2; break;
        case 3: p->gpuread_latch = p->e3; break;
        case 4: p->gpuread_latch = p->e4; break;
        case 5: p->gpuread_latch = p->e5; break;
        case 7: p->gpuread_latch = 2; break; /* GPU version */
        default: break;
        }
        break;
    default: break;
    }
}

/* GP1, the display side: registers the CPU's thread reads back (GPUSTAT,
 * the display area for the vblank) */
static void gp1_display(uint32_t w) {
    switch ((w >> 24) & 0x3F) {
    case 0x00: disp_off = 1; dma_dir = 0; disp_y1 = 16; disp_y2 = 256; break;
    case 0x03: disp_off = w & 1; break;
    case 0x04: dma_dir = w & 3; break;
    case 0x05:
        disp_x = w & 0x3FE;
        disp_y = (w >> 10) & 0x1FF;
        break;
    case 0x07:
        disp_y1 = (int)(w & 0x3FF);
        disp_y2 = (int)((w >> 10) & 0x3FF);
        break;
    case 0x08: disp_mode = w & 0xFF; break;
    default: break;
    }
}

/* ---- the GPU on other threads (rt_gpu_set_async) ----
 * The real GPU works through its command FIFO while the CPU runs on; here
 * the CPU's thread queues GP0 words (and the drawing half of GP1) in a ring,
 * and one or two workers execute them on the other cores. A vblank marker
 * in the ring presents the display after exactly the drawing queued before
 * it. Reads of GPU state that depend on the drawing (GPUREAD, VRAM -> CPU)
 * wait for the ring to drain.
 * An entry is a kind word (the low byte; the rest is the kind's) and a
 * value, or for Q_GP0N, n GP0 words straight after it (kind | n << 8): a
 * DMA packet goes in as one copy. */
enum { Q_GP0, Q_GP1, Q_VBLANK, Q_GP0N, Q_LIST };
#define RING_MASK (RING_WORDS - 1)

void rt_gpu_set_async(int n) {
    async_on = n > 0;
    nworkers = n;
}
void rt_gpu_set_list_walker(int on) { list_walker = on; }

#define KICK_BATCH 256u /* words */
static inline uint32_t ring_load(uint32_t* p) { return __atomic_load_n(p, __ATOMIC_ACQUIRE); }
static inline uint32_t ring_tail(void) {
    uint32_t a = ring_load(&ring_r[1]);
    if (nworkers == 2) {
        uint32_t b = ring_load(&ring_r[0]);
        if ((int32_t)(b - a) < 0) a = b;
    }
    return a;
}

/* room for n more words, waiting for the workers if the ring is full */
static inline void ring_room(uint32_t w, uint32_t n) {
    if (w + n - ring_tail() > RING_WORDS) {
        plat_gpu_kick();
        prod_wait = 1;
        const uint64_t t0 = plat_time_us();
        while (w + n - ring_tail() > RING_WORDS) plat_gpu_idle();
        g_rt_gpu_prod_wait_us += plat_time_us() - t0;
        prod_wait = 0;
    }
}
/* publish the words up to w + n; a worker that ran dry is woken once a
 * batch has built up (or at the vblank, a drain, a full queue; it also
 * looks again every tick): a wake per word cost the board a context switch
 * per word, and the second worker preempts the game on its core */
static inline void ring_publish(uint32_t w, uint32_t n) {
    __atomic_store_n(&ring_w, w + n, __ATOMIC_RELEASE);
    const uint32_t r1 = ring_load(&ring_r[1]);
    if ((w - r1 < KICK_BATCH && w + n - r1 >= KICK_BATCH) ||
        (nworkers == 2 && w - ring_load(&ring_r[0]) < KICK_BATCH &&
         w + n - ring_load(&ring_r[0]) >= KICK_BATCH))
        plat_gpu_kick();
}

static void ring_push(uint32_t kind, uint32_t v) {
    const uint32_t w = ring_w;
    ring_room(w, 2);
    ring[w & RING_MASK] = kind;
    ring[(w + 1) & RING_MASK] = v;
    ring_publish(w, 2);
}

static void gpu_drain(void) {
    if (!async_on || !ring) return;
    gpu_list_sync();
    plat_gpu_kick();
    if (ring_tail() != ring_w) {
        prod_wait = 1;
        const uint64_t t0 = plat_time_us();
        while (ring_tail() != ring_w) plat_gpu_idle();
        g_rt_gpu_prod_wait_us += plat_time_us() - t0;
        prod_wait = 0;
    }
}

/* the vblank marker: both workers have drawn everything before it; the lead
 * moves the split and presents while the other waits */
static void vblank_marker(uint32_t kind, uint32_t v) {
    if (is_lead()) {
        g_bar_why[3]++;
        if (getenv("RT_BARLOG") && g_bar_why[3] % 60 == 0)
            printf("[gpu] barriers: feedback %u load %u move %u vblank %u\n", g_bar_why[0], g_bar_why[1], g_bar_why[2], g_bar_why[3]);
    }
    barrier_(0); /* (the vblank's waits are outside the busy spells) */
    fill_now(me());
    if (is_lead()) {
        if (nworkers == 2) {
            const int64_t w1 = (int64_t)busy_us[1] - (int64_t)wait_us[1];
            const int64_t w0 = (int64_t)busy_us[0] - (int64_t)wait_us[0];
            if (w1 > w0 + 1000 && split > 16) split -= 4;
            else if (w0 > w1 + 1000 && split < 232) split += 4;
            busy_us[0] = busy_us[1] = wait_us[0] = wait_us[1] = 0;
            g_rt_gpu_split = (uint32_t)split;
        }
        RtDisplay d;
        d.x = (int)(v & 0x3FF);
        d.y = (int)((v >> 10) & 0x1FF);
        d.w = (int)((v >> 19) & 0x3FF);
        d.h = (v >> 29) & 1 ? 480 : 240;
        d.rgb24 = (int)((v >> 30) & 1);
        d.enabled = (int)((v >> 31) & 1);
        d.top = (int)((kind >> 8) & 0x3FF);
        d.lines = (int)((kind >> 20) & 0x3FF);
        d.stale = 0;
        if (fs_max && nworkers == 1) {
            /* the draw areas the display starts in */
            for (int i = 0; i < FS_BUFS; i++) {
                FsBuf* f = &fs_buf[i];
                if (d.x >= f->x0 && d.x <= f->x1 && d.y >= f->y0 && d.y <= f->y1) {
                    f->shown = 1;
                    d.stale |= f->stale;
                }
            }
            /* the interval that ended: a frame dropped or drawn */
            if (fs_dropped) {
                fs_run++;
                g_rt_gpu_skipped++;
            } else if (fs_drew) {
                fs_run = 0;
            }
            fs_dropped = fs_drew = 0;
            /* the next: dropped if the game is three vblanks further on (with two, a frame that took somewhat longer than
             * the others cost another one, though there was time to catch up) */
            const int32_t behind = (int32_t)(__atomic_load_n(&vbl_queued, __ATOMIC_ACQUIRE) - ++vbl_done);
            fs_skipping = behind >= 3 && fs_run < fs_max;
        }
        plat_display_ready(&d);
    }
    barrier_(0);
    apply_band(me()); /* the split may have moved */
}

/* ---- DrawOTag's lists on the walker ----
 * A linked-list DMA (the ordering table and the packets it chains, all in
 * main RAM) costs the game's thread a walk and a copy of every packet. With
 * a walker (rt_gpu_set_list_walker), a list that starts in one of the
 * tables the game clears with DMA6 is handed over instead: its address goes
 * to the walker, a Q_LIST entry into the ring, and the game runs on as if
 * the transfer were done (it is, as far as it can tell: the DMA completes
 * at once either way). The walker copies the packets into lbuf; the worker,
 * at the Q_LIST, draws them from there. So the drawing is in the same
 * order, and the same, as long as nothing writes the list before the walker
 * has read it. The game rebuilds a table, and the packets it chains, only
 * after clearing it (DMA6, which waits here for the walks of the lists in
 * it: a vblank of the game's time after the send, ~3 ms of walking). A
 * transfer into RAM waits for the walks only if it writes a page walked
 * packets were in (the game keeps its packet buffers; CD sectors land
 * elsewhere), a VRAM read or a drain always. A short list outside the
 * tables (a packet the game rewrites at once) is walked at once, as before.
 * Over the in-game bench (vblanks 1000..4600 unpaced) the game's thread
 * takes 56.1 s instead of 58.6. */
#define LIST_END 0xFFFFFFFFu
#ifdef RT_RV /* (recomp_rt.h's; it clashes with psyz's headers) */
extern uint8_t g_ram[];
#else
extern uint8_t* const g_ram;
#endif

#define PAGE_WORDS (0x200000u / 4096u / 32u)
static void pages_publish(uint32_t* pages) {
    for (uint32_t k = 0; k < PAGE_WORDS; k++)
        if (pages[k]) {
            __atomic_fetch_or(&list_pages[k], pages[k], __ATOMIC_RELAXED);
            pages[k] = 0;
        }
}

static void list_job(void);
static void list_draw(Parser* p);
static void lbuf_room(uint32_t w, uint32_t n, uint32_t* pages) {
    /* the walker outruns the worker by a whole buffer: let it catch up
     * (the walker sleeps, it may share the worker's core; the worker wakes
     * it once it has made room) */
    if (w + n - __atomic_load_n(&lbuf_r, __ATOMIC_ACQUIRE) <= LBUF_WORDS) return;
    __atomic_store_n(&lbuf_w, w, __ATOMIC_RELEASE); /* what is there, for the worker */
    if (!async_on) {
        list_draw(&P[0]);
        return;
    }
    pages_publish(pages);
    const uint64_t t0 = plat_time_us();
    for (;;) {
        __atomic_store_n(&lbuf_wait, 1, __ATOMIC_SEQ_CST);
        if (w + n - __atomic_load_n(&lbuf_r, __ATOMIC_SEQ_CST) <= LBUF_WORDS) break;
        plat_gpu_kick();
        plat_gpu_idle();
    }
    __atomic_store_n(&lbuf_wait, 0, __ATOMIC_SEQ_CST);
    g_rt_prof.list_room += plat_time_us() - t0;
}

static void list_walk(uint32_t addr) {
    const uint8_t* ram = g_ram;
    uint32_t w = lbuf_w;
    uint32_t pages[PAGE_WORDS] = {0};
    for (int guard = 0; guard < 0x40000; guard++) {
        const uint32_t hdr = *(const uint32_t*)(ram + (addr & 0x1FFFFCu));
        const uint32_t n = hdr >> 24;
        /* (the pages a transfer into RAM must not write before the walk) */
        const uint32_t p0 = (addr & 0x1FFFFCu) >> 12, p1 = ((addr + 4 * n) & 0x1FFFFCu) >> 12;
        pages[p0 >> 5] |= 1u << (p0 & 31);
        pages[p1 >> 5] |= 1u << (p1 & 31);
        if (n) {
            lbuf_room(w, n + 1, pages);
            lbuf[w & LBUF_MASK] = n;
            for (uint32_t i = 1; i <= n; i++)
                lbuf[(w + i) & LBUF_MASK] = *(const uint32_t*)(ram + ((addr + 4 * i) & 0x1FFFFCu));
            w += n + 1; /* (published at the end, or when the walker has to wait: it
                         * outranks the worker, which cannot run meanwhile) */
        }
        if (hdr & 0x800000u) break; /* 0xFFFFFF: end of list */
        addr = hdr & 0x1FFFFCu;
    }
    lbuf_room(w, 1, pages);
    lbuf[w & LBUF_MASK] = LIST_END;
    pages_publish(pages);
    __atomic_store_n(&lbuf_w, w + 1, __ATOMIC_RELEASE);
}

/* on the walker: every list handed over so far */
static void list_job(void) {
    const uint64_t t0 = plat_time_us();
    uint32_t i;
    while ((i = __atomic_load_n(&list_done, __ATOMIC_RELAXED)) != __atomic_load_n(&list_req, __ATOMIC_ACQUIRE)) {
        list_walk(list_addr[i % LIST_JOBS]);
        g_rt_prof.lists++;
        __atomic_store_n(&list_done, i + 1, __ATOMIC_RELEASE);
        plat_gpu_kick();
    }
    g_rt_prof.list += plat_time_us() - t0;
}

/* the walks up to list number `target` are done */
static void list_wait(uint32_t target) {
    if ((int32_t)(__atomic_load_n(&list_done, __ATOMIC_ACQUIRE) - target) >= 0) return;
    const uint64_t t0 = plat_time_us();
    while ((int32_t)(__atomic_load_n(&list_done, __ATOMIC_ACQUIRE) - target) < 0) plat_list_wait();
    g_rt_prof.list_wait += plat_time_us() - t0;
    g_rt_prof.list_waits++;
}

void gpu_list_sync(void) {
    if (list_req != __atomic_load_n(&list_done, __ATOMIC_ACQUIRE)) list_wait(list_req);
}
void gpu_list_sync_ram(uint32_t addr, uint32_t bytes) {
    if (list_req == __atomic_load_n(&list_done, __ATOMIC_ACQUIRE) || !bytes) return;
    /* only into pages packets were walked from (a list sent but not yet
     * walked uses the pages its table's earlier lists did: the game keeps
     * its packet buffers) */
    const uint32_t p0 = (addr & 0x1FFFFCu) >> 12, p1 = ((addr + bytes - 1) & 0x1FFFFCu) >> 12;
    int hit = p1 < p0; /* (wrapping past the end: wait) */
    for (uint32_t p = p0; !hit && p <= p1; p++) hit = (__atomic_load_n(&list_pages[p >> 5], __ATOMIC_RELAXED) >> (p & 31)) & 1;
    if (!hit) return;
    g_rt_prof.list_ram_syncs++;
    const uint64_t t0 = plat_time_us();
    list_wait(list_req);
    g_rt_prof.list_wait_ram += plat_time_us() - t0;
}

static int rec_list; /* a list the walker would get is being recorded */
static void rec_put(uint32_t kind, uint32_t v);
void gpu_list_sent(void) {
    if (rec_list) rec_put(Q_LIST, 0);
    rec_list = 0;
}
int gpu_list_defer(uint32_t addr) {
    int in = 0;
    for (int i = 0; i < 4; i++)
        if (ot_hi[i] && addr >= ot_lo[i] && addr <= ot_hi[i]) in = 1;
    if (!in) return 0;
    if (rec_f) {
        rec_list = 1;
        rec_put(Q_LIST, 1);
        return 0;
    }
    if (!async_on && front_on) { /* (on this thread, both) */
        list_walk(addr);
        const uint64_t t0 = plat_time_us();
        list_draw(&P[0]);
        g_rt_prof.gpu += plat_time_us() - t0;
        return 1;
    }
    if (!list_walker || !lbuf || !async_on || !ring || nworkers != 1) return 0;
    const uint32_t q = list_req;
    if (q - __atomic_load_n(&list_done, __ATOMIC_ACQUIRE) >= LIST_JOBS) list_wait(q - LIST_JOBS + 1);
    list_addr[q % LIST_JOBS] = addr;
    __atomic_store_n(&list_req, q + 1, __ATOMIC_RELEASE);
    /* the marker first: a walk in place (no walker) can wait for the worker
     * to make room, and the worker needs the marker to get to the list */
    ring_push(Q_LIST, 0);
    if (!plat_list_async(list_job)) list_job();
    return 1;
}

void gpu_list_cleared(uint32_t lo, uint32_t hi) {
    /* the walks of the lists in this table, before the game rebuilds it
     * (and the packets the table chains: TPM rewrites those after this
     * clear, it keeps one set per table in game) */
    const uint32_t done = __atomic_load_n(&list_done, __ATOMIC_ACQUIRE);
    uint32_t need = done;
    for (uint32_t i = done; i != list_req; i++)
        if (list_addr[i % LIST_JOBS] >= lo && list_addr[i % LIST_JOBS] <= hi) need = i + 1;
    if (need != done) list_wait(need);
    /* remembered (the latest four) */
    for (int i = 0; i < 4; i++)
        if (ot_lo[i] == lo && ot_hi[i] == hi) return;
    memmove(ot_lo + 1, ot_lo, 3 * sizeof *ot_lo);
    memmove(ot_hi + 1, ot_hi, 3 * sizeof *ot_hi);
    ot_lo[0] = lo;
    ot_hi[0] = hi;
}

/* the worker's read position, published; a walker waiting for room woken */
static void lbuf_publish(uint32_t r) {
    __atomic_store_n(&lbuf_r, r, __ATOMIC_SEQ_CST);
    if (__atomic_exchange_n(&lbuf_wait, 0, __ATOMIC_SEQ_CST)) plat_list_async(list_job);
}

/* A list ends: so does what it began. No list of the game's ends inside a
 * command, but one that was written over before it was walked can, and a
 * polyline or a transfer from there would take everything that follows. */
static __attribute__((noinline)) void list_ends(Parser* p) {
    if (!(p->cmd_len || p->poly_line || p->xfer_in)) return;
    static int said;
    if (said++ < 8) RT_LOG("gpu: a list ends inside command %02X", (unsigned)(p->cmd[0] >> 24));
    p->cmd_len = p->poly_line = p->xfer_in = 0;
}

/* ---- front to back (rt_gpu_set_front_to_back) ----
 * A walked list's primitives are not drawn one by one but collected, where
 * they are in lbuf and the state they were sent with, and drawn together
 * from the nearest to the farthest (psyz's soft_front.inc.c): the same
 * picture, each pixel drawn once. A batch ends where something else than a
 * primitive touches VRAM or the draw area changes, and around a primitive
 * that reads the area it draws to. */
void rt_gpu_set_front_to_back(int on) {
    front_want = on;
    /* (its memory: before rt_boot; the worker sees it at the next list) */
    __atomic_store_n(&front_on, on && front_memory && nworkers != 2, __ATOMIC_RELAXED);
}
#define FRONT_MIN 16 /* fewer are drawn as they come */

/* the drawing state a primitive depends on: E1 and the texture window */
static void front_state(uint32_t s) {
    uint32_t e1 = s >> 20;
    Draw_SetTexpageMode((ParamDrawTexpageMode*)&e1);
    Draw_SetTextureWindowE2(s & 0xFFFFF);
}
/* the first n collected ones, or those of them in some bands (a bit each; ~0:
 * all, also below the last band there can be); the state is `now`'s then */
static void front_in_order(int n, uint32_t now, uint32_t bands) {
    uint32_t s = now;
    for (int i = 0; i < n; i++) {
        if (bands != ~0u && !(front_prim[i].bands & bands)) continue;
        if (front_prim[i].state != s) front_state(s = front_prim[i].state);
        const uint32_t at = front_prim[i].at;
        const int words = packet_len(lbuf[at & LBUF_MASK]);
        u_long pk[16];
        for (int k = 0; k < words; k++) pk[k] = lbuf[(at + k) & LBUF_MASK];
        Draw_PushPrim(pk, words);
    }
    front_state(now);
}

/* A list goes over a piece several times: its opaque primitives, then, one by one,
 * its blended ones. The picture's rows are 2 KB apart in VRAM, which leaves the
 * ESP32-P4's L2 cache (256 KB) room for some 130 of them, less what textures and
 * the game take. With 128 rows at first, the picture came from PSRAM two to three
 * times a frame; with 48 rows it is once and a bit, for 2 % more instructions. */
#ifndef FRONT_PIECE
#define FRONT_PIECE 3 /* bands the worker takes at a time, at most */
#endif

/* ---- the helper (rt_gpu_set_helper) ----
 * A task on the other core, below the game's thread, draws bands of a list
 * together with the worker. Bands lo .. hi - 1 of `hand` are nobody's yet: the
 * worker takes them from the top, half of what is left at a time (what lies
 * over a border is set up on both sides) but FRONT_PIECE at most, the helper
 * from the bottom, one by one. If the helper gets no time the worker takes them
 * all; if it is still in its last one when none is left, it is lifted over the
 * game until that is done. All else a list needs, the worker has made before.
 * Between lists the helper has nothing: there it can end, and start again. */
static uint32_t hand;    /* a list's number << 16 | hi << 8 | lo */
static uint32_t helped;  /* bands the helper has drawn of this list */
static uint32_t in_order; /* bands (a bit each) that did not fit an arena */
static int worker_waits; /* for the helper */
static FrontList job;    /* only changes when all of its bands are drawn */

__attribute__((weak)) void plat_gpu_helper_wake(void) {}
__attribute__((weak)) void plat_gpu_helper_wait(void) {}
__attribute__((weak)) void plat_gpu_boost_helper(int on) { (void)on; }

void rt_gpu_set_helper(int on) { helper_on = on ? &hand : NULL; }

static void job_bands(int lo, int hi, u32* arena, uint32_t words) {
    const int y1 = hi * FRONT_BAND < job.h ? hi * FRONT_BAND : job.h;
    if (!Draw_FrontRows(&job, lo * FRONT_BAND, y1, arena, words))
        __atomic_fetch_or(&in_order, (2u << (hi - 1)) - (1u << lo), __ATOMIC_RELAXED);
}
/* on the helper: one band, if there is one */
static int helper_band(int* first) {
    uint32_t w = __atomic_load_n(&hand, __ATOMIC_ACQUIRE);
    const int hi = (int)(w >> 8 & 0xFF);
    if ((int)(w & 0xFF) >= hi) return 0;
    /* (the list is the one this was: it cannot end now before the band has) */
    if (!__atomic_compare_exchange_n(&hand, &w, w - 0x100, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED)) return 1;
    if (*first) { /* (the worker's core: rt_gpu_set_async may come after this task) */
        *first = 0;
#ifndef ESP_PLATFORM
        psyz_host_core = lead_idx() ^ 1;
#endif
        if (soft_core() == lead_idx()) RT_LOG("gpu: the helper is on the worker's core");
    }
    job_bands(hi - 1, hi, front_arena + FRONT_ARENA, HELPER_ARENA);
    __atomic_fetch_add(&helped, 1, __ATOMIC_SEQ_CST);
    if (__atomic_load_n(&worker_waits, __ATOMIC_SEQ_CST)) plat_gpu_kick();
    return 1;
}
void rt_gpu_helper(volatile int* stop) {
    int first = 1;
    while (!*stop)
        if (!helper_band(&first)) plat_gpu_helper_wait();
}
/* `job`, all of it */
static void job_draw(void) {
    const int bands = (job.h + FRONT_BAND - 1) / FRONT_BAND;
    __atomic_store_n(&in_order, 0, __ATOMIC_RELAXED);
    if (!helper_on) {
        job_bands(0, bands, front_arena, FRONT_ARENA);
        return;
    }
    __atomic_store_n(&helped, 0, __ATOMIC_RELAXED);
    __atomic_store_n(&hand, job.number << 16 | (uint32_t)bands << 8, __ATOMIC_RELEASE);
    plat_gpu_helper_wake();
    uint32_t w = __atomic_load_n(&hand, __ATOMIC_RELAXED);
    for (;;) {
        const int lo = (int)(w & 0xFF), hi = (int)(w >> 8 & 0xFF), half = (hi - lo + 1) / 2;
        const int n = half < FRONT_PIECE ? half : FRONT_PIECE;
        if (lo >= hi) break;
        if (!__atomic_compare_exchange_n(&hand, &w, w + (uint32_t)n, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED)) continue;
        job_bands(lo, lo + n, front_arena, FRONT_ARENA);
        w = __atomic_load_n(&hand, __ATOMIC_RELAXED);
    }
    const uint32_t its = (uint32_t)bands - (w >> 8 & 0xFF); /* bands it took */
    if (__atomic_load_n(&helped, __ATOMIC_ACQUIRE) == its) return;
    plat_gpu_boost_helper(1);
    __atomic_store_n(&worker_waits, 1, __ATOMIC_SEQ_CST);
    while (__atomic_load_n(&helped, __ATOMIC_SEQ_CST) != its) plat_gpu_idle();
    __atomic_store_n(&worker_waits, 0, __ATOMIC_RELAXED);
    plat_gpu_boost_helper(0);
}
/* the collected primitives as `job`, drawn; 0: they are to be drawn in order */
static int front_draw(Parser* p, FrontList q, uint32_t now) {
    if (!Draw_FrontBegin(&q, front_arena)) return 0;
    job = q;
    job_draw();
    for (int b = 0, e; in_order >> b; b = e + 1) { /* (an arena was full: these rows in order) */
        for (e = b; in_order >> e & 1; e++) {}
        if (e == b) continue;
        Draw_SetBand(p->ay0 + b * FRONT_BAND, p->ay0 + e * FRONT_BAND - 1);
        if (q.fill) {
            const uint32_t c = p->fill_colour;
            Draw_ClearImage(&p->fill_rect, c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF);
        }
        front_in_order(q.n, now, (1u << e) - (1u << b));
    }
    apply_band(p);
    return 1;
}

/* the collected primitives as a list for Draw_FrontBegin, and the fill that waits */
static FrontList front_list(const Parser* p, int n) {
    FrontList q = {(const u32*)lbuf, LBUF_MASK, front_prim, n};
    const uint32_t c = p->fill_colour;
    q.fill = p->fill;
    q.colour = (u16)((c >> 3 & 0x1F) | (c >> 11 & 0x1F) << 5 | (c >> 19 & 0x1F) << 10);
    return q;
}
#ifdef RT_FRONT_CHECK
/* (development) each batch (of FRONT_MIN and more: fewer are drawn in order
 * anyway) drawn both ways: the first pixel that is another one, and the
 * primitives that drew it; and now and then how many there were. It takes 2 MB
 * more of plat_alloc's than rt_mem_bytes tells, so no save states with it. */
uint32_t g_rt_front_batches, g_rt_front_prims, g_rt_front_bad, g_rt_front_not, g_rt_front_helped;
static void front_check(Parser* p, int n, uint32_t now) {
    u16 *const was = check_was, *const want = check_want;
    const size_t size = VRAM_W * VRAM_H * 2;
    if (!was || !want) rt_fatal("FRONT: no memory for the check");
    const FrontList q = front_list(p, n);
    const int fill = p->fill;
    g_rt_front_prims += (uint32_t)n;
    if (++g_rt_front_batches % 100 == 0)
        printf("FRONT frame %u: %u batches, %u differ, %u could only be drawn in order, %u bands were the helper's\n",
               (unsigned)rt_frame_count(), (unsigned)g_rt_front_batches, (unsigned)g_rt_front_bad, (unsigned)g_rt_front_not,
               (unsigned)g_rt_front_helped);
    memcpy(was, g_rt_vram, size);
    fill_now(p);
    front_in_order(n, now, ~0u);
    memcpy(want, g_rt_vram, size);
    memcpy(g_rt_vram, was, size);
    if (front_draw(p, q, now)) {
        if (in_order) g_rt_front_not++;
        if (helper_on) g_rt_front_helped += helped;
    } else {
        g_rt_front_not++;
        p->fill = fill;
        fill_now(p);
        front_in_order(n, now, ~0u);
    }
    if (!memcmp(want, g_rt_vram, size)) return;
    int at = 0, bad = 0;
    for (int i = VRAM_W * VRAM_H - 1; i >= 0; i--)
        if (g_rt_vram[i] != want[i]) at = i, bad++;
    g_rt_front_bad++;
    printf("FRONT frame %u: %d pixels differ in %d primitives, at %d,%d: %04X, it should be %04X\n",
           (unsigned)rt_frame_count(), bad, n, at % VRAM_W, at / VRAM_W, g_rt_vram[at], want[at]);
    memcpy(g_rt_vram, was, size);
    for (int i = 0; i < n && g_rt_front_bad < 8; i++) {
        const FrontPrim keep = front_prim[0], one = front_prim[i];
        g_rt_vram[at] = 0x1234;
        front_prim[0] = one;
        front_in_order(1, now, ~0u);
        front_prim[0] = keep;
        if (g_rt_vram[at] == 0x1234) continue;
        printf("  %d state %08X:", i, (unsigned)one.state);
        for (int k = 0; k < packet_len(lbuf[one.at & LBUF_MASK]); k++) printf(" %08X", (unsigned)lbuf[(one.at + k) & LBUF_MASK]);
        printf(" -> %04X\n", g_rt_vram[at]);
    }
    memcpy(g_rt_vram, want, size);
}
#endif
static uint32_t front_lists; /* counts the batches */
static uint32_t front_sent;  /* ... and the lists the game sent, but for those after one in many batches */
/* draws what was collected, and the rasterizer's state is the parser's again */
static __attribute__((noinline)) void front_flush(Parser* p, int n) {
    const uint32_t now = p->e2 | (p->tpage & 0x1FF) << 20;
    front_state(now);
    if (!n) return;
    front_lists++;
    int drawn = 0;
    if (n >= FRONT_MIN) {
#ifdef RT_FRONT_CHECK
        front_check(p, n, now);
        drawn = 1;
#else
        drawn = front_draw(p, front_list(p, n), now);
        if (drawn) p->fill = 0;
#endif
    }
    if (!drawn) {
        fill_now(p);
        front_in_order(n, now, ~0u);
    }
    area_drawn(p);
}
/* whether a primitive may read what is drawn: a palette or a texture in the
 * draw area, or one that goes over VRAM's right side (it goes on at the left,
 * a row further down) */
static inline int clut_reads(const Parser* p, uint32_t tpage, uint32_t clut) {
    const int bpp = tpage >> 7 & 3, x = (int)(clut & 0x3F) * 16, y = (int)(clut >> 6), n = bpp ? 256 : 16;
    return bpp < 2 && (x + n > VRAM_W || (x <= p->ax1 && y >= p->ay0 && y <= p->ay1 && x + n > p->ax0));
}
static inline int page_reads(const Parser* p, uint32_t tpage) {
    const int bpp = tpage >> 7 & 3;
    return (int)(tpage & 15) + (bpp == 0 ? 1 : bpp == 1 ? 2 : 4) > 16 || samples_draw_area(p, tpage);
}
/* whether frameskip drops the primitives into this area (as exec_packet_) */
static int front_dropped(void) {
    if (!fs_max || fs_cur < 0 || !fs_buf[fs_cur].shown) return 0;
    if (fs_skipping) fs_buf[fs_cur].stale = fs_dropped = 1;
    else fs_drew = 1;
    return fs_skipping;
}
/* Whether a primitive with this texture page and palette can be collected.
 * other: it is not the page of the last one that could. */
static __attribute__((noinline)) int front_takes(const Parser* p, uint32_t tpage, uint32_t clut, uint32_t other) {
    if (clut_reads(p, tpage, clut & 0x7FFF)) return 0;
    return !other || (!page_reads(p, tpage) && Draw_FrontPage((int)tpage, front_lists, front_sent));
}
/* a word of a list that is not a primitive's, after the n that were collected;
 * how many of these there are then */
static __attribute__((noinline)) int front_word(Parser* p, uint32_t w, int n) {
    const uint32_t c = w >> 24;
    if (p->cmd_len || p->poly_line || p->xfer_in || (c != 0xE1 && c != 0x00)) { /* (E1 is kept with each primitive) */
        front_flush(p, n);
        n = 0;
    }
    gp0_exec(p, w);
    return n;
}
/* the last of n primitives cannot be collected: what is before it, then it, in
 * order */
static __attribute__((noinline)) void front_own(Parser* p, int n) {
    const FrontPrim own = front_prim[n - 1];
    front_flush(p, n - 1);
    front_prim[0] = own;
    front_flush(p, 1);
}
/* the texture page and palette of a textured polygon */
static inline uint32_t poly_look(const uint32_t* w, uint32_t c) {
    return ((c & 0x10 ? w[5] : w[4]) & 0x1FF0000) | w[2] >> 16;
}
/* At a Q_LIST, front to back: the primitives are collected (front_prim up to
 * `f`) with the state they were sent with, and everything else done after what
 * came before it is drawn. */
static void list_front(Parser* p) {
    static const uint8_t poly_words[8] = {4, 7, 5, 9, 6, 9, 8, 12}; /* by the command's bits 2..4 */
    static uint32_t whole[256];
    const uint32_t* const buf = lbuf;
    FrontPrim *const f0 = front_prim, *f = f0;
    uint32_t r = lbuf_r;
    uint32_t seen = ~0u; /* the last texture page and palette looked at: fine */
    uint32_t state = p->e2 | (p->tpage & 0x1FF) << 20;
    int inside = p->cmd_len || p->poly_line || p->xfer_in; /* in a longer command */
    for (;;) {
        const uint32_t end = __atomic_load_n(&lbuf_w, __ATOMIC_ACQUIRE);
        while (r != end) {
            /* packets up to the ring's end or the last there is */
            uint32_t at = r & LBUF_MASK;
            const uint32_t stop = end - r < LBUF_WORDS - at ? at + (end - r) : LBUF_WORDS, from = at;
            while (at < stop) {
                const uint32_t n = buf[at++];
                if (n == LIST_END) {
                    front_flush(p, (int)(f - f0));
                    list_ends(p);
                    lbuf_publish(r + (at - from));
                    return;
                }
                const uint32_t* w = buf + at;
                if (at + n > LBUF_WORDS) { /* (it goes on at the ring's start) */
                    for (uint32_t k = 0; k < n; k++) whole[k] = buf[(at + k) & LBUF_MASK];
                    w = whole;
                }
                at += n;
                const uint32_t* const we = w + n;
                const uint32_t only = *w >> 24;
                if (only - 0x20 < 0x20 && (only & 4) && n == poly_words[only >> 2 & 7] && f != f0 && !inside) {
                    /* a packet that is one textured polygon, as nearly all are: the same as below, in short */
                    f->at = at - n;
                    f->state = state;
                    f->bands = helper_on ? front_bands((const u32*)w) : ~0u;
                    f++;
                    const uint32_t look = poly_look(w, only), last = seen;
                    if (look != last) {
                        seen = look;
                        if (!front_takes(p, look >> 16, look & 0xFFFF, (look ^ last) >> 16)) {
                            front_own(p, (int)(f - f0));
                            f = f0;
                            seen = ~0u;
                        }
                    }
                    if (f != f0 + FRONT_PRIMS) continue;
                    front_flush(p, (int)FRONT_PRIMS);
                    f = f0;
                    seen = ~0u;
                    continue;
                }
                do {
                    const uint32_t c = *w >> 24;
                    uint32_t len = 0;
                    if (c == 0xE2 && !inside) {
                        p->e2 = *w++ & 0xFFFFF;
                        state = (state & ~0xFFFFFu) | p->e2;
                        continue;
                    }
                    if (c - 0x20 < 0x20) len = poly_words[c >> 2 & 7];
                    else if ((c - 0x40 < 0x20 && !(c & 0xC)) || c - 0x60 < 0x20) len = (uint32_t)packet_len(*w);
                    if (len - 1 >= (uint32_t)(we - w) || inside) { /* (none, or one in two packets) */
                        f = f0 + front_word(p, *w++, (int)(f - f0));
                        if (f == f0) seen = ~0u;
                        state = p->e2 | (p->tpage & 0x1FF) << 20;
                        inside = p->cmd_len || p->poly_line || p->xfer_in;
                        continue;
                    }
                    if (f == f0 && front_dropped()) { /* (it is the same for all of a batch) */
                        w += len;
                        continue;
                    }
                    f->at = at - (uint32_t)(we - w);
                    f->state = state;
                    f->bands = helper_on ? front_bands((const u32*)w) : ~0u;
                    f++;
                    if ((c & 4) && c - 0x40 >= 0x20) {
                        const uint32_t look = c < 0x60 ? poly_look(w, c) : (p->tpage << 16 & 0x1FF0000) | w[2] >> 16;
                        if (look != seen) {
                            const uint32_t last = seen;
                            seen = look;
                            if (!front_takes(p, look >> 16, look & 0xFFFF, (look ^ last) >> 16)) {
                                front_own(p, (int)(f - f0));
                                f = f0;
                                seen = ~0u;
                            }
                        }
                    }
                    if (f == f0 + FRONT_PRIMS) {
                        front_flush(p, (int)FRONT_PRIMS);
                        f = f0;
                        seen = ~0u; /* (the next list needs the page, too) */
                    }
                    w += len;
                } while (w < we);
            }
            r += at - from;
        }
        if (f == f0 || __atomic_load_n(&lbuf_wait, __ATOMIC_SEQ_CST) || !async_on) {
            front_flush(p, (int)(f - f0)); /* (a list longer than lbuf, in pieces) */
            f = f0;
            seen = ~0u;
            lbuf_publish(r);
        }
        if (!async_on) return;
        plat_gpu_idle();
    }
}

/* on the worker, at a Q_LIST: the next walked list from lbuf */
static void list_draw(Parser* p) {
    const int front = __atomic_load_n(&front_on, __ATOMIC_RELAXED) && rt_frame_count() != trace_frame;
    if (front != front_now) {
        fill_now(p); /* (it waits only for a list that is drawn front to back) */
        Draw_FrontForget(); /* (off: what is written is not followed; on: what was) */
    }
    front_now = front;
    /* (a list that reads what it draws, a wipe at a level's start, comes in
     * hundreds of batches, and takes long enough: nothing that can wait then) */
    static uint32_t before;
    if (front_lists - before <= 8) front_sent++;
    before = front_lists;
    if (front) {
        list_front(p);
        return;
    }
    uint32_t r = lbuf_r;
    for (;;) {
        const uint32_t end = __atomic_load_n(&lbuf_w, __ATOMIC_ACQUIRE);
        if (r == end) { /* the walker is behind (it seldom is: it outranks this) */
            __atomic_store_n(&lbuf_r, r, __ATOMIC_RELEASE);
            if (!async_on) return;
            plat_gpu_idle();
            continue;
        }
        while (r != end) {
            const uint32_t n = lbuf[r & LBUF_MASK];
            if (n == LIST_END) {
                list_ends(p);
                lbuf_publish(r + 1);
                return;
            }
            for (uint32_t k = 1; k <= n; k++) gp0_exec(p, lbuf[(r + k) & LBUF_MASK]);
            r += n + 1;
        }
        lbuf_publish(r);
    }
}

/* idx: 1 for the lead worker (with two: the top band), 0 for the second.
 * On the board each runs on the core of the same number. */
void rt_gpu_worker_n(volatile int* stop, int idx) {
#ifndef ESP_PLATFORM
    psyz_host_core = idx;
#endif
    if (soft_core() != idx) RT_LOG("gpu: worker %d is on core %d", idx, soft_core());
    Parser* p = &P[idx];
    uint64_t busy_since = 0;
    timing_packets = 0;
    apply_band(p);
    ring_r_local[idx] = ring_r[idx];
    while (!*stop) {
        uint32_t r = ring_r_local[idx];
        if (r == ring_load(&ring_w)) {
            if (ring_r[idx] != r) __atomic_store_n(&ring_r[idx], r, __ATOMIC_RELEASE);
            if (busy_since) {
                uint64_t d = plat_time_us() - busy_since;
                busy_us[idx] += d;
                if (idx == 1) g_rt_prof.gpu += d;
                busy_since = 0;
            }
            if (prod_wait) plat_gpu_wake_producer();
            plat_gpu_idle();
            continue;
        }
        if (!busy_since) busy_since = plat_time_us();
        /* everything queued so far, without an acquire load per entry (a
         * fence on this core); the read position is published every 32
         * entries and at the end (a release store is a fence too) */
        const uint32_t end = ring_load(&ring_w);
        uint32_t since = 0, pubs = 0;
        while (r != end) {
            const uint32_t kind = ring[r & RING_MASK];
            if ((kind & 0xFF) == Q_GP0N) {
                const uint32_t n = kind >> 8;
                for (uint32_t k = 1; k <= n; k++) gp0_exec(p, ring[(r + k) & RING_MASK]);
                r += n + 1;
                since += n;
            } else {
                const uint32_t v = ring[(r + 1) & RING_MASK];
                r += 2;
                since++;
                if (kind == Q_GP0) {
                    gp0_exec(p, v);
                } else if (kind == Q_GP1) {
                    gp1_exec(p, v);
                } else if (kind == Q_LIST) {
                    list_draw(p);
                } else {
                    if (busy_since) { /* the rendezvous is not work */
                        uint64_t d = plat_time_us() - busy_since;
                        busy_us[idx] += d;
                        if (idx == 1) g_rt_prof.gpu += d;
                    }
                    vblank_marker(kind, v);
                    busy_since = plat_time_us();
                    __atomic_store_n(&ring_r[idx], r, __ATOMIC_RELEASE);
                }
            }
            if (since >= 32) { /* about every 32 words, and a wake every 1024 */
                since = 0;
                __atomic_store_n(&ring_r[idx], r, __ATOMIC_RELEASE);
                if (prod_wait && (++pubs & 31) == 0) plat_gpu_wake_producer();
            }
        }
        ring_r_local[idx] = r;
        __atomic_store_n(&ring_r[idx], r, __ATOMIC_RELEASE);
        if (prod_wait) plat_gpu_wake_producer();
    }
}
void rt_gpu_worker(volatile int* stop) { rt_gpu_worker_n(stop, 1); }

/* ---- recording the command stream (rt_gpu_record) and replaying it
 * (rt_gpu_bench): the same frames through the rasterizer on any machine ----
 * File: "TPMG" u32 version, then VRAM (1 MB), then [kind, value] pairs; a
 * list out of the game's ordering tables has a Q_LIST 1 before and a Q_LIST 0
 * after it.
 * (rec_f: with the list state above) */
static uint32_t rec_from, rec_to;
static int rec_started;
static void rec_put(uint32_t kind, uint32_t v) {
    if (!rec_f) return;
    uint32_t f = rt_frame_count();
    if (f < rec_from) return;
    if (f >= rec_to) {
        fclose(rec_f);
        rec_f = NULL;
        RT_LOG("gpu: recording done");
        return;
    }
    if (!rec_started) {
        rec_started = 1;
        gpu_drain();
        const uint32_t hdr[2] = {0x47504D54u, 1};
        fwrite(hdr, 4, 2, rec_f);
        fwrite(g_rt_vram, 2, VRAM_W * VRAM_H, rec_f);
    }
    const uint32_t e[2] = {kind, v};
    fwrite(e, 4, 2, rec_f);
}
void rt_gpu_record(const char* path, uint32_t from, uint32_t frames) {
    rec_f = fopen(path, "wb");
    rec_started = 0;
    rec_from = from;
    rec_to = from + frames;
}

/* Replays a recording `reps` times on the calling thread (drawing state of
 * its core) and returns the microseconds per vblank of it; the VRAM it
 * leaves is the recording's last frame. */
/* 5: everything, through the per-row span dispatch (the old path) */
void rt_gpu_bench_mode(int skip) {
    /* 20: lists front to back */
    rt_gpu_set_front_to_back(skip == 20);
    if (skip == 20) skip = 0;
    /* 6: everything, row loops but no pre-modulated palettes; 7: the per-row
     * dispatch with texels from internal RAM (timing only) */
    psyz_tex_rows = skip == 5 || skip == 7 ? 0 : skip == 6 ? 2 : 1;
    psyz_bench_skip = skip == 7 ? 7 : skip >= 5 ? 0 : skip;
#ifdef ESP_PLATFORM
    if (skip == 7 && !psyz_bench_page)
        psyz_bench_page = (u16*)heap_caps_calloc(1, 4 * 2048, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (skip != 7 && psyz_bench_page) {
        heap_caps_free(psyz_bench_page);
        psyz_bench_page = NULL;
    }
#endif
}
/* a recorded list as the walker leaves it in lbuf, a command a packet: how
 * many entries of the recording it was */
static uint32_t bench_list(const uint32_t* e, uint32_t n) {
    uint32_t w = lbuf_w, i = 0;
    while (i < n && e[2 * i] != Q_LIST) {
        const uint32_t c = e[2 * i + 1] >> 24;
        uint32_t len = (uint32_t)packet_len(e[2 * i + 1]);
        if (c >= 0xA0 && c < 0xE0) len = n; /* (transfers, polylines: in one) */
        if (c >= 0x40 && c < 0x60 && (c & 8)) len = n;
        if (len > n - i) len = n - i;
        uint32_t k = 0;
        while (k < len && k < 255 && e[2 * (i + k)] == Q_GP0) k++, lbuf[(w + k) & LBUF_MASK] = e[2 * (i + k) - 1];
        if (k) lbuf[w & LBUF_MASK] = k, w += k + 1;
        i += k ? k : 1;
    }
    lbuf[w & LBUF_MASK] = LIST_END;
    lbuf_w = w + 1;
    return i;
}
/* VRAM as it was when the recording began; the textures made from it that are
 * still right stay */
static void bench_vram(const uint16_t* was) {
    for (int i = 0; i < 256; i++) {
        const int x = (i & 15) * 64, y = (i >> 4) * 32;
        int same = 1;
        for (int k = y; k < y + 32; k++) {
            uint16_t* const row = g_rt_vram + k * VRAM_W + x;
            if (memcmp(row, was + k * VRAM_W + x, 128)) memcpy(row, was + k * VRAM_W + x, 128), same = 0;
        }
        if (!same) Draw_FrontWritten(x, y, 64, 32);
    }
}
__attribute__((weak)) void plat_gpu_bench_part(int on) { (void)on; }
uint32_t rt_gpu_bench(const uint32_t* rec, uint32_t words, int reps) {
    if (words < 2 + VRAM_W * VRAM_H / 2 || rec[0] != 0x47504D54u) return 0;
    if (!gpu_alloc()) return 0;
    gpu_reset();
    gpu_alloc_front();
    const uint32_t* e = rec + 2 + VRAM_W * VRAM_H / 2;
    const uint32_t n = (words - (uint32_t)(e - rec)) / 2;
    uint32_t vblanks = 0;
    const int saved = timing_packets;
    timing_packets = 0;
    uint64_t total = 0;
    for (int k = front_on ? -3 : 0; k < reps; k++) { /* (below 0: not timed, for the textures; the game has them) */
        if (k == 0) total = 0;
        bench_vram((const uint16_t*)(rec + 2));
        Draw_Reset();
        Parser* p = &P[soft_core()];
        memset(p, 0, sizeof *p);
        p->ax1 = VRAM_W - 1;
        p->ay1 = VRAM_H - 1;
        if (k >= 0) plat_gpu_bench_part(1);
        const uint64_t t0 = plat_time_us();
        for (uint32_t i = 0; i < n; i++) {
            if (e[2 * i] == Q_LIST && e[2 * i + 1] && front_on && !async_on) {
                const uint64_t t1 = plat_time_us();
                if (k >= 0) plat_gpu_bench_part(0);
                i += bench_list(e + 2 * i + 2, n - i - 1);
                if (k >= 0) plat_gpu_bench_part(1);
                total -= plat_time_us() - t1;
                list_draw(p);
            } else if (e[2 * i] == Q_GP0) gp0_exec(p, e[2 * i + 1]);
            else if (e[2 * i] == Q_GP1) gp1_exec(p, e[2 * i + 1]);
            else if (e[2 * i] == Q_VBLANK) {
                fill_now(p);
                vblanks += k == 0;
            }
        }
        total += plat_time_us() - t0;
        if (k >= 0) plat_gpu_bench_part(0);
    }
    timing_packets = saved;
    return vblanks ? (uint32_t)(total / (uint64_t)reps / vblanks) : 0;
}

/* n words of one DMA packet: with the queue, reserved and published at once
 * (one release, one wake check) instead of word by word */
void gpu_gp0_words(const uint32_t* w, uint32_t n) {
    if (!async_on || !ring || rec_f || n > 256) {
        for (uint32_t i = 0; i < n; i++) gpu_gp0(w[i]);
        return;
    }
    const uint32_t wp = ring_w;
    ring_room(wp, n + 1);
    ring[wp & RING_MASK] = Q_GP0N | n << 8;
    const uint32_t at = (wp + 1) & RING_MASK, first = RING_WORDS - at < n ? RING_WORDS - at : n;
    memcpy(ring + at, w, first * 4);
    memcpy(ring, w + first, (n - first) * 4);
    ring_publish(wp, n + 1);
}

void gpu_gp0(uint32_t w) {
    rec_put(Q_GP0, w);
    if (async_on && ring) ring_push(Q_GP0, w);
    else gp0_exec(&P[0], w);
}

void gpu_gp1(uint32_t w) {
    gp1_display(w);
    uint32_t c = (w >> 24) & 0x3F;
    if (c == 0x00 || c == 0x01 || c >= 0x10) {
        rec_put(Q_GP1, w);
        if (async_on && ring) ring_push(Q_GP1, w);
        else gp1_exec(&P[0], w);
    }
}

/* at every vblank, after plat_vblank: present */
void gpu_present(void) {
    RtDisplay d;
    rt_gpu_display(&d);
    rec_put(Q_VBLANK, 0);
    if (async_on && ring) {
        uint32_t v = (uint32_t)(d.x & 0x3FF) | ((uint32_t)(d.y & 0x1FF) << 10) |
                     ((uint32_t)(d.w & 0x3FF) << 19) | ((uint32_t)(d.h == 480) << 29) |
                     ((uint32_t)(d.rgb24 & 1) << 30) | ((uint32_t)(d.enabled & 1) << 31);
        /* (counted first: a worker with nothing to do takes the marker at once, and one that is not counted yet would look
         * like a game four thousand million vblanks further on: the next frame was dropped) */
        __atomic_store_n(&vbl_queued, vbl_queued + 1, __ATOMIC_RELEASE);
        ring_push(Q_VBLANK | ((uint32_t)d.top << 8) | ((uint32_t)d.lines << 20), v);
        plat_gpu_kick();
    } else {
        fill_now(&P[0]);
        d.stale = 0;
        plat_display_ready(&d);
    }
}

uint32_t gpu_read(void) {
    gpu_drain();
    Parser* p = &P[lead_idx()];
    if (p->xfer_out) {
        const uint32_t a = xfer_next(p), v = a | xfer_next(p) << 16;
        if (++p->xfer_pos >= p->xfer_words) p->xfer_out = 0;
        return v;
    }
    return p->gpuread_latch;
}

uint32_t gpu_stat(void) {
    static uint32_t toggle;
    const Parser* p = &P[lead_idx()];
    const int xfer_out = p->xfer_out;
    uint32_t s = p->stat_draw & 0x7FF;
    s |= (p->stat_draw & 0x1800);
    s |= 1u << 13;
    s |= (uint32_t)(disp_mode & 0x40) << 10; /* bit 16 */
    s |= (uint32_t)(disp_mode & 0x3F) << 17; /* bits 17-22 */
    s |= (uint32_t)disp_off << 23;
    s |= 1u << 26;                          /* ready for commands */
    s |= (uint32_t)(xfer_out ? 1 : 0) << 27; /* ready to send VRAM */
    s |= 1u << 28;                          /* ready for DMA blocks */
    s |= dma_dir << 29;
    switch (dma_dir) {
    case 1: s |= 1u << 25; break;
    case 2: s |= 1u << 25; break;
    case 3: s |= (uint32_t)(xfer_out ? 1 : 0) << 25; break;
    }
    /* bit 31: the field being scanned; flips every read so that loops
     * waiting for a change never stall */
    toggle ^= 1;
    s |= (field ^ toggle) << 31;
    return s;
}
