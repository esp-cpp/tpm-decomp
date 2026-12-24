/* The PlayStation's I/O space, as far as the game and PSY-Q need it:
 * interrupt controller, DMA (instant transfers), root counters, GPU / CD-ROM
 * ports (forwarded), and register-file stand-ins for the SPU, SIO and MDEC.
 */
#include <stdlib.h>
#include <string.h>

#include "recomp_rt.h"
#include "rt_internal.h"
#include "rt_platform.h"

/* psyz's register-level SPU (psyz_spu.c) */
void Psyz_SpuInit(void);
#ifdef ESP_PLATFORM
void Psyz_SpuBind(void* p);
size_t Psyz_SpuStateSize(void);
static void* spu_state;
#endif
void Psyz_SpuReset(int hot);
void Psyz_SpuWrite(unsigned int reg_offset, unsigned short value);
unsigned short Psyz_SpuRead(unsigned int reg_offset);
void Psyz_SpuFifoWriteBulk(const unsigned char* src, unsigned int size);
void Psyz_SpuMemRead(unsigned int offset, void* dst, unsigned int size);
unsigned int Psyz_SpuGetTransferAddr(void);
void Psyz_SpuSetTransferAddr(unsigned int addr);
void Psyz_SpuPullSamples(short* out, int num_frames);
extern volatile int psyz_pending_spu_irq;
static void spu_sync(void); /* below: before a transfer touches the SPU */

static uint32_t i_stat, i_mask;
static uint32_t dma_madr[7], dma_bcr[7], dma_chcr[7];
static uint32_t dpcr = 0x07654321u, dicr;
static uint32_t io_misc[0x40]; /* 0x1F801000..0x1F8010FF: memory control etc */
static uint64_t next_vblank;
static uint32_t frames;
#define VBLANK_CYC (CPU_HZ / 60u)
#define HBLANK_CYC 2172u /* cycles per scanline, NTSC */

/* ---- interrupt controller ---- */
uint32_t hw_istat(void) { return i_stat; }
uint32_t hw_imask(void) { return i_mask; }
void hw_irq(int line) { i_stat |= 1u << line; }
uint32_t rt_frame_count(void) { return frames; }

/* ---- root counters ---- */
typedef struct {
    uint64_t base; /* g_now at which the count was 0 */
    uint16_t mode, target;
} Rcnt;
static Rcnt rc[3];

static uint32_t rc_div(int n) {
    uint16_t src = (rc[n].mode >> 8) & 3;
    if (n == 1 && (src & 1)) return HBLANK_CYC;
    if (n == 2 && (src & 2)) return 8;
    return 1;
}
/* The count since `base`, in 32-bit arithmetic (a 64-bit divide is a ROM
 * library call on the board, and the game polls the counters): `base` moves
 * up by whole counter periods when the distance outgrows 31 bits. */
static uint32_t rc_value(int n) {
    uint32_t div = rc_div(n);
    uint32_t period = (rc[n].mode & 0x08) && rc[n].target ? (uint32_t)rc[n].target + 1 : 0x10000u;
    uint64_t d = g_now - rc[n].base;
    if (d >> 31) {
        uint64_t span = (uint64_t)div * period;
        rc[n].base += (d / span) * span;
        d = g_now - rc[n].base;
    }
    uint32_t ticks = (uint32_t)d / div;
    if (period != 0x10000u) ticks %= period;
    return ticks & 0xFFFF;
}

/* ---- DMA ---- */
static void dma_finish(int ch);
void hw_dma_finish(int ch) { dma_finish(ch); }
static void dma_finish(int ch) {
    dma_chcr[ch] &= ~((1u << 24) | (1u << 28));
    if (dicr & (1u << (16 + ch))) {
        uint32_t before = dicr & 0x80000000u;
        dicr |= 1u << (24 + ch);
        int master = (dicr & 0x8000u) ||
                     ((dicr & 0x800000u) && ((dicr >> 24) & (dicr >> 16) & 0x7F));
        if (master) dicr |= 0x80000000u;
        if (master && !before) hw_irq(IRQ_DMA);
    }
}

static void dma_gpu(void) {
    uint32_t chcr = dma_chcr[2], addr = dma_madr[2] & 0x1FFFFCu;
    int mode = (chcr >> 9) & 3;
    if (mode == 2) { /* linked list (ordering table) */
        if (gpu_list_defer(addr)) return; /* the walker's (rt_gpu.c) */
        for (int guard = 0; guard < 0x40000; guard++) {
            uint32_t hdr = LW(0x80000000u | addr);
            uint32_t n = hdr >> 24;
#ifdef RV_STRICT
            if (n > 32) RT_LOG("STRICT list at %08X: %08X", (unsigned)addr, (unsigned)hdr);
#endif
            if (n && addr + 4 * n < RAM_SIZE) {
                gpu_gp0_words((const uint32_t*)(g_ram + addr + 4), n);
            } else {
                for (uint32_t i = 1; i <= n; i++) gpu_gp0(LW(0x80000000u | (addr + 4 * i)));
            }
            if (hdr & 0x800000u) break; /* 0xFFFFFF: end of list */
            addr = hdr & 0x1FFFFCu;
        }
        gpu_list_sent();
    } else {
        uint32_t words = mode == 1 ? (dma_bcr[2] & 0xFFFF) * (dma_bcr[2] >> 16)
                                   : (dma_bcr[2] & 0xFFFF ? dma_bcr[2] & 0xFFFF : 0x10000);
        if (chcr & 1) { /* RAM -> GPU */
            for (uint32_t i = 0; i < words; i++) gpu_gp0(LW(0x80000000u | (addr + 4 * i)));
        } else {
            for (uint32_t i = 0; i < words; i++) SW(0x80000000u | (addr + 4 * i), gpu_read());
        }
    }
}

static void dma_otc(void) {
    uint32_t addr = dma_madr[6] & 0x1FFFFCu, n = dma_bcr[6] & 0xFFFF;
    if (!n) n = 0x10000;
    gpu_list_cleared(addr - 4 * (n - 1), addr); /* (lists sent from it walked first) */
    for (uint32_t i = 0; i + 1 < n; i++, addr -= 4)
        SW(0x80000000u | addr, RT_PTR(addr - 4) & 0xFFFFFFu);
    SW(0x80000000u | addr, 0xFFFFFFu);
}

static void dma_start(int ch) {
    uint32_t words;
    RT_TRACE("dma%d: madr %06X bcr %08X chcr %08X dicr %08X  [%s]", ch, (unsigned)dma_madr[ch],
             (unsigned)dma_bcr[ch], (unsigned)dma_chcr[ch], (unsigned)dicr, rt_where());
    switch (ch) {
    case 2: dma_gpu(); break;
    case 6: dma_otc(); break;
    case 3: {
        uint32_t bcr = dma_bcr[3];
        words = (bcr & 0xFFFF) * ((bcr >> 16) ? (bcr >> 16) : 1);
        gpu_list_sync_ram(dma_madr[3], words * 4); /* (packets there: walked first) */
        cd_dma(dma_madr[3] & 0x1FFFFCu, words);
        break;
    }
    case 4: { /* SPU RAM <-> main RAM at the SPU's transfer address */
        uint32_t bcr = dma_bcr[4];
        words = (bcr & 0xFFFF) * ((bcr >> 16) ? (bcr >> 16) : 1);
        uint32_t src = dma_madr[4] & 0x1FFFFCu;
        spu_sync();
        if (!(dma_chcr[4] & 1)) gpu_list_sync_ram(src, words * 4);
        if (dma_chcr[4] & 1) {
            Psyz_SpuFifoWriteBulk(g_ram + src, words * 4);
        } else {
            uint32_t ta = Psyz_SpuGetTransferAddr();
            Psyz_SpuMemRead(ta, g_ram + src, words * 4);
            Psyz_SpuSetTransferAddr(ta + words * 4);
        }
        break;
    }
    case 0: case 1: { /* MDEC (rt_mdec.c) */
        uint32_t bcr = dma_bcr[ch];
        words = (bcr & 0xFFFF) * ((bcr >> 16) ? (bcr >> 16) : 1);
        const int now = ch == 0 ? mdec_dma_in(dma_madr[0] & 0x1FFFFCu, words)
                                : mdec_dma_out(dma_madr[1] & 0x1FFFFCu, words);
        if (!now) return; /* the MDEC completes it later */
        break;
    }
    default:
        RT_LOG("DMA%d start: not emulated", ch);
        break;
    }
    dma_finish(ch);
}

/* ---- SPU: psyz's register-level emulator (psyz_spu.c) ---- */

#define SPU_HZ 44100u
static uint64_t spu_frames; /* sample frames produced (or being mixed) so far */

static uint16_t spu_read(uint32_t off) { return Psyz_SpuRead(off); }

/* The mixing runs on the platform's SPU worker, on another core, when it has
 * one (plat_spu_async). The game's thread still decides every chunk, below,
 * at the same emulated times, and touches nothing of the SPU's while a chunk
 * is being mixed: a register access, a transfer, a pause or a reset first
 * waits for it (spu_sync / hw_spu_idle). So the samples are the same
 * whichever core mixes them. The interrupts a chunk raises are delivered
 * when the game's thread next waits for the worker -- one chunk later than
 * mixing in place, on every machine alike. */
static volatile int spu_busy; /* a chunk is being mixed */
static int spu_job_frames;    /* its length */
static int spu_irqs;          /* interrupts raised, to deliver */
static int spu_inline;        /* mix on this thread (a movie feeds the SPU) */

static void spu_mix(void) {
    static short buf[2 * 256];
    uint64_t t0 = plat_time_us();
    for (int left = spu_job_frames; left > 0;) {
        int n = left > 256 ? 256 : left;
        Psyz_SpuPullSamples(buf, n);
        plat_audio(buf, n);
        left -= n;
    }
    g_rt_prof.spu += plat_time_us() - t0;
    __atomic_store_n(&spu_busy, 0, __ATOMIC_RELEASE);
}

/* the chunk in flight, finished; its interrupts collected */
static void spu_wait(void) {
    if (__atomic_load_n(&spu_busy, __ATOMIC_ACQUIRE)) plat_spu_wait(&spu_busy);
    spu_irqs += __atomic_exchange_n(&psyz_pending_spu_irq, 0, __ATOMIC_ACQ_REL);
}

static void spu_irq(void) {
    if (spu_irqs > 0) {
        spu_irqs = 0;
        hw_irq(IRQ_SPU);
    }
}

/* run the SPU up to g_now, in chunks of 64 frames or more; spu_next is the
 * cycle at which the next chunk is due (a 64-bit divide per poll is a ROM
 * call on the board) */
static uint64_t spu_next;
static void spu_update(void) {
    if (g_now >= spu_next) {
        uint64_t due = g_now * SPU_HZ / CPU_HZ;
        if (spu_frames + 64 <= due) {
            spu_wait(); /* the previous chunk */
            spu_job_frames = (int)(due - spu_frames);
            spu_frames = due;
            __atomic_store_n(&spu_busy, 1, __ATOMIC_RELEASE);
            if (spu_inline || !plat_spu_async(spu_mix)) spu_mix();
        }
        spu_next = ((spu_frames + 64) * CPU_HZ + SPU_HZ - 1) / SPU_HZ;
    }
    spu_irq();
}

/* before the game's thread touches the SPU: up to g_now, nothing in flight */
static void spu_sync(void) {
    spu_update();
    spu_wait();
    spu_irq();
}

void hw_spu_idle(void) { spu_wait(); }

void hw_spu_inline(int on) {
    spu_wait();
    spu_inline = on;
}

/* ---- the I/O dispatcher ---- */
uint32_t mem_read_slow(uint32_t a, int size) {
    uint32_t p = a & 0x1FFFFFFFu;
    if (p >= 0x1F801000u && p < 0x1F803000u) {
        uint32_t o = p - 0x1F801000u;
        if (o == 0x70) return i_stat;
        if (o == 0x74) return i_mask;
        if (o >= 0x80 && o < 0xF0) {
            int ch = (o - 0x80) >> 4;
            switch (o & 0xC) {
            case 0: return dma_madr[ch];
            case 4: return dma_bcr[ch];
            case 8: return dma_chcr[ch];
            default: return 0;
            }
        }
        if (o == 0xF0) return dpcr;
        if (o == 0xF4) return dicr;
        if (o >= 0x100 && o < 0x130) {
            int n = (o - 0x100) >> 4;
            switch (o & 0xC) {
            case 0: return rc_value(n);
            case 4: { uint32_t m = rc[n].mode | 0x400; rc[n].mode &= ~0x1800; return m; }
            case 8: return rc[n].target;
            default: return 0;
            }
        }
        if (o >= 0x800 && o < 0x804) {
            uint32_t v = cd_read8(o - 0x800);
            if (size > 1) v |= (uint32_t)cd_read8(o - 0x800) << 8;
            if (size > 2) {
                v |= (uint32_t)cd_read8(o - 0x800) << 16;
                v |= (uint32_t)cd_read8(o - 0x800) << 24;
            }
            return v;
        }
        if (o == 0x810) return gpu_read();
        if (o == 0x814) return gpu_stat();
        if (o == 0x820 || o == 0x824) return mdec_read((o - 0x820) >> 2);
        if (o >= 0xE00 && o < 0x1000) return 0;
        if (o >= 0xC00 && o < 0xE00) {
            spu_sync();
            uint32_t v = spu_read(o - 0xC00);
            if (size == 4) v |= (uint32_t)spu_read(o - 0xC00 + 2) << 16;
            return v;
        }
        if (o == 0x40) return 0xFF;   /* SIO0 data: nothing connected */
        if (o == 0x44) return 0x0005; /* SIO0 stat: TX ready */
        if (o < 0x100) return io_misc[o >> 2];
        return 0;
    }
    if (p >= 0x1F000000u && p < 0x1F800000u) return 0; /* expansion 1: no dev board */
    if (p >= 0x1FC00000u && p < 0x1FC80000u) return 0; /* BIOS ROM */
    if (p == 0x1FFE0130u) return 0;                    /* cache control */
    {
        static int n;
        if (n++ < 32) RT_LOG("read%d from unmapped %08X (ra %08X)", size * 8, (unsigned)a,
                             (unsigned)g_cpu.r[31]);
    }
    return 0;
}

void mem_write_slow(uint32_t a, uint32_t v, int size) {
    uint32_t p = a & 0x1FFFFFFFu;
    if (p >= 0x1F801000u && p < 0x1F803000u) {
        uint32_t o = p - 0x1F801000u;
        if (o == 0x70) { i_stat &= v; return; }
        if (o == 0x74) { i_mask = v & 0x7FF; rt_check_irq(); return; }
        if (o >= 0x80 && o < 0xF0) {
            int ch = (o - 0x80) >> 4;
            switch (o & 0xC) {
            case 0: dma_madr[ch] = v & 0xFFFFFF; break;
            case 4: dma_bcr[ch] = v; break;
            case 8:
                dma_chcr[ch] = v;
                if ((v & (1u << 24)) && (dpcr & (8u << (4 * ch)))) dma_start(ch);
                else if (v & (1u << 24)) dma_start(ch); /* tolerate a disabled channel */
                break;
            }
            return;
        }
        if (o == 0xF0) { dpcr = v; return; }
        if (o == 0xF4) {
            /* bits 24-30 are acknowledged by writing 1 */
            uint32_t flags = (dicr & 0x7F000000u) & ~(v & 0x7F000000u);
            dicr = (v & 0x00FF803Fu) | flags;
            int master = (dicr & 0x8000u) ||
                         ((dicr & 0x800000u) && ((dicr >> 24) & (dicr >> 16) & 0x7F));
            if (master) dicr |= 0x80000000u;
            return;
        }
        if (o >= 0x100 && o < 0x130) {
            int n = (o - 0x100) >> 4;
            switch (o & 0xC) {
            case 0: rc[n].base = g_now - (uint64_t)(v & 0xFFFF) * rc_div(n); break;
            case 4:
                rc[n].mode = (uint16_t)v;
                rc[n].base = g_now;
                if (v & 0x30) RT_LOG("root counter %d: interrupts wanted (mode %04X), not emulated", n, (unsigned)v);
                break;
            case 8: rc[n].target = (uint16_t)v; break;
            }
            return;
        }
        if (o >= 0x800 && o < 0x804) {
            cd_write8(o - 0x800, (uint8_t)v);
            return;
        }
        if (o == 0x810) { gpu_gp0(v); return; }
        if (o == 0x814) { gpu_gp1(v); return; }
        if (o == 0x820 || o == 0x824) { mdec_write((o - 0x820) >> 2, v); return; }
        if (o >= 0xC00 && o < 0xE00) {
            uint32_t r = o - 0xC00;
            spu_sync(); /* register writes take effect at the current time */
            Psyz_SpuWrite(r & ~1u, (uint16_t)v);
            if (size == 4) Psyz_SpuWrite((r & ~1u) + 2, (uint16_t)(v >> 16));
            /* (a write can raise the interrupt itself) */
            spu_irqs += __atomic_exchange_n(&psyz_pending_spu_irq, 0, __ATOMIC_ACQ_REL);
            return;
        }
        if (o >= 0xE00 && o < 0x1000) return;
        if (o < 0x100) { io_misc[o >> 2] = v; return; }
        return; /* SIO etc */
    }
    if (p == 0x1FFE0130u) return;
    if (p >= 0x1F000000u && p < 0x1F800000u) return;
    {
        static int n;
        if (n++ < 32) RT_LOG("write%d %08X to unmapped %08X (ra %08X)", size * 8,
                             (unsigned)v, (unsigned)a, (unsigned)g_cpu.r[31]);
    }
}

/* ---- the scheduler ---- */
void hw_free(void) {
    spu_wait();
#ifdef ESP_PLATFORM
    Psyz_SpuBind(NULL);
    plat_free(spu_state);
    spu_state = NULL;
#endif
    gpu_free();
    mdec_free();
}

void hw_reset(void) {
    i_stat = i_mask = 0;
    memset(dma_chcr, 0, sizeof dma_chcr);
    memset(rc, 0, sizeof rc);
    next_vblank = g_now + VBLANK_CYC;
    spu_wait();
    spu_irqs = 0;
    spu_inline = 0;
#ifdef ESP_PLATFORM
    if (!spu_state) {
        spu_state = plat_alloc((uint32_t)Psyz_SpuStateSize());
        if (!spu_state) rt_fatal("no memory for the SPU");
        Psyz_SpuBind(spu_state);
    }
#endif
    Psyz_SpuInit();
    Psyz_SpuReset(0);
    spu_frames = g_now * SPU_HZ / CPU_HZ;
    spu_next = 0;
    gpu_reset();
    cd_reset();
    mdec_reset();
    gpu_alloc_front(); /* (it can do without) */
}

/* VSync(-1) twice in a row with no vblank and almost no time between, from
 * a caller that only waits (rt_hle.c): the game is idle until the vblank. Go there (in steps, so the CD and SPU
 * keep their timing, stopping early if an interrupt comes first); the
 * vblank interrupt then runs as it would have. Decided on emulated state
 * only, so it is the same on every machine. */
void hw_vsync_poll(void) {
    static uint32_t last_frame;
    static uint64_t last_now;
    static int spins;
    if (frames == last_frame && g_now - last_now < 8192) spins++;
    else spins = 0;
    last_frame = frames;
    last_now = g_now;
    if (spins < 2) return;
    while (g_now < next_vblank && !(i_stat & i_mask)) {
        uint64_t step = next_vblank - g_now;
        if (step > 1536) step = 1536; /* a poll's worth, as the loop had */
        g_now += step;
        if (g_now >= next_vblank) rt_keep_time(); /* (not before the wall clock is there) */
        hw_update();
    }
    rt_check_irq();
    last_now = g_now;
}

void hw_update(void) {
    if (g_now >= next_vblank) {
        next_vblank += VBLANK_CYC;
        if (next_vblank < g_now) next_vblank = g_now + VBLANK_CYC; /* fell behind */
        frames++;
        if (frames % 60 == 0) RT_TRACE("frame %u: in %s", (unsigned)frames, rt_where());
        hw_irq(IRQ_VBLANK);
        gpu_vblank();
        hle_vblank();
        uint64_t t0 = plat_time_us();
        plat_vblank();
        gpu_present();
        g_rt_prof.vblank += plat_time_us() - t0;
    }
    cd_update();
    spu_update();
}
