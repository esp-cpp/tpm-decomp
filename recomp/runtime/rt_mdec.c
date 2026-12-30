/* The MDEC: the movie decoder (psx-spx, "MDEC"). The game decodes the
 * movie's variable-length codes itself (libpress DecDCTvlc) and hands the
 * MDEC the run-length coefficients of a frame through DMA0; DMA1 takes the
 * macroblocks back out as 15- or 24-bit pixels (or 4/8-bit grey blocks).
 * The game's movies do not come this way any more: their player (rt_movie.c)
 * takes the native decoder at the end of this file.
 *
 * A decode command's words are copied in as DMA0 delivers them; the
 * macroblocks are decoded only as DMA1 (or a read of the data port) asks
 * for them, straight into guest RAM. A DMA1 started before its input
 * arrived waits until DMA0 brings it. Results need not match the hardware's
 * IDCT bit for bit, only look like it. */
#include <math.h>
#include <string.h>

#include "recomp_rt.h"
#include "rt_internal.h"
#include "rt_platform.h"

/* the compressed words of the decode command in progress */
#ifndef IN_WORDS /* (0: none, where memory is short. The movies' player does without: the end of this file) */
#define IN_WORDS (32 * 1024u)
#endif
static uint32_t* in_buf;
static uint32_t in_len, in_need, in_pos; /* words held, still to come, read */

static uint32_t cmd;      /* the command being received or executed */
static int cmd_kind;      /* 0 none, 1 decode, 2 quant, 3 scale */
static uint32_t ctrl;     /* 0x1F801824 writes: DMA enables */
static uint8_t qt_y[64], qt_uv[64];
static int16_t scale[64];
static uint32_t param_n;  /* table bytes/halfwords received */

/* the DMAs in progress (below) */
typedef struct {
    int on;
    uint32_t addr, words, done;
} Xfer;
static Xfer xin, xout;
static int mdec_pump(int self);

/* output: one macroblock at a time */
static uint32_t out_mb[192];
static uint32_t out_len, out_pos;


static const uint8_t zagzig[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

uint32_t mdec_mem_bytes(int* count) {
    *count += 1;
    return IN_WORDS * 4;
}

void mdec_reset(void) {
    if (!in_buf && IN_WORDS) in_buf = (uint32_t*)plat_alloc(IN_WORDS * 4);
    in_len = in_need = in_pos = 0;
    cmd = 0;
    cmd_kind = 0;
    ctrl = 0;
    param_n = 0;
    out_len = out_pos = 0;
    memset(&xin, 0, sizeof xin);
    memset(&xout, 0, sizeof xout);
}

void mdec_free(void) {
    plat_free(in_buf);
    in_buf = NULL;
}

/* ---- decoding ---- */
static int depth(void) { return (int)((cmd >> 27) & 3); } /* 0: 4, 1: 8, 2: 24, 3: 15 bits */

static inline uint16_t in_half(void) {
    const uint32_t w = in_pos >> 1 < in_len ? in_buf[in_pos >> 1] : 0xFE00FE00u;
    const uint16_t h = (in_pos & 1) ? (uint16_t)(w >> 16) : (uint16_t)w;
    in_pos++;
    return h;
}
static inline int clamp8s(int v) { return v < -128 ? -128 : v > 127 ? 127 : v; }
static inline int s10(uint32_t v) { return (int)((v & 0x3FF) ^ 0x200) - 0x200; }

/* The usual scale table is the orthonormal DCT's (a(z) cos((2x+1) z pi/16),
 * times 2^16): its two passes are then the JPEG IDCT, which libjpeg's
 * integer algorithm ("islow", Loeffler-Ligtenberg-Moschytz) does in 12
 * multiplications per eight points instead of 64. Its rounding is its
 * own (within a level of the matrix's). */
static int scale_is_std;
static int scale_standard(void) {
    for (int z = 0; z < 8; z++)
        for (int x = 0; x < 8; x++) {
            const double a = z ? 0.5 : 0.35355339059327373;
            const int want = (int)lround(a * cos((2 * x + 1) * z * 3.14159265358979323846 / 16) * 65536.0);
            const int d = scale[x + z * 8] - want;
            if (d < -2 || d > 2) return 0;
        }
    return 1;
}

#define FIXB 13
#define P1B 2
#define F0298 2446
#define F0390 3196
#define F0541 4433
#define F0765 6270
#define F0899 7373
#define F1175 9633
#define F1501 12299
#define F1847 15137
#define F1961 16069
#define F2053 16819
#define F2562 20995
#define F3072 25172
#define DESC(x, n) (((x) + (1 << ((n) - 1))) >> (n))

/* c: coefficients row-major (row = vertical frequency); out: -128..127, the rows whose bits are set */
static void idct_fast(const int32_t* c, int16_t* out, unsigned rows) {
    int32_t ws[64];
    for (int col = 0; col < 8; col++) {
        const int32_t* in = c + col;
        int32_t* w = ws + col;
        if (!in[8] && !in[16] && !in[24] && !in[32] && !in[40] && !in[48] && !in[56]) {
            const int32_t dc = in[0] << P1B;
            for (int r = 0; r < 8; r++) w[r * 8] = dc;
            continue;
        }
        int32_t z2 = in[16], z3 = in[48];
        int32_t z1 = (z2 + z3) * F0541;
        int32_t tmp2 = z1 - z3 * F1847, tmp3 = z1 + z2 * F0765;
        z2 = in[0];
        z3 = in[32];
        int32_t tmp0 = (z2 + z3) << FIXB, tmp1 = (z2 - z3) << FIXB;
        const int32_t t10 = tmp0 + tmp3, t13 = tmp0 - tmp3, t11 = tmp1 + tmp2, t12 = tmp1 - tmp2;
        tmp0 = in[56];
        tmp1 = in[40];
        tmp2 = in[24];
        tmp3 = in[8];
        z1 = tmp0 + tmp3;
        z2 = tmp1 + tmp2;
        z3 = tmp0 + tmp2;
        int32_t z4 = tmp1 + tmp3;
        const int32_t z5 = (z3 + z4) * F1175;
        tmp0 *= F0298;
        tmp1 *= F2053;
        tmp2 *= F3072;
        tmp3 *= F1501;
        z1 *= -F0899;
        z2 *= -F2562;
        z3 = z3 * -F1961 + z5;
        z4 = z4 * -F0390 + z5;
        tmp0 += z1 + z3;
        tmp1 += z2 + z4;
        tmp2 += z2 + z3;
        tmp3 += z1 + z4;
        w[0] = DESC(t10 + tmp3, FIXB - P1B);
        w[56] = DESC(t10 - tmp3, FIXB - P1B);
        w[8] = DESC(t11 + tmp2, FIXB - P1B);
        w[48] = DESC(t11 - tmp2, FIXB - P1B);
        w[16] = DESC(t12 + tmp1, FIXB - P1B);
        w[40] = DESC(t12 - tmp1, FIXB - P1B);
        w[24] = DESC(t13 + tmp0, FIXB - P1B);
        w[32] = DESC(t13 - tmp0, FIXB - P1B);
    }
    for (int row = 0; row < 8; row++) {
        if (!(rows >> row & 1)) continue;
        const int32_t* w = ws + row * 8;
        int16_t* o = out + row * 8;
        int32_t v[8];
        if (!w[1] && !w[2] && !w[3] && !w[4] && !w[5] && !w[6] && !w[7]) {
            const int32_t dc = DESC(w[0], P1B + 3);
            for (int i = 0; i < 8; i++) v[i] = dc;
        } else {
            int32_t z2 = w[2], z3 = w[6];
            int32_t z1 = (z2 + z3) * F0541;
            int32_t tmp2 = z1 - z3 * F1847, tmp3 = z1 + z2 * F0765;
            int32_t tmp0 = (w[0] + w[4]) << FIXB, tmp1 = (w[0] - w[4]) << FIXB;
            const int32_t t10 = tmp0 + tmp3, t13 = tmp0 - tmp3, t11 = tmp1 + tmp2, t12 = tmp1 - tmp2;
            tmp0 = w[7];
            tmp1 = w[5];
            tmp2 = w[3];
            tmp3 = w[1];
            z1 = tmp0 + tmp3;
            z2 = tmp1 + tmp2;
            z3 = tmp0 + tmp2;
            int32_t z4 = tmp1 + tmp3;
            const int32_t z5 = (z3 + z4) * F1175;
            tmp0 *= F0298;
            tmp1 *= F2053;
            tmp2 *= F3072;
            tmp3 *= F1501;
            z1 *= -F0899;
            z2 *= -F2562;
            z3 = z3 * -F1961 + z5;
            z4 = z4 * -F0390 + z5;
            tmp0 += z1 + z3;
            tmp1 += z2 + z4;
            tmp2 += z2 + z3;
            tmp3 += z1 + z4;
            const int sh = FIXB + P1B + 3;
            v[0] = DESC(t10 + tmp3, sh);
            v[7] = DESC(t10 - tmp3, sh);
            v[1] = DESC(t11 + tmp2, sh);
            v[6] = DESC(t11 - tmp2, sh);
            v[2] = DESC(t12 + tmp1, sh);
            v[5] = DESC(t12 - tmp1, sh);
            v[3] = DESC(t13 + tmp0, sh);
            v[4] = DESC(t13 - tmp0, sh);
        }
        for (int i = 0; i < 8; i++) o[i] = (int16_t)(v[i] < -128 ? -128 : v[i] > 127 ? 127 : v[i]);
    }
}

/* An 8x8 block's IDCT, of `nnz` coefficients: the rows whose bits are set in
 * `out_rows`. The products fit in 32 bits (coefficients within +-0x400, the table's 16 bits, eight
 * of them); the first pass visits only the coefficients there are (a block
 * has a handful), the second only over the rows the first filled. */
static void block_out(const int32_t* cv, const uint8_t* nz, int nnz, int16_t* blk, unsigned out_rows) {
    if (scale_is_std && nnz > 2) {
        int32_t c[64];
        memset(c, 0, sizeof c);
        for (int i = 0; i < nnz; i++) c[nz[i]] = cv[i];
        idct_fast(c, blk, out_rows);
        return;
    }
    if (nnz <= 1 && (!nnz || !nz[0])) { /* of one colour */
        const int a = nnz ? (cv[0] * scale[0] + 0x8000) >> 16 : 0, v = clamp8s((a * scale[0] + 0x8000) >> 16);
        for (int i = 0; i < 64; i++) blk[i] = (int16_t)v;
        return;
    }
    /* t[x + 8y] = sum_z c[y + 8z] * scale[x + 8z]: only the rows y with a
     * coefficient in them */
    int32_t t[64];
    uint8_t rl[8]; /* the rows filled, in order (no ctz: a library call without Zbb) */
    int nr = 0;
    unsigned rows = 0;
    for (int i = 0; i < nnz; i++) {
        const int y = nz[i] & 7, z = nz[i] >> 3;
        int32_t* a = &t[y * 8];
        if (!(rows >> y & 1)) {
            rows |= 1u << y;
            rl[nr++] = (uint8_t)y;
            memset(a, 0, 32);
        }
        const int32_t v = cv[i];
        const int16_t* sr = &scale[z * 8];
        for (int x = 0; x < 8; x++) a[x] += v * sr[x];
    }
    for (int j = 0; j < nr; j++) {
        int32_t* a = &t[rl[j] * 8];
        for (int x = 0; x < 8; x++) a[x] = (a[x] + 0x8000) >> 16;
    }
    /* out[x + 8y] = sum_z t[y + 8z] * scale[x + 8z], z over those rows */
    for (int y = 0; y < 8; y++) {
        if (!(out_rows >> y & 1)) continue;
        int32_t s8[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        for (int j = 0; j < nr; j++) {
            const int z = rl[j];
            const int32_t v = t[y + z * 8];
            if (!v) continue;
            const int16_t* sr = &scale[z * 8];
            for (int x = 0; x < 8; x++) s8[x] += v * sr[x];
        }
        for (int x = 0; x < 8; x++) {
            const int v = (s8[x] + 0x8000) >> 16;
            blk[x + y * 8] = (int16_t)(v < -128 ? -128 : v > 127 ? 127 : v);
        }
    }
}

/* one block of a decode command: run-length to coefficients, then the IDCT */
static int rl_block(int16_t* blk, const uint8_t* qt) {
    int32_t cv[64]; /* the coefficients there are: values and positions (k only grows: no repeats) */
    uint8_t nz[64];
    int nnz = 0;
    uint16_t n;
    do {
        if ((in_pos >> 1) >= in_len) return 0;
        n = in_half();
    } while (n == 0xFE00); /* padding */
    const int q = n >> 10;
    int k = 0;
    int val = q ? s10(n) * qt[0] : s10(n) * 2;
    for (;;) {
        if (val < -0x400) val = -0x400;
        if (val > 0x3FF) val = 0x3FF;
        if (val) {
            cv[nnz] = val;
            nz[nnz++] = (uint8_t)(q ? zagzig[k] : k);
        }
        n = in_half();
        k += (n >> 10) + 1;
        if (k > 63) break;
        val = q ? (s10(n) * qt[k] * q + 4) / 8 : s10(n) * 2;
    }
    block_out(cv, nz, nnz, blk, 0xFF);
    return 1;
}

/* a colour's five bits, (clamp(v, -128, 127) + 128) >> 3, at v + C5_MID: the luma and what the chroma adds, which is up to
 * 227 for blue */
#define C5_MID 384
static uint8_t c5[2 * C5_MID];
static void c5_table(void) {
    if (!c5[2 * C5_MID - 1]) for (int v = -C5_MID; v < C5_MID; v++) c5[v + C5_MID] = (uint8_t)((clamp8s(v) + 128) >> 3);
}

/* the next macroblock into out_mb; 0 when the input is used up */
static int decode_mb(void) {
    const int d = depth();
    const int sgn = (cmd >> 26) & 1, b15 = (cmd >> 25) & 1;
    out_len = out_pos = 0;
    if (d <= 1) { /* grey: one Y block */
        int16_t y[64];
        if (!rl_block(y, qt_y)) return 0;
        if (d == 1) {
            uint8_t* o = (uint8_t*)out_mb;
            for (int i = 0; i < 64; i++) o[i] = (uint8_t)(sgn ? y[i] : y[i] + 128);
            out_len = 16;
        } else {
            uint8_t* o = (uint8_t*)out_mb;
            for (int i = 0; i < 64; i += 2) {
                const int a = (sgn ? y[i] : y[i] + 128) >> 4, b = (sgn ? y[i + 1] : y[i + 1] + 128) >> 4;
                o[i / 2] = (uint8_t)((a & 15) | (b << 4));
            }
            out_len = 8;
        }
        return 1;
    }
    int16_t cr[64], cb[64], yb[4][64];
    if (!rl_block(cr, qt_uv) || !rl_block(cb, qt_uv)) return 0;
    for (int i = 0; i < 4; i++)
        if (!rl_block(yb[i], qt_y)) return 0;
    uint8_t* o8 = (uint8_t*)out_mb;
    uint16_t* o16 = (uint16_t*)out_mb;
    if (d == 3 && !sgn) { /* 15-bit, unsigned (the movies): the chroma once per 2x2, clamps from a table */
        c5_table();
        const uint16_t top = (uint16_t)(b15 << 15);
        for (int by = 0; by < 2; by++)
            for (int bx = 0; bx < 2; bx++) {
                const int16_t* Yb = yb[bx + by * 2];
                for (int cy = 0; cy < 4; cy++)
                    for (int cx = 0; cx < 4; cx++) {
                        const int ci = (bx * 4 + cx) + (by * 4 + cy) * 8;
                        const int R = cr[ci], B = cb[ci];
                        const int r = ((1436 * R) >> 10) + C5_MID, g = ((-352 * B - 731 * R) >> 10) + C5_MID,
                                  b = ((1815 * B) >> 10) + C5_MID;
                        for (int dy = 0; dy < 2; dy++) {
                            const int16_t* yr = &Yb[(cy * 2 + dy) * 8 + cx * 2];
                            uint16_t* o = &o16[(by * 8 + cy * 2 + dy) * 16 + bx * 8 + cx * 2];
                            for (int dx = 0; dx < 2; dx++) {
                                const int Y = yr[dx];
                                o[dx] = (uint16_t)(c5[Y + r] | (c5[Y + g] << 5) | (c5[Y + b] << 10) | top);
                            }
                        }
                    }
            }
        out_len = 128;
        return 1;
    }
    for (int py = 0; py < 16; py++)
        for (int px = 0; px < 16; px++) {
            const int ci = (px >> 1) + (py >> 1) * 8;
            const int R = cr[ci], B = cb[ci];
            /* 1.402 R, -0.3437 B - 0.7143 R, 1.772 B, in 1/1024 */
            const int r = (1436 * R) >> 10, g = (-352 * B - 731 * R) >> 10, b = (1815 * B) >> 10;
            const int Y = yb[(px >> 3) + (py >> 3) * 2][(px & 7) + (py & 7) * 8];
            int rr = clamp8s(Y + r), gg = clamp8s(Y + g), bb = clamp8s(Y + b);
            if (!sgn) rr += 128, gg += 128, bb += 128;
            const int p = px + py * 16;
            if (d == 2) {
                o8[p * 3] = (uint8_t)rr;
                o8[p * 3 + 1] = (uint8_t)gg;
                o8[p * 3 + 2] = (uint8_t)bb;
            } else {
                o16[p] = (uint16_t)(((rr & 0xFF) >> 3) | (((gg & 0xFF) >> 3) << 5) | (((bb & 0xFF) >> 3) << 10) |
                                    (b15 << 15));
            }
        }
    out_len = d == 2 ? 192 : 128;
    return 1;
}

/* a decode is done once its last macroblock is out and only padding is
 * left of its input */
static void check_done(void) {
    if (cmd_kind != 1 || in_need || out_pos < out_len) return;
    while ((in_pos >> 1) < in_len) {
        const uint32_t w = in_buf[in_pos >> 1];
        if (((in_pos & 1) ? (w >> 16) : (w & 0xFFFF)) != 0xFE00) return;
        in_pos++;
    }
    cmd_kind = 0;
}

/* the next output word, decoding as needed; 0 when there is none */
static int out_word(uint32_t* w) {
    if (out_pos >= out_len) {
        if (cmd_kind != 1 || in_need || !decode_mb()) {
            check_done();
            return 0;
        }
    }
    *w = out_mb[out_pos++];
    if (out_pos >= out_len) check_done();
    return 1;
}

/* ---- commands ---- */
static void command_done(void) {
    cmd_kind = 0;
    in_need = 0;
}

static void param_word(uint32_t v) {
    switch (cmd_kind) {
    case 1:
        if (in_len < IN_WORDS && in_buf) in_buf[in_len++] = v;
        if (--in_need == 0) {
            in_pos = 0;
            out_len = out_pos = 0;
        }
        break;
    case 2: { /* quant tables: 64 luma bytes, then 64 chroma (bit 0) */
        for (int i = 0; i < 4; i++, param_n++) {
            const uint8_t b = (uint8_t)(v >> (8 * i));
            if (param_n < 64) qt_y[param_n] = b;
            else qt_uv[param_n - 64] = b;
        }
        if (--in_need == 0) command_done();
        break;
    }
    case 3: /* scale table: 64 halfwords */
        scale[param_n++] = (int16_t)v;
        scale[param_n++] = (int16_t)(v >> 16);
        if (--in_need == 0) {
            command_done();
            scale_is_std = scale_standard();
        }
        break;
    default: break;
    }
}

static void mdec_word(uint32_t v) {
    if (in_need) {
        param_word(v);
        return;
    }
    cmd = v;
    param_n = 0;
    RT_TRACE("mdec: command %08X", (unsigned)v);
    switch (v >> 29) {
    case 1:
        cmd_kind = 1;
        in_len = in_pos = 0;
        out_len = out_pos = 0;
        in_need = v & 0xFFFF;
        if (!in_need) cmd_kind = 0;
        break;
    case 2:
        cmd_kind = 2;
        in_need = (v & 1) ? 32 : 16;
        break;
    case 3:
        cmd_kind = 3;
        in_need = 32;
        break;
    default: cmd_kind = 0; break; /* no function */
    }
}

void mdec_write(uint32_t reg, uint32_t v) {
    if (reg == 0) {
        mdec_word(v);
        mdec_pump(-1);
        return;
    }
    if (v & 0x80000000u) { /* reset */
        cmd_kind = 0;
        in_need = 0;
        in_len = in_pos = 0;
        out_len = out_pos = 0;
        xin.on = xout.on = 0;
    }
    ctrl = v & 0x60000000u;
    RT_TRACE("mdec: control %08X", (unsigned)v);
}

uint32_t mdec_read(uint32_t reg) {
    if (reg == 0) {
        uint32_t w;
        return out_word(&w) ? w : 0;
    }
    uint32_t s = 0;
    const int have_out = out_pos < out_len || (cmd_kind == 1 && !in_need && (in_pos >> 1) < in_len);
    if (!have_out) s |= 1u << 31;
    if (cmd_kind) s |= 1u << 29;
    if (in_need && (ctrl & 0x40000000u)) s |= 1u << 28;
    if (have_out && (ctrl & 0x20000000u)) s |= 1u << 27;
    s |= ((cmd >> 25) & 0xF) << 23;
    s |= 4u << 16;
    s |= (in_need ? in_need - 1 : 0xFFFF) & 0xFFFF;
    return s;
}

/* ---- DMA ----
 * Both directions wait as the hardware's do: DMA0 until the MDEC takes its
 * words (not while a decode's output is still to be read), DMA1 until the
 * macroblocks are there. mdec_pump moves whatever can move and completes
 * the transfers that are through. */

static int can_take(void) { return !(cmd_kind == 1 && !in_need); }

/* finished: the channel to complete now, other than `self` (which the
 * caller's dma_start completes when its start returns 1) */
static int mdec_pump(int self) {
    int self_done = 0;
    for (int moved = 1; moved;) {
        moved = 0;
        while (xin.on && xin.done < xin.words && can_take()) {
            mdec_word(LW(0x80000000u | ((xin.addr + 4 * xin.done) & 0x1FFFFCu)));
            xin.done++;
            moved = 1;
        }
        if (xin.on && xin.done == xin.words) {
            xin.on = 0;
            RT_TRACE("mdec: dma0 done (%u words)", (unsigned)xin.words);
            if (self == 0) self_done = 1;
            else hw_dma_finish(0);
        }
        uint32_t w;
        if (xout.on && xout.done < xout.words) /* (lists' packets there walked first) */
            gpu_list_sync_ram(xout.addr + 4 * xout.done, 4 * (xout.words - xout.done));
        while (xout.on && xout.done < xout.words && out_word(&w)) {
            SW(0x80000000u | ((xout.addr + 4 * xout.done) & 0x1FFFFCu), w);
            xout.done++;
            moved = 1;
        }
        if (xout.on && xout.done == xout.words) {
            xout.on = 0;
            RT_TRACE("mdec: dma1 done (%u words)", (unsigned)xout.words);
            if (self == 1) self_done = 1;
            else hw_dma_finish(1);
        }
    }
    return self_done;
}

/* DMA0: words from RAM into the MDEC; 1 when done now */
int mdec_dma_in(uint32_t addr, uint32_t words) {
    xin = (Xfer){1, addr, words, 0};
    return mdec_pump(0);
}

/* DMA1: words from the MDEC into RAM; 1 when done now */
int mdec_dma_out(uint32_t addr, uint32_t words) {
    xout = (Xfer){1, addr, words, 0};
    return mdec_pump(1);
}

/* ---- the native movie player (rt_movie.c) ----
 * A frame's bitstream straight to pixels: 8x8 blocks of variable-length codes
 * (psx-spx, "MDEC", the .BS versions 2 and 3; the codes are MPEG-1's, ISO
 * 11172-2, table B.14), with the quantization and scale tables the player has
 * uploaded. The macroblocks come one at a time, column by column; of each only
 * the rows that are shown. */
typedef struct { uint8_t code, len, run, level; } Code; /* (the longest have no more than 5 bits after their zeros; no sign) */
static const Code codes[111] = {
    {0x03, 2, 0, 1}, {0x03, 3, 1, 1}, {0x04, 4, 0, 2}, {0x05, 4, 2, 1}, {0x05, 5, 0, 3}, {0x07, 5, 3, 1}, {0x06, 5, 4, 1},
    {0x06, 6, 1, 2}, {0x07, 6, 5, 1}, {0x05, 6, 6, 1}, {0x04, 6, 7, 1}, {0x06, 7, 0, 4}, {0x04, 7, 2, 2}, {0x07, 7, 8, 1},
    {0x05, 7, 9, 1}, {0x26, 8, 0, 5}, {0x21, 8, 0, 6}, {0x25, 8, 1, 3}, {0x24, 8, 3, 2}, {0x27, 8, 10, 1}, {0x23, 8, 11, 1},
    {0x22, 8, 12, 1}, {0x20, 8, 13, 1}, {0x0A, 10, 0, 7}, {0x0C, 10, 1, 4}, {0x0B, 10, 2, 3}, {0x0F, 10, 4, 2}, {0x09, 10, 5, 2},
    {0x0E, 10, 14, 1}, {0x0D, 10, 15, 1}, {0x08, 10, 16, 1}, {0x1D, 12, 0, 8}, {0x18, 12, 0, 9}, {0x13, 12, 0, 10}, {0x10, 12, 0, 11},
    {0x1B, 12, 1, 5}, {0x14, 12, 2, 4}, {0x1C, 12, 3, 3}, {0x12, 12, 4, 3}, {0x1E, 12, 6, 2}, {0x15, 12, 7, 2}, {0x11, 12, 8, 2},
    {0x1F, 12, 17, 1}, {0x1A, 12, 18, 1}, {0x19, 12, 19, 1}, {0x17, 12, 20, 1}, {0x16, 12, 21, 1}, {0x1A, 13, 0, 12}, {0x19, 13, 0, 13},
    {0x18, 13, 0, 14}, {0x17, 13, 0, 15}, {0x16, 13, 1, 6}, {0x15, 13, 1, 7}, {0x14, 13, 2, 5}, {0x13, 13, 3, 4}, {0x12, 13, 5, 3},
    {0x11, 13, 9, 2}, {0x10, 13, 10, 2}, {0x1F, 13, 22, 1}, {0x1E, 13, 23, 1}, {0x1D, 13, 24, 1}, {0x1C, 13, 25, 1}, {0x1B, 13, 26, 1},
    {0x1F, 14, 0, 16}, {0x1E, 14, 0, 17}, {0x1D, 14, 0, 18}, {0x1C, 14, 0, 19}, {0x1B, 14, 0, 20}, {0x1A, 14, 0, 21}, {0x19, 14, 0, 22},
    {0x18, 14, 0, 23}, {0x17, 14, 0, 24}, {0x16, 14, 0, 25}, {0x15, 14, 0, 26}, {0x14, 14, 0, 27}, {0x13, 14, 0, 28}, {0x12, 14, 0, 29},
    {0x11, 14, 0, 30}, {0x10, 14, 0, 31}, {0x18, 15, 0, 32}, {0x17, 15, 0, 33}, {0x16, 15, 0, 34}, {0x15, 15, 0, 35}, {0x14, 15, 0, 36},
    {0x13, 15, 0, 37}, {0x12, 15, 0, 38}, {0x11, 15, 0, 39}, {0x10, 15, 0, 40}, {0x1F, 15, 1, 8}, {0x1E, 15, 1, 9}, {0x1D, 15, 1, 10},
    {0x1C, 15, 1, 11}, {0x1B, 15, 1, 12}, {0x1A, 15, 1, 13}, {0x19, 15, 1, 14}, {0x13, 16, 1, 15}, {0x12, 16, 1, 16}, {0x11, 16, 1, 17},
    {0x10, 16, 1, 18}, {0x14, 16, 6, 3}, {0x1A, 16, 11, 2}, {0x19, 16, 12, 2}, {0x18, 16, 13, 2}, {0x17, 16, 14, 2}, {0x16, 16, 15, 2},
    {0x15, 16, 16, 2}, {0x1F, 16, 27, 1}, {0x1E, 16, 28, 1}, {0x1D, 16, 29, 1}, {0x1C, 16, 30, 1}, {0x1B, 16, 31, 1},
};
/* by the next 9 bits, a code of up to 8 and its sign: level << 16 | run << 8 | length. The end of a block is a run past
 * its last coefficient; length 0: a longer code, or a value as it is */
#define RUN_END 64
static int32_t vlc_short[512];
static uint8_t vlc_long[1024]; /* by bits 6 to 15, the first six being 0: its place in codes + 1 */
static uint8_t dc_len[2][256]; /* version 3: chroma, luma: length << 4 | the size of the difference; 0: the frame's end */

static struct {
    const uint16_t *at, *end;
    uint32_t win; /* the next bits, from the top */
    int left;     /* how many */
    int v3, dc[3];
    int32_t mul[2][64]; /* chroma, luma: the table times the frame's scale */
} bs;

static void vlc_tables(void) {
    static const uint8_t dc_codes[2][9][2] = {
        {{2, 0}, {2, 1}, {2, 2}, {3, 6}, {4, 14}, {5, 30}, {6, 62}, {7, 126}, {8, 254}},
        {{3, 4}, {2, 0}, {2, 1}, {3, 5}, {3, 6}, {4, 14}, {5, 30}, {6, 62}, {7, 126}}};
    if (vlc_short[511]) return;
    for (int i = 0; i < 128; i++) vlc_short[256 + i] = RUN_END << 8 | 2; /* 10 */
    for (int c = 0; c < 111; c++) {
        const Code* k = &codes[c];
        if (k->len > 8) {
            const int free_bits = 16 - k->len;
            for (int i = 0; i < 1 << free_bits; i++) vlc_long[(k->code << free_bits | i) & 1023] = (uint8_t)(c + 1);
            continue;
        }
        const int free_bits = 8 - k->len;
        for (int neg = 0; neg < 2; neg++)
            for (int i = 0; i < 1 << free_bits; i++)
                vlc_short[(k->code << 1 | neg) << free_bits | i] =
                    (int32_t)((uint32_t)(neg ? -k->level : k->level) << 16) | k->run << 8 | (k->len + 1);
    }
    for (int t = 0; t < 2; t++)
        for (int size = 0; size < 9; size++) {
            const int len = dc_codes[t][size][0], free_bits = 8 - len;
            for (int i = 0; i < 1 << free_bits; i++)
                dc_len[t][dc_codes[t][size][1] << free_bits | i] = (uint8_t)(len << 4 | size);
        }
}

/* 0: not a frame of the kinds there are */
int mdec_native_begin(const uint16_t* data, uint32_t bytes) {
    const int q = data[2], version = data[3];
    if (bytes < 10 || data[1] != 0x3800 || q < 1 || q > 63 || version < 2 || version > 3) return 0;
    vlc_tables();
    c5_table();
    bs.at = data + 4;
    bs.end = data + bytes / 2;
    bs.win = 0;
    bs.left = 0;
    bs.v3 = version == 3;
    bs.dc[0] = bs.dc[1] = bs.dc[2] = 0;
    for (int k = 0; k < 64; k++) {
        bs.mul[0][k] = k ? qt_uv[k] * q : qt_uv[0] * 8; /* (the first is not scaled) */
        bs.mul[1][k] = k ? qt_y[k] * q : qt_y[0] * 8;
    }
    return 1;
}

/* the next block's coefficients (dequantized) and their places; -1: the frame's end, or no code */
static int vlc_block(int kind, int32_t* cv, uint8_t* nz) {
    const int32_t* const mul = bs.mul[kind == 2];
    const uint16_t* at = bs.at;
    uint32_t win = bs.win;
    int left = bs.left, k = 0, n = 0, level;
/* (17 bits at least, the longest code with its sign: that is two halfwords if nothing is left) */
#define FILL() while (left <= 16) { win |= (uint32_t)(at < bs.end ? *at++ : 0) << (16 - left); left += 16; }
#define DROP(b) (win <<= (b), left -= (b))
    FILL();
    if (bs.v3) { /* the difference to the last one of its kind, in fours */
        const int e = dc_len[kind == 2][win >> 24], len = e >> 4, size = e & 15;
        if (!e) return -1;
        DROP(len);
        if (size) {
            const int d = (int)(win >> (32 - size));
            bs.dc[kind] += (d >> (size - 1) ? d : d - (1 << size) + 1) * 4;
            DROP(size);
        }
        level = s10((uint32_t)bs.dc[kind]);
    } else {
        level = s10(win >> 22);
        if (level == 0x1FF) return -1;
        DROP(10);
    }
    for (;;) {
        const int p = level * mul[k];
        const int val = (k ? p + 4 : p) / 8;
        if (val) {
            cv[n] = val < -0x400 ? -0x400 : val > 0x3FF ? 0x3FF : val;
            nz[n++] = zagzig[k];
        }
        FILL();
        const int32_t e = vlc_short[win >> 23];
        int len = e & 0xFF, run = e >> 8 & 0xFF;
        level = e >> 16;
        if (!len) {
            if (win >> 26) { /* 000001: the run and the level as they are */
                DROP(6);
                FILL();
                run = (int)(win >> 26);
                level = s10(win >> 16);
                len = 16;
            } else {
                const int c = vlc_long[win >> 16 & 1023];
                if (!c) return -1;
                len = codes[c - 1].len;
                run = codes[c - 1].run;
                level = win >> (31 - len) & 1 ? -codes[c - 1].level : codes[c - 1].level;
                len++;
            }
        }
        DROP(len);
        k += run + 1;
        if (k > 63) break;
    }
    bs.at = at;
    bs.win = win;
    bs.left = left;
    return n;
}

/* The next macroblock: the rows whose bits are set in `rows`, one after the other, as 15-bit pixels (0: it is only passed
 * over). Returns 0 when there is none */
int mdec_native_mb(uint16_t* px, unsigned rows) {
    int16_t blk[6][64];
    const unsigned need[6] = {0, 0, rows & 0xFF, rows & 0xFF, rows >> 8, rows >> 8};
    unsigned chroma = 0;
    for (int y = 0; y < 16; y++)
        if (rows >> y & 1) chroma |= 1u << (y >> 1);
    for (int b = 0; b < 6; b++) {
        int32_t cv[64];
        uint8_t nz[64];
        const int n = vlc_block(b < 2 ? b : 2, cv, nz);
        if (n < 0) {
            bs.at = bs.end; /* (nothing more of this frame) */
            bs.win = 0;
            bs.left = 0;
            return 0;
        }
        const unsigned r = b < 2 ? chroma : need[b];
        if (r) block_out(cv, nz, n, blk[b], r);
    }
    int16_t cr[8], cg[8], cb[8]; /* what the chroma adds, at its place in c5 */
    int have = -1;
    for (int y = 0; y < 16; y++) {
        if (!(rows >> y & 1)) continue;
        if (have != y >> 1) {
            have = y >> 1;
            const int16_t *R = &blk[0][have * 8], *B = &blk[1][have * 8];
            for (int x = 0; x < 8; x++) {
                cr[x] = (int16_t)(((1436 * R[x]) >> 10) + C5_MID);
                cg[x] = (int16_t)(((-352 * B[x] - 731 * R[x]) >> 10) + C5_MID);
                cb[x] = (int16_t)(((1815 * B[x]) >> 10) + C5_MID);
            }
        }
        for (int half = 0; half < 2; half++) {
            const int16_t* Y = &blk[2 + (y >> 3) * 2 + half][(y & 7) * 8];
            for (int x = 0; x < 4; x++, px += 2, Y += 2) {
                const uint8_t *r = &c5[cr[half * 4 + x]], *g = &c5[cg[half * 4 + x]], *b = &c5[cb[half * 4 + x]];
                const int a = Y[0], c = Y[1];
                px[0] = (uint16_t)(r[a] | g[a] << 5 | b[a] << 10);
                px[1] = (uint16_t)(r[c] | g[c] << 5 | b[c] << 10);
            }
        }
    }
    return 1;
}
