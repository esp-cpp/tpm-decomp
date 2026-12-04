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
#ifdef ESP_PLATFORM
#define SOFT_CLUT_CACHE /* per core there; the desktop's would be shared */
/* in PSRAM: cached PSRAM measured faster for the cores than internal RAM */
#define SOFT_CLUT_CACHE_CAPS (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
#else
#ifdef RT_HOST_CLUT_CACHE
#define SOFT_CLUT_CACHE /* (testing the board's path; one worker) */
#endif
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
 * The GP0 stream is parsed where it is executed: on the CPU's thread, or on
 * the GPU worker (rt_gpu_set_async). Its state lives in a Parser, indexed
 * like the rasterizer's own per-core state (soft_core()). */
static void gpu_drain(void);
#define RING_WORDS (1u << 16)
static uint32_t* ring;          /* the async queue: entries of words (below) */
static uint32_t ring_w, ring_r; /* words; producer / worker (published) */
static uint32_t ring_r_local;   /* the worker's own position */
static int async_on;            /* 0: drawing on the CPU's thread; 1: a worker */
static volatile int prod_wait;  /* the CPU's thread waits for ring space */
uint64_t g_rt_gpu_prod_wait_us; /* ... and its time doing so (benchmarks) */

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
    uint32_t gpuread_latch;
    uint32_t stat_draw; /* GPUSTAT bits 0-10 from E1 + mask bits */
    uint32_t e2, e3, e4, e5;
    int ax0, ay0, ax1, ay1; /* the draw area */
    uint32_t tpage;         /* E1 */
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

/* the parser the CPU's thread reads back (GPUSTAT, GPUREAD): the worker's
 * when there is one */
static inline int lead_idx(void) { return async_on ? 1 : 0; }

/* ---- a helper: the worker's segments, drawn in bands by two cores ----
 * With rt_gpu_set_async(2) the worker (on core 1) still parses the whole
 * stream, but collects what it would draw -- primitives, fills and the
 * drawing state between them -- into a segment, which both cores then draw:
 * the rows of VRAM are cut into bands, and the worker and the helper (on
 * core 0) each take the next band nobody has drawn yet and run the whole
 * segment clipped to it. A band's rows see its primitives in stream order,
 * so the pixels are those of one worker. The helper runs below the game, in
 * the time core 0 would idle waiting for the drawing; the worker never waits
 * for it except for a band it is in the middle of (then it lifts the
 * helper above the game until that band is done).
 *
 * A segment ends before anything the bands could disagree on: VRAM
 * transfers and moves (the worker runs those alone, between segments), the
 * vblank (the display reads VRAM), the worker running out of queued words,
 * a full buffer, and an entry that reads VRAM some earlier entry wrote (a
 * texture or CLUT drawn this segment: the writer's band may be another
 * core's, still in flight) or writes VRAM an earlier entry read. An entry
 * that reads and writes rows of one band only orders against nothing: that
 * band's core draws it after the band's earlier entries, as one worker
 * would. A primitive that samples rows it draws itself (across bands) is
 * drawn whole by the worker, alone. Entries hold the bands their rows
 * touch; one outside the draw area is dropped.
 * The ring's read position is published only between segments, so a drained
 * queue still means everything in it is drawn. */
#define SEG_WORDS (1u << 15)      /* 128 KB */
#define SEG_SOLO 8                /* fewer primitives: the worker alone */
static int helper_on;             /* rt_gpu_set_async(2) */
static int band_shift = 5;        /* 16 bands of 32 rows, a mask bit each (16-row bands
                                   * measured as fast on the board, with ten times the
                                   * worker's waits for the helper) */
typedef struct {
    int x0, y0, x1, y1; /* inclusive; empty when x0 > x1 */
} Box;
typedef struct {
    uint32_t e1, e2, e5, e6;
    int ax0, ay0, ax1, ay1;
} SegState;
static uint32_t* seg;       /* entries: n, band mask, n GP0 words */
static uint32_t seg_n;      /* words used */
static uint32_t seg_prims;  /* primitives and fills in it */
static uint32_t seg_mask;   /* the bands its entries touch */
static SegState seg_s0;     /* the drawing state it starts from */
/* VRAM the segment writes / reads (textures, CLUTs), as a few boxes: one
 * box around everything would join the textures to the frame buffer */
#define SEG_BOXES 8
typedef struct {
    int n;
    Box b[SEG_BOXES];
} BoxList;
static BoxList seg_wr, seg_rd;
/* the hand-out: (generation << 16) | (bands left: [lo, hi) of seg_list).
 * The worker takes from the front, the helper from the back. */
static volatile uint32_t seg_claim, seg_done;
static uint32_t seg_gen;
static uint8_t seg_list[32];
static int seg_nb;
uint32_t g_rt_gpu_split, g_rt_gpu_barriers; /* helper's bands (%), segments */
uint64_t g_rt_gpu_wait_us[2];               /* [1]: the worker waiting for the helper */
uint32_t g_rt_gpu_bands[2];                 /* bands drawn: [0] helper, [1] worker */
uint32_t g_rt_gpu_hazards;                  /* segments ended by a VRAM dependency */
static void ds_reset(void);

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
    ds_reset();
    memset(P, 0, sizeof P);
    for (int i = 0; i < 2; i++) {
        P[i].ax1 = VRAM_W - 1;
        P[i].ay1 = VRAM_H - 1;
    }
    disp_off = 1;
    seg_n = seg_prims = seg_mask = 0;
    if (!xfer_buf) xfer_buf = (uint16_t*)plat_alloc(VRAM_W * VRAM_H * 2 + 4);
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
    if (helper_on && !seg) seg = (uint32_t*)plat_alloc(SEG_WORDS * sizeof(uint32_t));
    if (!seg) helper_on = 0; /* (then the worker draws alone) */
    ring_w = ring_r = 0;
    seg_n = seg_prims = seg_mask = 0;
    vbl_queued = vbl_done = 0;
    fs_skipping = fs_run = fs_dropped = fs_drew = 0;
    fs_reset();
    return g_rt_vram != NULL;
}

/* what gpu_alloc and gpu_reset take from plat_alloc: (bytes, count) */
uint32_t gpu_mem_bytes(int* count) {
    uint32_t n = VRAM_W * VRAM_H * 2;              /* VRAM */
    n += VRAM_W * VRAM_H * 2 + 4;                  /* transfers */
    n += RING_WORDS * sizeof(uint32_t);            /* the async queue (if any) */
    n += SEG_WORDS * sizeof(uint32_t);             /* the helper's segments (if any) */
    *count += 4;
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
    void** clut = Draw_ClutCacheSlot();
    for (int i = 0; i < 2 && n < max; i++) out[n++] = &clut[i];
    int mips = 0;
    void** mip = Draw_MipSlot(&mips);
    for (int i = 0; i < mips && n < max; i++) out[n++] = &mip[i];
    if (n < max) out[n++] = Draw_MipGenSlot();
    if (n < max) out[n++] = Draw_TiledSlot();
#else
    (void)out;
    (void)max;
#endif
    return n;
}
void rt_snap_restored(void) {
#ifdef ESP_PLATFORM
    Draw_FlushCaches();
#endif
}
static inline uint32_t ring_tail(void);
/* the GPU queue holds nothing (the workers drained it) */
int rt_gpu_queue_empty(void) { return !async_on || !ring || (ring_tail() == ring_w && !seg_n); }
/* plat_alloc'd ranges a state need not hold right now: the queue once it is
 * empty, and the transfer buffer past the transfer in progress (if any) */
int rt_snap_dead(void** ptr, uint32_t* size, int max) {
    int n = 0;
    if (ring && rt_gpu_queue_empty() && n < max) {
        ptr[n] = ring;
        size[n++] = RING_WORDS * sizeof(uint32_t);
    }
    if (seg && !seg_n && n < max) {
        ptr[n] = seg;
        size[n++] = SEG_WORDS * sizeof(uint32_t);
    }
    uint32_t live = 0;
    for (int i = 0; i < 2; i++)
        if (P[i].xfer_in || P[i].xfer_out) {
            const uint32_t b = P[i].xfer_words * 4;
            if (b > live) live = b;
        }
    const uint32_t all = VRAM_W * VRAM_H * 2 + 4;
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
    plat_free(seg);
    seg = NULL;
#ifdef SOFT_TILED_TEX
    {
        void** ts = Draw_TiledSlot(); /* (plat_alloc's, not the caches' own) */
        plat_free(*ts);
        *ts = NULL;
    }
#endif
#ifdef ESP_PLATFORM
    Draw_FreeCaches();
#endif
    plat_free(xfer_buf);
    plat_free(g_rt_vram);
    xfer_buf = NULL;
    g_rt_vram = NULL;
    vram = NULL;
}

void gpu_vblank(void) { field ^= 1; }

static int s11v(uint32_t v) { return (int)(((v & 0x7FF) ^ 0x400) - 0x400); }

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

/* ---- drawing commands: drawn now, or collected for the bands ---- */

/* one GP0 drawing command (a primitive, a fill, E1-E6) into the rasterizer:
 * the worker drawing alone, and every band's replay of a segment */
static void draw_cmd(const uint32_t* cmd, int len) {
    const uint32_t c = cmd[0] >> 24, w = cmd[0];
    if (c >= 0x20 && c < 0x80) {
        u_long pk[16];
        for (int i = 0; i < len; i++) pk[i] = cmd[i];
        Draw_PushPrim(pk, len);
        return;
    }
    if (c == 0x02) { /* fill: ignores draw area, offset and mask; band-clipped */
        RECT r;
        r.x = (short)(cmd[1] & 0x3F0);
        r.y = (short)((cmd[1] >> 16) & 0x1FF);
        r.w = (short)(((cmd[2] & 0x3FF) + 15) & ~15);
        r.h = (short)((cmd[2] >> 16) & 0x1FF);
        Draw_ClearImage(&r, w & 0xFF, (w >> 8) & 0xFF, (w >> 16) & 0xFF);
        return;
    }
    switch (c) {
    case 0xE1: {
        uint32_t t = w;
        Draw_SetTexpageMode((ParamDrawTexpageMode*)&t);
        break;
    }
    case 0xE2: Draw_SetTextureWindowE2(w & 0xFFFFF); break;
    case 0xE3: Draw_SetAreaStart(w & 0x3FF, (w >> 10) & 0x1FF); break;
    case 0xE4: Draw_SetAreaEnd(w & 0x3FF, (w >> 10) & 0x1FF); break;
    case 0xE5: Draw_SetOffset(s11v(w), s11v(w >> 11)); break;
    case 0xE6: Draw_SetMask(w & 1, (w >> 1) & 1); break;
    default: break;
    }
}

/* The drawing state the commands collected so far leave the rasterizer in
 * (what E1-E6 set; a GP1 reset does not touch the rasterizer's), so a
 * segment's bands all start from the state the stream had there. */
static SegState ds;
static void ds_reset(void) {
    memset(&ds, 0, sizeof ds);
    ds.ax1 = VRAM_W - 1; /* Draw_Reset's area */
    ds.ay1 = VRAM_H - 1;
}
static void ds_apply(const SegState* s) {
    uint32_t t = s->e1;
    Draw_SetTexpageMode((ParamDrawTexpageMode*)&t);
    Draw_SetTextureWindowE2(s->e2);
    Draw_SetAreaStart(s->ax0, s->ay0);
    Draw_SetAreaEnd(s->ax1, s->ay1);
    Draw_SetOffset(s11v(s->e5), s11v(s->e5 >> 11));
    Draw_SetMask(s->e6 & 1, (s->e6 >> 1) & 1);
}
static void ds_update(uint32_t w) {
    switch (w >> 24) {
    case 0xE1: ds.e1 = w; break;
    case 0xE2: ds.e2 = w & 0xFFFFF; break;
    case 0xE3: ds.ax0 = (int)(w & 0x3FF); ds.ay0 = (int)((w >> 10) & 0x1FF); break;
    case 0xE4: ds.ax1 = (int)(w & 0x3FF); ds.ay1 = (int)((w >> 10) & 0x1FF); break;
    case 0xE5: ds.e5 = w & 0x3FFFFF; break;
    case 0xE6: ds.e6 = w & 3; break;
    default: break;
    }
}

static inline void box_set(Box* b, int x0, int y0, int x1, int y1) {
    b->x0 = x0;
    b->y0 = y0;
    b->x1 = x1;
    b->y1 = y1;
}
static inline void box_clear(Box* b) { box_set(b, 1, 1, 0, 0); }
static inline int box_empty(const Box* b) { return b->x0 > b->x1; }
static inline void box_add(Box* b, const Box* a) {
    if (box_empty(a)) return;
    if (box_empty(b)) {
        *b = *a;
        return;
    }
    if (a->x0 < b->x0) b->x0 = a->x0;
    if (a->y0 < b->y0) b->y0 = a->y0;
    if (a->x1 > b->x1) b->x1 = a->x1;
    if (a->y1 > b->y1) b->y1 = a->y1;
}
static inline int box_hit(const Box* a, const Box* b) {
    return !box_empty(a) && !box_empty(b) && a->x0 <= b->x1 && b->x0 <= a->x1 && a->y0 <= b->y1 &&
           b->y0 <= a->y1;
}
static inline int boxes_hit(const Box* a, const BoxList* l) {
    for (int i = 0; i < l->n; i++)
        if (box_hit(a, &l->b[i])) return 1;
    return 0;
}
static inline int box_area(const Box* b) { return (b->x1 - b->x0 + 1) * (b->y1 - b->y0 + 1); }
/* into a box it touches, else a new one, else the one it grows least */
static void boxes_add(BoxList* l, const Box* a) {
    if (box_empty(a)) return;
    int best = -1, best_cost = 0;
    for (int i = 0; i < l->n; i++) {
        const Box* b = &l->b[i];
        if (a->x0 <= b->x1 + 1 && b->x0 <= a->x1 + 1 && a->y0 <= b->y1 + 1 && b->y0 <= a->y1 + 1) {
            box_add(&l->b[i], a);
            return;
        }
        Box u = *b;
        box_add(&u, a);
        const int cost = box_area(&u) - box_area(b);
        if (best < 0 || cost < best_cost) best = i, best_cost = cost;
    }
    if (l->n < SEG_BOXES) {
        l->b[l->n++] = *a;
        return;
    }
    box_add(&l->b[best], a);
}

/* The VRAM a textured primitive reads, from the range of its UVs (a texel
 * of slack for the interpolation's rounding; the whole page when a wrap or
 * a texture window makes the range unclear): its texels and its CLUT. */
static void tex_reads(uint32_t tpage, uint32_t clut, int u0, int u1, int v0, int v1, Box* tx, Box* cl) {
    const int px = (int)(tpage & 0xF) * 64, py = (int)((tpage >> 4) & 1) * 256;
    const int bpp = (int)((tpage >> 7) & 3);
    const int sh = bpp == 0 ? 2 : bpp == 1 ? 1 : 0;
    u0--, u1++, v0--, v1++;
    if (u0 < 0 || u1 > 255 || (ds.e2 & 0x1F)) u0 = 0, u1 = 255;
    if (v0 < 0 || v1 > 255 || ((ds.e2 >> 5) & 0x1F)) v0 = 0, v1 = 255;
    box_set(tx, px + (u0 >> sh), py + v0, px + (u1 >> sh), py + v1);
    if (tx->x1 >= VRAM_W) /* past the row's end: the next row's start */
        box_set(tx, 0, tx->y0, VRAM_W - 1, tx->y1 + 1 < VRAM_H ? tx->y1 + 1 : VRAM_H - 1);
    box_clear(cl);
    if (bpp < 2) {
        const int cx = (int)(clut & 0x3F) * 16, cy = (int)((clut >> 6) & 0x1FF);
        const int n = bpp == 0 ? 16 : 256;
        if (cx + n <= VRAM_W) box_set(cl, cx, cy, cx + n - 1, cy);
        else box_set(cl, 0, cy, VRAM_W - 1, cy + 1 < VRAM_H ? cy + 1 : VRAM_H - 1);
    }
}

/* What a drawing command writes (a primitive: clipped to the draw area; a
 * fill ignores it) and, textured, reads. 0: it draws nothing. Mirrors the
 * rasterizer's arithmetic (coordinates, offset, sizes); a primitive the
 * rasterizer refuses (too large) only costs its bands a look. */
static int cmd_extent(const uint32_t* cmd, int len, Box* wr, Box* tx, Box* cl) {
    const uint32_t c = cmd[0] >> 24;
    box_clear(tx);
    box_clear(cl);
    if (c == 0x02) {
        const int x = (int)(cmd[1] & 0x3F0), y = (int)((cmd[1] >> 16) & 0x1FF);
        const int w = (int)(((cmd[2] & 0x3FF) + 15) & ~15u), h = (int)((cmd[2] >> 16) & 0x1FF);
        if (!w || !h) return 0;
        box_set(wr, x, y, x + w - 1, y + h - 1);
        if (wr->x1 >= VRAM_W) wr->x0 = 0, wr->x1 = VRAM_W - 1; /* (it wraps) */
        if (wr->y1 >= VRAM_H) wr->y0 = 0, wr->y1 = VRAM_H - 1;
        return 1;
    }
    int ox = s11v(ds.e5) % VRAM_W, oy = s11v(ds.e5 >> 11) % VRAM_H;
    if (ox < 0) ox += VRAM_W;
    if (oy < 0) oy += VRAM_H;
    const int tex = (c & 4) && (c < 0x40 || c >= 0x60); /* (bit 2 of a line is not) */
    int x0 = 1 << 20, y0 = 1 << 20, x1 = -(1 << 20), y1 = -(1 << 20);
    int u0 = 255, u1 = 0, v0 = 255, v1 = 0;
    uint32_t tpage = ds.e1 & 0xFFFF, clut = 0;
#define EXT_XY(xy)                                       \
    do {                                                 \
        const int X = s11v(xy) + ox, Y = s11v((xy) >> 16) + oy; \
        if (X < x0) x0 = X;                              \
        if (X > x1) x1 = X;                              \
        if (Y < y0) y0 = Y;                              \
        if (Y > y1) y1 = Y;                              \
    } while (0)
    if (c < 0x40) { /* polygon */
        const int n = (c & 8) ? 4 : 3, gou = (c & 0x10) != 0;
        int i = 1;
        for (int k = 0; k < n; k++) {
            if (k && gou) i++;
            if (i >= len) return 1; /* (packets are whole: not reached) */
            EXT_XY(cmd[i]);
            i++;
            if (tex) {
                const uint32_t uv = cmd[i++];
                const int U = (int)(uv & 0xFF), V = (int)((uv >> 8) & 0xFF);
                if (U < u0) u0 = U;
                if (U > u1) u1 = U;
                if (V < v0) v0 = V;
                if (V > v1) v1 = V;
                if (k == 0) clut = uv >> 16;
                if (k == 1) tpage = uv >> 16;
            }
        }
    } else if (c < 0x60) { /* a line (polylines arrive as lines) */
        EXT_XY(cmd[1]);
        EXT_XY(cmd[(c & 0x10) ? 3 : 2]);
    } else { /* rectangle */
        int i = 1;
        EXT_XY(cmd[i]);
        i++;
        int U = 0, V = 0;
        if (tex) {
            const uint32_t uv = cmd[i++];
            U = (int)(uv & 0xFF);
            V = (int)((uv >> 8) & 0xFF);
            clut = uv >> 16;
        }
        int w, h;
        switch ((c >> 3) & 3) {
        case 0: w = (int16_t)(cmd[i] & 0xFFFF); h = (int16_t)(cmd[i] >> 16); break;
        case 1: w = h = 1; break;
        case 2: w = h = 8; break;
        default: w = h = 16; break;
        }
        if (w <= 0 || h <= 0) return 0;
        x1 = x0 + w - 1;
        y1 = y0 + h - 1;
        u0 = U, u1 = U + w - 1, v0 = V, v1 = V + h - 1;
    }
#undef EXT_XY
    if (x0 < ds.ax0) x0 = ds.ax0;
    if (x1 > ds.ax1) x1 = ds.ax1;
    if (y0 < ds.ay0) y0 = ds.ay0;
    if (y1 > ds.ay1) y1 = ds.ay1;
    if (x0 > x1 || y0 > y1) return 0;
    box_set(wr, x0, y0, x1, y1);
    if (tex) tex_reads(tpage, clut, u0, u1, v0, v1, tx, cl);
    return 1;
}

static inline uint32_t band_bits(int y0, int y1) {
    const int b0 = y0 >> band_shift, b1 = y1 >> band_shift;
    return (uint32_t)((2ull << b1) - (1ull << b0));
}

/* the segment, clipped to rows y0..y1: the entries with a bit in `bits` */
static void seg_run(uint32_t bits, int y0, int y1) {
    ds_apply(&seg_s0);
    Draw_SetBand(y0, y1);
    const uint32_t* e = seg;
    const uint32_t* const end = seg + seg_n;
    while (e < end) {
        const uint32_t n = e[0];
        if (e[1] & bits) draw_cmd(e + 2, (int)n);
        e += 2 + n;
    }
}
static void seg_band(int b) {
    const int rows = 1 << band_shift;
    seg_run(1u << b, b * rows, b * rows + rows - 1);
}
/* seg_list[lo..hi) in one pass: a triangle crossing their bands is set up
 * once, not once per band (the bands between are empty or in the list) */
static void seg_bands(int lo, int hi) {
    const int rows = 1 << band_shift;
    uint32_t bits = 0;
    for (int i = lo; i < hi; i++) bits |= 1u << seg_list[i];
    seg_run(bits, seg_list[lo] * rows, seg_list[hi - 1] * rows + rows - 1);
}
/* the helper's share of a segment's bands lately, in 1/256ths: the worker
 * takes what the helper has not been taking as one run first */
static uint32_t helper_share = 64;
/* With the game keeping core 0 busy the helper takes few bands, and
 * collecting the segments costs the worker more than the helper saves it
 * (the cutscene: ~6% of the bands, 4% fewer frames drawn than one worker).
 * Below this share the worker draws directly for DIRECT_VBLANKS, then
 * collects segments again for PROBE_VBLANKS to see. */
#define DIRECT_VBLANKS 240
#define PROBE_VBLANKS 30
static uint32_t helper_min_share = 31; /* ~12% */
static int seg_mode = 1;               /* 0: drawing directly (the helper idles) */
static uint32_t mode_vbls;

/* Draws the segment (with the helper, when it is worth it) and empties it.
 * Afterwards the worker's rasterizer state is the stream's, over all rows. */
static void seg_flush(void) {
    if (!seg_n) return;
    const uint32_t mask = seg_mask;
    if (mask && (seg_prims < SEG_SOLO || !(mask & (mask - 1)))) {
        seg_run(~0u, 0, VRAM_H - 1);
    } else if (mask) {
        int nb = 0;
        for (int b = 0; b < 32; b++)
            if ((mask >> b) & 1) seg_list[nb++] = (uint8_t)b;
        seg_nb = nb;
        __atomic_store_n(&seg_done, 0, __ATOMIC_RELAXED);
        seg_gen = (seg_gen + 1) & 0xFFFF;
        __atomic_store_n(&seg_claim, (seg_gen << 16) | ((uint32_t)nb << 8), __ATOMIC_RELEASE);
        plat_gpu_kick();
        /* The first claim is a run of the bands the helper is not expected
         * to take (its recent share), less one it may take if it is free:
         * when the game keeps core 0 busy the worker draws in about two
         * passes instead of one per band. Then a band at a time, the helper
         * taking from the back. */
        uint32_t mine = 0;
        int first = 1;
        for (;;) {
            uint32_t s = __atomic_load_n(&seg_claim, __ATOMIC_ACQUIRE);
            const uint32_t lo = s & 0xFF, hi = (s >> 8) & 0xFF;
            if (lo >= hi) break;
            uint32_t k = 1;
            if (first) {
                k = (hi - lo) * (256 - helper_share) / 256;
                k = k > 1 ? k - 1 : 1;
            }
            if (!__atomic_compare_exchange_n(&seg_claim, &s, s + k, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
                continue;
            if (k == 1) seg_band(seg_list[lo]);
            else seg_bands((int)lo, (int)(lo + k));
            mine += k;
            first = 0;
        }
        /* the helper's bands: done, or one in flight (it may have been
         * preempted by the game mid-band: lift it above the game) */
        const uint32_t theirs = (uint32_t)nb - mine;
        if (__atomic_load_n(&seg_done, __ATOMIC_ACQUIRE) != theirs) {
            const uint64_t t0 = plat_time_us();
            plat_gpu_boost_helper(1);
            uint32_t spins = 0;
            int warned = 0;
            while (__atomic_load_n(&seg_done, __ATOMIC_ACQUIRE) != theirs) {
                if (!warned && (++spins & 0xFFFF) == 0 && plat_time_us() - t0 > 2000000) {
                    RT_LOG("gpu: waiting 2 s for the helper's band");
                    warned = 1;
                }
            }
            plat_gpu_boost_helper(0);
            g_rt_gpu_wait_us[1] += plat_time_us() - t0;
        }
        g_rt_gpu_bands[0] += theirs;
        g_rt_gpu_bands[1] += mine;
        helper_share = (helper_share * 7 + theirs * 256 / (uint32_t)nb) / 8;
    }
    seg_n = seg_prims = seg_mask = 0;
    seg_wr.n = seg_rd.n = 0;
    g_rt_gpu_barriers++;
    ds_apply(&ds); /* (VRAM moves and transfers run on the worker's state) */
    Draw_SetBand(0, VRAM_H - 1);
}

/* a drawing command into the segment */
static void seg_add(const uint32_t* cmd, int len) {
    const uint32_t c = cmd[0] >> 24;
    const int state = c >= 0xE1 && c <= 0xE6;
    Box wr, tx, cl;
    uint32_t bits = ~0u;
    int one_band = 0;
    if (!state) {
        if (!cmd_extent(cmd, len, &wr, &tx, &cl)) return; /* draws nothing */
        bits = band_bits(wr.y0, wr.y1);
        uint32_t rbits = 0;
        if (!box_empty(&tx)) rbits |= band_bits(tx.y0, tx.y1);
        if (!box_empty(&cl)) rbits |= band_bits(cl.y0, cl.y1);
        one_band = !(bits & (bits - 1)) && !(rbits & ~bits);
        if (!one_band && (box_hit(&tx, &wr) || box_hit(&cl, &wr))) {
            /* samples rows it draws, across bands: whole, by the worker, in
             * order (a segment of its own) */
            g_rt_gpu_hazards++;
            seg_flush();
            seg_s0 = ds;
            seg[0] = (uint32_t)len;
            seg[1] = bits;
            for (int i = 0; i < len; i++) seg[2 + i] = cmd[i];
            seg_n = 2 + (uint32_t)len;
            seg_prims = 1;
            seg_mask = bits;
            seg_flush();
            return;
        }
        if ((!one_band && (boxes_hit(&tx, &seg_wr) || boxes_hit(&cl, &seg_wr))) || boxes_hit(&wr, &seg_rd)) {
            g_rt_gpu_hazards++;
            seg_flush();
        }
    }
    if (seg_n + 2 + (uint32_t)len > SEG_WORDS) seg_flush();
    if (!seg_n) seg_s0 = ds;
    uint32_t* e = seg + seg_n;
    e[0] = (uint32_t)len;
    e[1] = bits;
    for (int i = 0; i < len; i++) e[2 + i] = cmd[i];
    seg_n += 2 + (uint32_t)len;
    if (state) {
        ds_update(cmd[0]);
        return;
    }
    seg_mask |= bits;
    seg_prims++;
    boxes_add(&seg_wr, &wr);
    if (!one_band) { /* (a one-band entry reads before any later write to its rows) */
        boxes_add(&seg_rd, &tx);
        boxes_add(&seg_rd, &cl);
    }
}

/* the helper (rt_gpu_worker_n(stop, 0) with rt_gpu_set_async(2)): bands
 * from the back of each segment's list, until stopped */
static void helper_run(volatile int* stop) {
    while (!*stop) {
        uint32_t s = __atomic_load_n(&seg_claim, __ATOMIC_ACQUIRE);
        const uint32_t lo = s & 0xFF, hi = (s >> 8) & 0xFF;
        if (lo >= hi) {
            plat_gpu_idle();
            continue;
        }
        if (!__atomic_compare_exchange_n(&seg_claim, &s, s - 0x100, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
            continue;
        seg_band(seg_list[hi - 1]);
        __atomic_add_fetch(&seg_done, 1, __ATOMIC_RELEASE);
    }
}

static inline void draw(const uint32_t* cmd, int len) {
    if (helper_on && seg_mode) {
        seg_add(cmd, len);
        return;
    }
    if (helper_on && (cmd[0] >> 24) >= 0xE1 && (cmd[0] >> 24) <= 0xE6)
        ds_update(cmd[0]); /* (the next segment starts from the stream's state) */
    draw_cmd(cmd, len);
}

static void draw_line(uint32_t c0, uint32_t xy0, uint32_t c1, uint32_t xy1, int semi) {
    uint32_t pk[4];
    pk[0] = (c0 & 0xFFFFFF) | ((0x50u | (semi ? 2 : 0)) << 24);
    pk[1] = xy0;
    pk[2] = c1 & 0xFFFFFF;
    pk[3] = xy1;
    draw(pk, 4);
}

/* rt_set_gpu_trace(n): log the state commands of frame n, with the number of
 * primitives between them (comparing a board against the desktop) */
static uint32_t trace_frame = 0xFFFFFFFFu, trace_prims;
void rt_set_gpu_trace(uint32_t frame) { trace_frame = frame; }
static void trace_packet(const Parser* p, uint32_t c) {
    if (rt_frame_count() != trace_frame) return;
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
    if (c >= 0x20 && c < 0x80) {
        if (fs_max && fs_cur >= 0 && fs_buf[fs_cur].shown) {
            if (fs_skipping) {
                fs_buf[fs_cur].stale = fs_dropped = 1;
                return;
            }
            fs_drew = 1;
        }
        draw(cmd, p->cmd_len);
        return;
    }
    if (c == 0x02) { /* fill */
        if (fs_max && fs_skipping) {
            /* a dropped frame's clear of a display buffer: dropped with it */
            const int x = (int)(cmd[1] & 0x3F0), y = (int)((cmd[1] >> 16) & 0x1FF);
            const int w = (int)(((cmd[2] & 0x3FF) + 15) & ~15u), h = (int)((cmd[2] >> 16) & 0x1FF);
            for (int i = 0; i < FS_BUFS; i++) {
                FsBuf* f = &fs_buf[i];
                if (f->shown && x >= f->x0 && x + w - 1 <= f->x1 && y >= f->y0 && y + h - 1 <= f->y1) {
                    f->stale = fs_dropped = 1;
                    return;
                }
            }
        }
        draw(cmd, 3);
        return;
    }
    if (c >= 0x80 && c < 0xA0) { /* VRAM -> VRAM: after everything before it */
        RECT r;
        r.x = (short)(cmd[1] & 0x3FF);
        r.y = (short)((cmd[1] >> 16) & 0x1FF);
        r.w = (short)(cmd[3] & 0x3FF ? cmd[3] & 0x3FF : 0x400);
        r.h = (short)((cmd[3] >> 16) & 0x1FF ? (cmd[3] >> 16) & 0x1FF : 0x200);
        seg_flush();
        Draw_MoveImage(&r, cmd[2] & 0x3FF, (cmd[2] >> 16) & 0x1FF);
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
        seg_flush(); /* (a transfer runs after everything before it) */
        if (c < 0xC0) {
            p->xfer_in = 1;
        } else {
            Draw_StoreImage(r, (u_long*)xfer_buf);
            if ((r->w * r->h) & 1) xfer_buf[r->w * r->h] = 0;
            p->xfer_out = 1;
        }
        return;
    }
    switch (c) {
    case 0xE1:
        p->stat_draw = (p->stat_draw & ~0x7FFu) | (cmd[0] & 0x7FF);
        p->tpage = cmd[0] & 0xFFFF;
        break;
    case 0xE2:
        p->e2 = cmd[0] & 0xFFFFF;
        break;
    case 0xE3:
        p->e3 = cmd[0] & 0xFFFFF;
        p->ax0 = p->e3 & 0x3FF;
        p->ay0 = (p->e3 >> 10) & 0x1FF;
        if (fs_max) fs_area_start(p->ax0, p->ay0);
        break;
    case 0xE4:
        p->e4 = cmd[0] & 0xFFFFF;
        p->ax1 = p->e4 & 0x3FF;
        p->ay1 = (p->e4 >> 10) & 0x1FF;
        if (fs_max && fs_cur >= 0) {
            fs_buf[fs_cur].x1 = p->ax1;
            fs_buf[fs_cur].y1 = p->ay1;
        }
        break;
    case 0xE5:
        p->e5 = cmd[0] & 0x3FFFFF;
        break;
    case 0xE6:
        p->stat_draw = (p->stat_draw & ~0x1800u) | ((cmd[0] & 3) << 11);
        break;
    default:
        return; /* 00 nop, 01 cache, 1F irq, E0/E7 */
    }
    draw(cmd, 1);
}

static void gp0_exec(Parser* p, uint32_t w) {
    if (p->xfer_in) {
        xfer_buf[2 * p->xfer_pos] = (uint16_t)w;
        xfer_buf[2 * p->xfer_pos + 1] = (uint16_t)(w >> 16);
        if (++p->xfer_pos >= p->xfer_words) {
            p->xfer_in = 0;
            uint64_t t0 = timing_packets ? plat_time_us() : 0;
            Draw_LoadImage(&p->xfer_rect, (u_long*)xfer_buf);
            if (timing_packets) g_rt_prof.gpu += plat_time_us() - t0;
        }
        return;
    }
    if (p->poly_line) {
        if ((w & 0xF000F000u) == 0x50005000u && !p->pl_expect_color) {
            p->poly_line = 0;
            return;
        }
        if (p->pl_expect_color) {
            p->pl_color = w;
            p->pl_expect_color = 0;
            return;
        }
        if (p->pl_have_prev) draw_line(p->pl_prev_color, p->pl_prev_xy, p->pl_color, w, (p->cmd[0] >> 25) & 1);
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
 * and a worker on the other core executes them (with a helper, see the
 * segments above). A vblank marker in the ring presents the display after
 * exactly the drawing queued before it. Reads of GPU state that depend on
 * the drawing (GPUREAD, VRAM -> CPU) wait for the ring to drain.
 * An entry is a kind word (the low byte; the rest is the kind's) and a
 * value, or for Q_GP0N, n GP0 words straight after it (kind | n << 8): a
 * DMA packet goes in as one copy. */
enum { Q_GP0, Q_GP1, Q_VBLANK, Q_GP0N };
#define RING_MASK (RING_WORDS - 1)

void rt_gpu_set_async(int n) {
    if (getenv("RT_HELPER_MIN")) helper_min_share = (uint32_t)atoi(getenv("RT_HELPER_MIN")); /* (tests) */
    async_on = n > 0;
    helper_on = n > 1;
}

#define KICK_BATCH 256u /* words */
static inline uint32_t ring_load(uint32_t* p) { return __atomic_load_n(p, __ATOMIC_ACQUIRE); }
static inline uint32_t ring_tail(void) { return ring_load(&ring_r); }

/* room for n more words, waiting for the worker if the ring is full */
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
 * per word */
static inline void ring_publish(uint32_t w, uint32_t n) {
    __atomic_store_n(&ring_w, w + n, __ATOMIC_RELEASE);
    const uint32_t r = ring_load(&ring_r);
    if (w - r < KICK_BATCH && w + n - r >= KICK_BATCH) plat_gpu_kick();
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
    plat_gpu_kick();
    if (ring_tail() != ring_w) {
        prod_wait = 1;
        const uint64_t t0 = plat_time_us();
        while (ring_tail() != ring_w) plat_gpu_idle();
        g_rt_gpu_prod_wait_us += plat_time_us() - t0;
        prod_wait = 0;
    }
}

/* the vblank marker: everything before it drawn, present */
static void vblank_marker(uint32_t kind, uint32_t v) {
    seg_flush();
    if (helper_on && ++mode_vbls >= (seg_mode ? PROBE_VBLANKS : DIRECT_VBLANKS)) {
        mode_vbls = 0;
        if (seg_mode) {
            if (helper_share < helper_min_share) seg_mode = 0;
        } else {
            seg_mode = 1;
            helper_share = 64;
        }
    }
    static uint32_t vbls, last_bands[2];
    if (++vbls % 60 == 0) { /* the helper's share of the last second's bands */
        const uint32_t h = g_rt_gpu_bands[0] - last_bands[0], w = g_rt_gpu_bands[1] - last_bands[1];
        g_rt_gpu_split = h + w ? h * 100 / (h + w) : 0;
        last_bands[0] = g_rt_gpu_bands[0];
        last_bands[1] = g_rt_gpu_bands[1];
        if (getenv("RT_SEGLOG"))
            printf("[gpu] vblank %u (%s): segments %u, hazards %u, bands helper %u worker %u, waited %llu us\n",
                   (unsigned)vbls, seg_mode ? "segments" : "direct", (unsigned)g_rt_gpu_barriers,
                   (unsigned)g_rt_gpu_hazards,
                   (unsigned)g_rt_gpu_bands[0], (unsigned)g_rt_gpu_bands[1],
                   (unsigned long long)g_rt_gpu_wait_us[1]);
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
    if (fs_max) {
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
        /* the next: dropped if the game is two vblanks further on */
        const uint32_t behind = __atomic_load_n(&vbl_queued, __ATOMIC_ACQUIRE) - ++vbl_done;
        fs_skipping = behind >= 2 && fs_run < fs_max;
    }
    plat_display_ready(&d);
}

/* idx 1: the worker; idx 0: the helper (rt_gpu_set_async(2)). On the board
 * each runs on the core of the same number. */
void rt_gpu_worker_n(volatile int* stop, int idx) {
#ifndef ESP_PLATFORM
    psyz_host_core = idx;
#endif
    if (soft_core() != idx) RT_LOG("gpu: worker %d is on core %d", idx, soft_core());
    if (idx != 1) {
        helper_run(stop);
        return;
    }
    Parser* p = &P[1];
    uint64_t busy_since = 0;
    timing_packets = 0;
    Draw_SetBand(0, VRAM_H - 1);
    ring_r_local = ring_r;
    /* the read position is published only between segments: a drained ring
     * means drawn (gpu_drain, save states), and the words of an open
     * segment stay the producer's to wait for */
    while (!*stop) {
        uint32_t r = ring_r_local;
        if (r == ring_load(&ring_w)) {
            seg_flush(); /* ran dry: draw what is collected */
            if (ring_r != r) __atomic_store_n(&ring_r, r, __ATOMIC_RELEASE);
            if (busy_since) {
                g_rt_prof.gpu += plat_time_us() - busy_since;
                busy_since = 0;
            }
            if (prod_wait) plat_gpu_wake_producer();
            plat_gpu_idle();
            continue;
        }
        if (!busy_since) busy_since = plat_time_us();
        /* everything queued so far, without an acquire load per entry (a
         * fence on this core); the read position is published about every
         * 32 entries and at the end (a release store is a fence too) */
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
                } else {
                    if (busy_since) /* (presenting is not drawing) */
                        g_rt_prof.gpu += plat_time_us() - busy_since;
                    vblank_marker(kind, v);
                    busy_since = plat_time_us();
                    __atomic_store_n(&ring_r, r, __ATOMIC_RELEASE);
                }
            }
            if (since >= 32) { /* about every 32 words, and a wake every 1024 */
                since = 0;
                if (!seg_n) __atomic_store_n(&ring_r, r, __ATOMIC_RELEASE);
                if (prod_wait && (++pubs & 31) == 0) plat_gpu_wake_producer();
            }
        }
        ring_r_local = r;
        if (!seg_n) __atomic_store_n(&ring_r, r, __ATOMIC_RELEASE);
        if (prod_wait) plat_gpu_wake_producer();
    }
    /* stopped (a save state, the end): what was taken from the ring is drawn */
    seg_flush();
    __atomic_store_n(&ring_r, ring_r_local, __ATOMIC_RELEASE);
}
void rt_gpu_worker(volatile int* stop) { rt_gpu_worker_n(stop, 1); }

/* ---- recording the command stream (rt_gpu_record) and replaying it
 * (rt_gpu_bench): the same frames through the rasterizer on any machine ----
 * File: "TPMG" u32 version, then VRAM (1 MB), then [kind, value] pairs. */
static FILE* rec_f;
static uint32_t rec_from, rec_to;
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
    static int started;
    if (!started) {
        started = 1;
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
    rec_from = from;
    rec_to = from + frames;
}

/* Replays a recording `reps` times on the calling thread (drawing state of
 * its core) and returns the microseconds per vblank of it; the VRAM it
 * leaves is the recording's last frame. */
/* 5: everything, through the per-row span dispatch (the old path) */
void rt_gpu_bench_mode(int skip) {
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
uint32_t rt_gpu_bench(const uint32_t* rec, uint32_t words, int reps) {
    if (words < 2 + VRAM_W * VRAM_H / 2 || rec[0] != 0x47504D54u) return 0;
    if (!gpu_alloc()) return 0;
    gpu_reset();
    const uint32_t* e = rec + 2 + VRAM_W * VRAM_H / 2;
    const uint32_t n = (words - (uint32_t)(e - rec)) / 2;
    uint32_t vblanks = 0;
    const int saved = timing_packets, saved_helper = helper_on;
    timing_packets = 0;
    helper_on = 0; /* (one thread draws) */
    uint64_t total = 0;
    for (int k = 0; k < reps; k++) {
        memcpy(g_rt_vram, rec + 2, VRAM_W * VRAM_H * 2);
        Draw_Reset();
        Parser* p = &P[soft_core()];
        memset(p, 0, sizeof *p);
        p->ax1 = VRAM_W - 1;
        p->ay1 = VRAM_H - 1;
        const uint64_t t0 = plat_time_us();
        for (uint32_t i = 0; i < n; i++) {
            if (e[2 * i] == Q_GP0) gp0_exec(p, e[2 * i + 1]);
            else if (e[2 * i] == Q_GP1) gp1_exec(p, e[2 * i + 1]);
            else if (k == 0) vblanks++;
        }
        total += plat_time_us() - t0;
    }
    timing_packets = saved;
    helper_on = saved_helper;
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
        ring_push(Q_VBLANK | ((uint32_t)d.top << 8) | ((uint32_t)d.lines << 20), v);
        __atomic_store_n(&vbl_queued, vbl_queued + 1, __ATOMIC_RELEASE);
        plat_gpu_kick();
    } else {
        d.stale = 0;
        plat_display_ready(&d);
    }
}

uint32_t gpu_read(void) {
    gpu_drain();
    Parser* p = &P[lead_idx()];
    if (p->xfer_out) {
        uint32_t v = xfer_buf[2 * p->xfer_pos] | ((uint32_t)xfer_buf[2 * p->xfer_pos + 1] << 16);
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
