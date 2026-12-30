/* The translator (rv.h): MIPS R3000A to RV32IMC, one pass over the executable after the other until every branch
 * reaches (the second as a rule). See rv.h for the model; here:
 *
 *  - Registers: HM. The ones without a host register live in g_cpu (BZ + 4 * r). x5 and x6 are temporaries (x5 also
 *    the link of calls into the shared stubs), C0 C1 hold host addresses of guest pointers (below).
 *  - The game's pointers are the host's (rv.h), $sp too: an access uses the register as it is. What else may be in one
 *    (null, the hardware's registers, a marked pointer) is not in [LOW, 2 * LOW): one signed branch asks that, once
 *    for a pointer and what is computed from it (S.ok), and the interpreter goes on from there (rv_interp) to the
 *    next place the code can be entered. C0 C1 hold pointers whose register is in memory, and pages of constant ones.
 *  - Constants (LUI and what follows from it) are computed here and only put into registers when something needs
 *    them there; an access to a constant address needs no check.
 *  - Code can be entered where branches, calls' returns and pointers lead (F_LABEL): there nothing is assumed.
 *  - HI and LO are computed where MFHI, MFLO read them, or stored when something else may. */
#include "rv.h"
#ifndef RV_INTERP /* (rv_in.c) */

#include <stdlib.h>
#include <string.h>

#include "rt_internal.h"
#include "rt_platform.h"

/* ---- RV32 ---- */
typedef uint16_t jc;
enum { X0 = 0, XRA = 1, HSP = 2, X5 = 5, T1 = 6, SPH = 8, BZ = 9, A0 = 10, A1 = 11, C0 = 14, C1 = 15, BUD = 26, RLOW = 27 };
#define LOW 0x40000000u
static const int8_t HM0[32] = {
    /* zero at v0 v1 */ 0, -1, 10, 11, /* a0-a3 */ 12, 13, 16, 17, /* t0-t7 */ 7, 28, 29, 30, 31, -1, -1, -1,
    /* s0-s7 */ 18, 19, 20, 21, 22, 23, 24, 25, /* t8 t9 k0 k1 */ -1, -1, -1, -1, /* gp sp fp ra */ -1, SPH, -1, 1,
};
static int8_t HMP[32]; /* where $sp is a data register: without it (it is in xsp, and SPH the stack's) */
/* The big renderer has places of its own (bench/regmap.py, from a run): what is read over GTE commands in registers C
 * keeps. Nothing goes in or out of it but through gates (gate()) that move the registers; $sp is a data register there. */
static const int8_t HM1[32] = {0, 10, 22, 8, 23, -1, -1, -1, 11, 29, 13, 28, 12, 20, 7, 21, 18, 24, 16, 31, 30, 17, -1, -1, 19, 25, -1, -1, -1, -1, -1, 1};
#define NRG 2
static const struct { uint32_t lo, hi; const int8_t* hm; } rgn[NRG] = {{0, 0, HM0}, {RV_RG1_LO, RV_RG1_HI, HM1}};
static const int8_t* HM = HM0; /* the current one's */
static int rg, plain;
static void regs_of(int region, int is_plain) {
    rg = region;
    plain = is_plain;
    HM = rg ? HM1 : plain ? HMP : HM0;
}
int rv_region(uint32_t pc) { return pc >= rgn[1].lo && pc < rgn[1].hi; }
static struct { jc *p, *end; int full, t1; /* the guest register that is in x6 too, or -1 */ } J;

static uint32_t rvc(uint32_t i) { /* the 2-byte form of an instruction, 0 without one */
    const uint32_t rd = i >> 7 & 31, f3 = i >> 12 & 7, a = i >> 15 & 31, b = i >> 20 & 31, f7 = i >> 25;
    const int32_t imm = (int32_t)i >> 20;
    const int i6 = imm >= -32 && imm < 32;
    const uint32_t ci = ((uint32_t)imm >> 5 & 1) << 12 | rd << 7 | ((uint32_t)imm & 31) << 2;
#define CR(r) ((r) >= 8 && (r) < 16)
    switch (i & 0x7F) {
    case 0x13:
        if (!rd) return 0;
        switch (f3) {
        case 0:
            if (!a) return i6 ? 0x4001 | ci : 0;
            if (!imm) return 0x8002 | rd << 7 | a << 2;
            if (rd == a && i6) return 0x0001 | ci;
            if (rd == 2 && a == 2 && !(imm & 15) && imm >= -512 && imm < 512)
                return 0x6101 | ((uint32_t)imm >> 9 & 1) << 12 | ((uint32_t)imm >> 4 & 1) << 6 | ((uint32_t)imm >> 6 & 1) << 5 |
                       ((uint32_t)imm >> 7 & 3) << 3 | ((uint32_t)imm >> 5 & 1) << 2;
            return 0;
        case 1: return rd == a && !f7 && b ? 0x0002 | rd << 7 | b << 2 : 0;
        case 5: return rd == a && CR(rd) && b && !(f7 & 0x5F) ? 0x8001 | (f7 >> 5) << 10 | (rd - 8) << 7 | b << 2 : 0;
        case 7: return rd == a && CR(rd) && i6 ? 0x8801 | ((uint32_t)imm >> 5 & 1) << 12 | (rd - 8) << 7 | ((uint32_t)imm & 31) << 2 : 0;
        }
        return 0;
    case 0x37: {
        const int32_t hi = (int32_t)i >> 12;
        return rd && rd != 2 && hi && hi >= -32 && hi < 32 ? 0x6001 | ((uint32_t)hi >> 5 & 1) << 12 | rd << 7 | ((uint32_t)hi & 31) << 2 : 0;
    }
    case 0x33: {
        if (f3 == 0 && !f7) {
            if (!rd || !a || !b) return 0;
            return rd == a ? 0x9002 | rd << 7 | b << 2 : rd == b ? 0x9002 | rd << 7 | a << 2 : 0;
        }
        const uint32_t op = f3 == 0 && f7 == 0x20 ? 0x8C01 : f7 ? 0 : f3 == 4 ? 0x8C21 : f3 == 6 ? 0x8C41 : f3 == 7 ? 0x8C61 : 0;
        if (!op || !CR(rd) || !CR(a) || !CR(b)) return 0;
        if (rd == a) return op | (rd - 8) << 7 | (b - 8) << 2;
        return rd == b && op != 0x8C01 ? op | (rd - 8) << 7 | (a - 8) << 2 : 0;
    }
    case 0x03:
        if (f3 != 2 || imm < 0 || imm & 3 || !rd) return 0;
        if (a == 2) return imm < 256 ? 0x4002 | ((uint32_t)imm >> 5 & 1) << 12 | rd << 7 | ((uint32_t)imm >> 2 & 7) << 4 | ((uint32_t)imm >> 6 & 3) << 2 : 0;
        return imm < 128 && CR(rd) && CR(a) ? 0x4000 | ((uint32_t)imm >> 3 & 7) << 10 | (a - 8) << 7 | ((uint32_t)imm >> 2 & 1) << 6 |
            ((uint32_t)imm >> 6 & 1) << 5 | (rd - 8) << 2 : 0;
    case 0x23: {
        const int32_t o = (int32_t)(i & 0xFE000000u) >> 20 | (int32_t)rd;
        if (f3 != 2 || o < 0 || o & 3) return 0;
        if (a == 2) return o < 256 ? 0xC002 | ((uint32_t)o >> 2 & 15) << 9 | ((uint32_t)o >> 6 & 3) << 7 | b << 2 : 0;
        return o < 128 && CR(b) && CR(a) ? 0xC000 | ((uint32_t)o >> 3 & 7) << 10 | (a - 8) << 7 | ((uint32_t)o >> 2 & 1) << 6 |
            ((uint32_t)o >> 6 & 1) << 5 | (b - 8) << 2 : 0;
    }
    case 0x67: return !f3 && !imm && a && rd < 2 ? (rd ? 0x9002 : 0x8002) | a << 7 : 0;
    }
    return 0;
}
static void put(jc* at, uint32_t ins) { at[0] = (jc)ins; at[1] = (jc)(ins >> 16); }
static void E4(uint32_t ins) {
    if ((ins >> 7 & 31) == T1 && (ins & 0x7F) != 0x23 && (ins & 0x7F) != 0x63) J.t1 = -1;
    if (J.end - J.p < 2) { J.full = 1; return; }
    put(J.p, ins);
    J.p += 2;
}
static void E(uint32_t ins) {
    const uint32_t c = rvc(ins);
    if (!c) { E4(ins); return; }
    if ((ins >> 7 & 31) == T1 && (ins & 0x7F) != 0x23) J.t1 = -1;
    if (J.end - J.p < 2) { J.full = 1; return; }
    *J.p++ = (jc)c;
}
static void EH(uint32_t h) { if (J.end - J.p < 2) J.full = 1; else *J.p++ = (jc)h; }

#define RT(f7, b, a, f3, d) ((uint32_t)(f7) << 25 | (uint32_t)(b) << 20 | (uint32_t)(a) << 15 | (uint32_t)(f3) << 12 | (uint32_t)(d) << 7 | 0x33)
#define IT(i, a, f3, d, op) (((uint32_t)(i) & 0xFFF) << 20 | (uint32_t)(a) << 15 | (uint32_t)(f3) << 12 | (uint32_t)(d) << 7 | (op))
#define ST(i, v, a, f3) (((uint32_t)(i) >> 5 & 0x7F) << 25 | (uint32_t)(v) << 20 | (uint32_t)(a) << 15 | (uint32_t)(f3) << 12 | ((uint32_t)(i) & 31) << 7 | 0x23)
#define ADD(d, a, b) E(RT(0, b, a, 0, d))
#define SUB(d, a, b) E(RT(32, b, a, 0, d))
#define ADDI(d, a, i) E(IT(i, a, 0, d, 0x13))
#define ANDI(d, a, i) E(IT(i, a, 7, d, 0x13))
#define ORI(d, a, i) E(IT(i, a, 6, d, 0x13))
#define XORI(d, a, i) E(IT(i, a, 4, d, 0x13))
#define SLLI(d, a, n) E(IT(n, a, 1, d, 0x13))
#define SRLI(d, a, n) E(IT(n, a, 5, d, 0x13))
#define SRAI(d, a, n) E(IT((n) | 0x400, a, 5, d, 0x13))
#define SLTIU(d, a, i) E(IT(i, a, 3, d, 0x13))
#define LUI(d, v) E(((uint32_t)(v) & 0xFFFFF000u) | (uint32_t)(d) << 7 | 0x37)
#define MV(d, a) ADDI(d, a, 0)
#define LW_(d, o, a) E(IT(o, a, 2, d, 0x03))
#define SW_(v, o, a) E(ST(o, v, a, 2))
#define JALR(d, a, i) E(IT(i, a, 0, d, 0x67))
#define FITS(v) ((int32_t)(v) >= -2048 && (int32_t)(v) < 2048)
#define HI20(v) (((uint32_t)(v) + 0x800) & 0xFFFFF000u)
#define LO12(v) ((int32_t)((uint32_t)(v) << 20) >> 20)
enum { BEQ = 0, BNE = 1, BLT = 4, BGE = 5, BLTU = 6, BGEU = 7 };
static uint32_t bt(int f3, int a, int b, int32_t o) {
    const uint32_t u = (uint32_t)o;
    return (u >> 12 & 1) << 31 | (u >> 5 & 63) << 25 | (uint32_t)b << 20 | (uint32_t)a << 15 | (uint32_t)f3 << 12 | (u >> 1 & 15) << 8 |
           (u >> 11 & 1) << 7 | 0x63;
}
static uint32_t jt(int d, int32_t o) {
    const uint32_t u = (uint32_t)o;
    return (u >> 20 & 1) << 31 | (u >> 1 & 0x3FF) << 21 | (u >> 11 & 1) << 20 | (u >> 12 & 0xFF) << 12 | (uint32_t)d << 7 | 0x6F;
}
static uint32_t cj(int32_t o) {
    const uint32_t u = (uint32_t)o;
    return 0xA001 | (u >> 11 & 1) << 12 | (u >> 4 & 1) << 11 | (u >> 8 & 3) << 9 | (u >> 10 & 1) << 8 | (u >> 6 & 1) << 7 | (u >> 7 & 1) << 6 |
           (u >> 1 & 7) << 3 | (u >> 5 & 1) << 2;
}
static uint32_t cb(int ne, int a, int32_t o) {
    const uint32_t u = (uint32_t)o;
    return (ne ? 0xE001 : 0xC001) | (u >> 8 & 1) << 12 | (u >> 3 & 3) << 10 | (uint32_t)(a - 8) << 7 | (u >> 6 & 3) << 5 | (u >> 1 & 3) << 3 |
           (u >> 5 & 1) << 2;
}
static int32_t dist(const void* to, const void* from) { return (int32_t)((intptr_t)to - (intptr_t)from); }
static void li(int d, uint32_t v) {
    if (FITS(v)) { ADDI(d, X0, v); return; }
    LUI(d, HI20(v));
    if (LO12(v)) ADDI(d, d, LO12(v));
}
static void jal_to(int d, const void* t) { E4(jt(d, dist(t, J.p))); J.t1 = -1; }

/* ---- the shared stubs ---- */
static struct {
    jc *save[NRG], *load[NRG], *cexec[NRG], *poll[NRG], *ind[NRG], *interp[NRG], *hle, *native[3], *gte[2][40], *io[8], *bad;
    void* exit;
} U;
static const struct { uint32_t w; void (*fn)(void), (*nf)(void); } gte_words[] = {
#define GW(w) {0x##w, rt_gte_w_##w, rt_gte_n_##w},
    RT_GTE_WORDS(GW)
};
_Static_assert(sizeof gte_words / sizeof gte_words[0] <= 40, "U.gte");
#define R_OFF(r) (4 * (r))
#define XSP_OFF ((int)offsetof(RvZone, xsp))
#define TMP_OFF ((int)offsetof(RvZone, tmp))
#define HI_OFF ((int)offsetof(RvZone, cpu.hi))
#define LO_OFF ((int)offsetof(RvZone, cpu.lo))
#define BUD_OFF ((int)offsetof(RvZone, cpu.budget))

static void call_c(uint32_t fn) { li(T1, fn); JALR(XRA, T1, 0); }
static void frame(int in) { /* the stub's link over a call */
    if (in) { ADDI(HSP, HSP, -16); SW_(X5, 12, HSP); }
    else { LW_(X5, 12, HSP); ADDI(HSP, HSP, 16); }
}
static void stubs(void) {
    jc* go[NRG];
    for (int m = 0; m < NRG; m++) {
        HM = rgn[m].hm;
        /* the guest's registers to g_cpu, and back (link x5; x6 kept) */
        U.save[m] = J.p;
        for (int r = 1; r < 32; r++) if (HM[r] > 0) SW_(HM[r], m && r == 29 ? XSP_OFF : R_OFF(r), BZ);
        SW_(BUD, BUD_OFF, BZ);
        JALR(X0, X5, 0);
        U.load[m] = J.p;
        for (int r = 1; r < 32; r++) if (HM[r] > 0) LW_(HM[r], m && r == 29 ? XSP_OFF : R_OFF(r), BZ);
        LW_(BUD, BUD_OFF, BZ);
        JALR(X0, X5, 0);
        /* one instruction by the interpreter: its address after the call */
        U.cexec[m] = J.p;
        frame(1);
        jal_to(X5, U.save[m]);
        LW_(X5, 12, HSP);
        E(IT(0, X5, 5, A0, 0x03)); /* LHU */
        E(IT(2, X5, 5, A1, 0x03));
        SLLI(A1, A1, 16);
        ADD(A0, A0, A1);
        call_c(CODE_FN(rv_cexec));
        jal_to(X5, U.load[m]);
        frame(0);
        JALR(X0, X5, 4);
        /* a loop's poll */
        U.poll[m] = J.p;
        frame(1);
        jal_to(X5, U.save[m]);
        call_c(CODE_FN(rt_poll));
        jal_to(X5, U.load[m]);
        frame(0);
        JALR(X0, X5, 0);
        /* on to the host address C returns */
        go[m] = J.p;
        MV(T1, A0);
        jal_to(X5, U.load[m]);
        JALR(X0, T1, 0);
    }
    /* a jump to x6: host code ($ra's kind), a guest address, or a BIOS call */
    for (int m = 0; m < NRG; m++) {
        HM = rgn[m].hm;
        U.ind[m] = J.p;
        li(X5, CODE_FN(g_rv_lo));
        SUB(X5, T1, X5);
        li(C0, (uint32_t)(g_rv_hi - g_rv_lo));
        E4(bt(BGEU, X5, C0, 8));
        E4(IT(0, T1, 0, X0, 0x67));
        for (int i = 0; i < RV_SEGS && !m; i++) {
            if (g_rv_seg[i].hi == g_rv_seg[i].lo) continue;
            li(X5, RT_PTR(g_rv_seg[i].lo));
            SUB(X5, T1, X5);
            li(C0, g_rv_seg[i].hi - g_rv_seg[i].lo);
            jc* const no = J.p;
            E4(0);
            li(C0, CODE_FN(g_rv_seg[i].map));
            ADD(C0, C0, X5);
            LW_(C0, 0, C0);
            jc* const none = J.p;
            E4(0);
            li(X5, CODE_FN(g_rv_lo));
            ADD(C0, C0, X5);
            JALR(X0, C0, 0);
            put(no, bt(BGEU, X5, C0, dist(J.p, no)));
            put(none, bt(BEQ, C0, X0, dist(J.p, none)));
        }
        ADDI(HSP, HSP, -16);
        SW_(T1, 8, HSP);
        jal_to(X5, U.save[m]);
        LW_(A0, 8, HSP);
        ADDI(HSP, HSP, 16);
        ADDI(A1, X0, m);
        call_c(CODE_FN(rv_indirect));
        jal_to(X0, go[m]);
    }
    HM = HM0;
    /* a replaced function (x6) */
    U.hle = J.p;
    ADDI(HSP, HSP, -16);
    SW_(XRA, 12, HSP);
    jal_to(X5, U.save[0]);
    JALR(XRA, T1, 0);
    jal_to(X5, U.load[0]);
    LW_(XRA, 12, HSP); /* (it may have called the game, with another $ra) */
    ADDI(HSP, HSP, 16);
    JALR(X0, XRA, 0);
    /* a decompiled function (x6): its arguments to where C has them, [1]: more than four. (Results are in the same
     * registers, and what a function has to keep C keeps too.) [2]: more than eight, up to twelve. What C may need: the
     * budget, the guest's stack */
    for (int more = 0; more < 3; more++) {
        U.native[more] = J.p;
        const int fr = more == 2 ? 32 : 16;
        ADDI(HSP, HSP, -fr);
        SW_(XRA, fr - 4, HSP);
        if (more == 2) for (int k = 0; k < 4; k++) { LW_(X5, 32 + 4 * k, SPH); SW_(X5, 4 * k, HSP); }
        SW_(SPH, R_OFF(29), BZ);
        SW_(BUD, BUD_OFF, BZ);
        MV(10, 12);
        MV(11, 13);
        MV(12, 16);
        MV(13, 17);
        if (more) for (int k = 0; k < 4; k++) LW_(14 + k, 16 + 4 * k, SPH);
        JALR(XRA, T1, 0);
        LW_(BUD, BUD_OFF, BZ);
        LW_(XRA, fr - 4, HSP);
        ADDI(HSP, HSP, fr);
        JALR(X0, XRA, 0);
    }
    /* and the way back: C calls translated code, by its address in guest RAM (rv_stamp's words are there; x6: after
     * them). Its code: the map's word for it, a map for each of the two segments one after the other */
    {
        static const uint8_t kept[] = {XRA, SPH, BZ, BUD, RLOW};
        g_rv_call = (void (*)(void))(void*)J.p;
        ADDI(HSP, HSP, -32);
        for (int k = 0; k < 5; k++) SW_(kept[k], 28 - 4 * k, HSP);
        const RvSeg *const a = &g_rv_seg[0], *const b = &g_rv_seg[1];
        li(X5, RT_PTR(a->lo) + 8);
        SUB(T1, T1, X5);
        li(X5, a->hi - a->lo);
        jc* const first = J.p;
        E4(0);
        li(X5, (CODE_FN(b->map) - CODE_FN(a->map)) - (b->lo - a->lo));
        ADD(T1, T1, X5);
        put(first, bt(BLTU, T1, X5, dist(J.p, first)));
        li(X5, CODE_FN(a->map));
        ADD(T1, T1, X5);
        LW_(T1, 0, T1);
        li(BZ, CODE_FN(&g_rv_page.z));
        li(RLOW, LOW);
        LW_(SPH, R_OFF(29), BZ);
        LW_(BUD, BUD_OFF, BZ);
        ADDI(SPH, SPH, -48); /* (the callee's: the arguments' places, twelve) */
        for (int k = 0; k < 4; k++) SW_(14 + k, 16 + 4 * k, SPH);
        for (int k = 0; k < 4; k++) { LW_(X5, 32 + 4 * k, HSP); SW_(X5, 32 + 4 * k, SPH); }
#ifdef RV_CHECK /* (what is called is the original there: t2 as C says it is, and what is in it then; include/text.h) */
        extern int32_t leftOver;
        li(X5, CODE_FN(&leftOver));
        LW_(HM0[10], 0, X5);
#endif
        MV(17, 13);
        MV(16, 12);
        MV(13, 11);
        MV(12, 10);
        li(X5, CODE_FN(g_rv_lo));
        ADD(T1, T1, X5);
#ifdef RV_SCRAMBLE /* bench: nonsense in $s0 to $s7 and $fp: does anything the C calls use what is in them? (pairs.sh) */
        ADDI(HSP, HSP, -48);
        for (int k = 0; k < 8; k++) { SW_(HM0[16 + k], 4 * k, HSP); li(HM0[16 + k], 0x5A5A0000u + k * 0x111u); }
        LW_(X5, R_OFF(30), BZ);
        SW_(X5, 32, HSP);
        li(X5, 0x5A5A0999u);
        SW_(X5, R_OFF(30), BZ);
#endif
        JALR(XRA, T1, 0);
#ifdef RV_SCRAMBLE
        for (int k = 0; k < 8; k++) LW_(HM0[16 + k], 4 * k, HSP);
        LW_(X5, 32, HSP);
        SW_(X5, R_OFF(30), BZ);
        ADDI(HSP, HSP, 48);
#endif
#ifdef RV_CHECK
        li(X5, CODE_FN(&leftOver));
        SW_(HM0[10], 0, X5);
#endif
        SW_(BUD, BUD_OFF, BZ);
        ADDI(SPH, SPH, 48);
        SW_(SPH, R_OFF(29), BZ);
        for (int k = 0; k < 5; k++) LW_(kept[k], 28 - 4 * k, HSP);
        ADDI(HSP, HSP, 32);
        JALR(X0, XRA, 0);
    }
    /* the GTE commands' functions (link $ra; the caller keeps the registers C may change) */
    for (unsigned k = 0; k < sizeof gte_words / sizeof gte_words[0]; k++)
        for (int nf = 0; nf < 2; nf++) {
            const uint32_t fn = CODE_FN(nf ? gte_words[k].nf : gte_words[k].fn);
            U.gte[nf][k] = J.p;
            LUI(X5, HI20(fn));
            JALR(X0, X5, LO12(fn));
        }
    /* the accesses by C (link $ra): LB LH LW LBU LHU, SB SH SW */
    static uint32_t (*const io_fn[8])(uint32_t, uint32_t) = {rv_io_lb, rv_io_lh, rv_io_lw, rv_io_lbu, rv_io_lhu, rv_io_sb, rv_io_sh, rv_io_sw};
    for (int k = 0; k < 8; k++) {
        U.io[k] = J.p;
        LUI(X5, HI20(CODE_FN(io_fn[k])));
        JALR(X0, X5, LO12(CODE_FN(io_fn[k])));
    }
    /* on by the interpreter from the address after the call */
    for (int m = 0; m < NRG; m++) {
        HM = rgn[m].hm;
        U.interp[m] = J.p;
        E(IT(0, X5, 5, C0, 0x03));
        E(IT(2, X5, 5, C1, 0x03));
        SLLI(C1, C1, 16);
        ADD(T1, C0, C1);
        jal_to(X5, U.save[m]);
        MV(A0, T1);
        call_c(CODE_FN(rv_interp));
        jal_to(X0, go[m]);
    }
    /* C into the code (a0), until its $ra (exit's address) */
    static const uint8_t keep[] = {1, 8, 9, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27};
    g_rv_enter = (void (*)(const void*))(void*)J.p;
    ADDI(HSP, HSP, -64);
    for (unsigned k = 0; k < sizeof keep; k++) SW_(keep[k], 4 + 4 * (int)k, HSP);
    li(BZ, CODE_FN(&g_rv_page.z));
    li(RLOW, LOW);
    LW_(X5, R_OFF(31), BZ);
    SW_(X5, 0, HSP);
    MV(T1, A0);
    jal_to(X5, U.load[0]);
    jc* const la = J.p;
    E4(0);
    E4(0);
    JALR(X0, T1, 0);
    U.exit = J.p;
    put(la, (HI20(CODE_FN(J.p)) & 0xFFFFF000u) | XRA << 7 | 0x37);
    put(la + 2, IT(LO12(CODE_FN(J.p)), XRA, 0, XRA, 0x13));
    jal_to(X5, U.save[0]);
    LW_(X5, 0, HSP);
    SW_(X5, R_OFF(31), BZ);
    for (unsigned k = 0; k < sizeof keep; k++) LW_(keep[k], 4 + 4 * (int)k, HSP);
    ADDI(HSP, HSP, 64);
    JALR(X0, XRA, 0);
    U.bad = J.p; /* a branch out of the code */
    li(T1, 0xFFFFFFFCu);
    jal_to(X0, U.ind[0]);
}

#ifdef RV_COUNT
RvStretch g_rv_gte[2000]; /* the GTE commands: start: the registers read after them */
uint32_t g_rv_ngte;
#endif
/* testing: the code in [0], [1]) is left to the interpreter */
uint32_t g_rv_interp_range[2];

/* ---- the pass ---- */
enum { F_LABEL = 1, F_PTR = 2, F_KNOWN = 4, F_FAR = 8, F_HLE = 16, F_DATA = 32, F_FACT = 64, F_IO = 128 };
typedef struct {
    uint32_t known, pend;      /* registers with a constant (the guest's); not in its place yet */
    uint32_t raw;              /* the constant is a number, whatever it looks like */
    uint32_t val[32];
    uint32_t ok;               /* registers that hold an address of memory */
    int8_t ck[2];              /* C0, C1: the host address of the pointer in that register; 32: a page of RAM (chi) */
    uint32_t chi[2];
    uint8_t last, lock;        /* the one used last; C1 holds something else */
    uint8_t hl, hrs, hrt;      /* HI LO: the function (SPECIAL's) of these two, still to be computed */
    uint8_t lo_done;           /* (LO is in its place already) */
} St;
static St S;
typedef struct {
    jc* at;
    uint8_t a, plain, hand, rg;
    uint32_t pc;
    St s;
} Cold;
#define COLD_MOST 200
static Cold* cold;
static int ncold;
typedef struct {
    jc* at;
    uint32_t t, pc;
    uint8_t type, f3, a, b; /* b: the link's register too */
} Fix;
enum { FX_B, FX_CB, FX_J, FX_CJ, FX_LI };
static Fix* fixes;
static int nfix, fix_most, nseg, passno, hand;
static const RvSeg* sg;
static uint32_t cur, prev_at; /* the instruction (a transfer, for its slot too), where it was in the last pass */
static struct { uint32_t check, cached, konst, sure, cexec, io, far; } N;

static const RvSeg* seg_of(uint32_t a) {
    for (int i = 0; i < nseg; i++)
        if (a - g_rv_seg[i].lo < g_rv_seg[i].hi - g_rv_seg[i].lo) return &g_rv_seg[i];
    return NULL;
}
static uint32_t word_at(uint32_t a) { const RvSeg* s = seg_of(a); return s ? s->w[(a - s->lo) >> 2] : 0xFFFFFFFFu; }
static uint8_t flags_at(uint32_t a) { const RvSeg* s = seg_of(a); return s ? s->fl[(a - s->lo) >> 2] : F_DATA; }

static int site_at(uint32_t pc) { return flags_at(pc) & F_PTR ? rv_ptr_site(pc) : P_NONE; } /* (rv.h) */
/* the ways into the renderer from outside: a gate each, made in the pass after it was asked for */
RvGate g_rv_gate[8];
int g_rv_ngate;
uint32_t g_rv_rg1[(RV_RG1_HI - RV_RG1_LO) / 4];
static int gates_grew;
static const uint8_t* gate_to(uint32_t t) {
    for (int i = 0; i < g_rv_ngate; i++)
        if (g_rv_gate[i].addr == t) return g_rv_lo + g_rv_gate[i].at;
    if (g_rv_ngate < 8) {
        g_rv_gate[g_rv_ngate++] = (RvGate){t, 0};
        gates_grew = 1;
    }
    return (uint8_t*)U.bad;
}
/* where a branch or call at pc to guest address t goes (this pass's, or the last one's if it is further on) */
static const uint8_t* target(uint32_t t, uint32_t pc) {
    const RvSeg* s = seg_of(t);
    if (!s || (s->fl[(t - s->lo) >> 2] & F_DATA)) return (uint8_t*)U.bad;
    if ((s->fl[(t - s->lo) >> 2] & F_HLE) && !rv_same_function(t, pc))
        for (unsigned i = 0; i < g_rv_nhle; i++)
            if (g_rv_hle[i].addr == t) return g_rv_lo + g_rv_hle[i].thunk;
    if (rv_region(t) != rv_region(pc)) return rv_region(t) ? gate_to(t) : (uint8_t*)U.bad;
    return g_rv_lo + s->map[(t - s->lo) >> 2];
}
static int32_t estimate(uint32_t t) {
    const RvSeg* s = seg_of(t);
    if (!s || (s->fl[(t - s->lo) >> 2] & F_DATA)) return dist(U.bad, J.p);
    if (s == sg && t <= cur) return dist(target(t, cur), J.p);
    if (s < sg) return dist(target(t, cur), J.p);
    /* (the code is 1.2 times the guest's: a layout close to the last one from the start) */
    return passno == 1 ? (int32_t)(t - cur) * 6 / 5 : (int32_t)(target(t, cur) - g_rv_lo) - (int32_t)prev_at;
}
static void fix(int type, int f3, int a, int b, uint32_t t) {
    if (nfix == fix_most) { J.full = 1; return; }
    fixes[nfix++] = (Fix){J.p, t, cur, (uint8_t)type, (uint8_t)f3, (uint8_t)a, (uint8_t)b};
}
#define NEAR(d, most) ((d) > -(most) && (d) < (most))
static void jump_to(int link, uint32_t t) {
    const int32_t d = estimate(t);
    const int far = (flags_at(cur) & F_FAR) != 0;
    if (!link && !far && NEAR(d, 1900)) { fix(FX_CJ, 0, 0, 0, t); EH(0); }
    else if (NEAR(d, 1000000)) { fix(FX_J, 0, 0, link, t); E4(0); }
    else { N.far++; fix(FX_LI, 0, 0, T1, t); E4(0); E4(0); JALR(link, T1, 0); }
}
static void branch_to(int f3, int a, int b, uint32_t t) {
    const int32_t d = estimate(t);
    const int far = (flags_at(cur) & F_FAR) != 0;
    if (!far && f3 <= BNE && b == X0 && CR(a) && NEAR(d, 220)) { fix(FX_CB, f3, a, b, t); EH(0); }
    else if (!far && f3 <= BNE && a == X0 && CR(b) && NEAR(d, 220)) { fix(FX_CB, f3, b, a, t); EH(0); }
    else if (!far && NEAR(d, 3700)) { fix(FX_B, f3, a, b, t); E4(0); }
    else {
        jc* const skip = J.p;
        E4(0);
        jump_to(X0, t);
        put(skip, bt(f3 ^ 1, a, b, dist(J.p, skip)));
    }
}
/* every branch's offset; 0: some do not reach (F_FAR now: another pass) */
static uint32_t nowhere;
static int resolve(void) {
    int ok = 1;
    nowhere = 0;
    for (int i = 0; i < nfix; i++) {
        const Fix* f = &fixes[i];
        const uint8_t* t = target(f->t, f->pc);
        if (t == g_rv_lo) { /* (nothing translated there) */
            RT_TRACE("branch at %08X to %08X: no code there", (unsigned)f->pc, (unsigned)f->t);
            nowhere++;
            t = (uint8_t*)U.bad;
        }
        const int32_t d = dist(t, f->at);
        const int fits = f->type == FX_B ? d >= -4096 && d < 4096 : f->type == FX_CB ? d >= -256 && d < 256 :
                         f->type == FX_CJ ? d >= -2048 && d < 2048 : f->type == FX_J ? d >= -(1 << 20) && d < 1 << 20 : 1;
        if (!fits) {
            const RvSeg* s = seg_of(f->pc);
            if (passno > 1) s->fl[(f->pc - s->lo) >> 2] |= F_FAR; /* (the first pass only guesses) */
            ok = 0;
            continue;
        }
        switch (f->type) {
        case FX_B: put(f->at, bt(f->f3, f->a, f->b, d)); break;
        case FX_CB: *f->at = (jc)cb(f->f3 == BNE, f->a, d); break;
        case FX_CJ: *f->at = (jc)cj(d); break;
        case FX_J: put(f->at, jt(f->b, d)); break;
        default:
            put(f->at, HI20(CODE_FN(t)) | (uint32_t)f->b << 7 | 0x37);
            put(f->at + 2, IT(LO12(CODE_FN(t)), f->b, 0, f->b, 0x13));
        }
    }
    return ok;
}

/* ---- what is read further on ---- */
/* (slot_done: pc is a transfer whose slot has run already) */
/* HI (2), LO (1): which of them the code from pc on may read */
static int hl_read_(uint32_t pc, int depth, int slot_done) {
    int need = 0, open = 3;
    for (int n = 0; n < 40; n++, pc += 4) {
        const uint32_t w = word_at(pc);
        uint32_t r, wr;
        const int k = rv_info(w, &r, &wr);
        if (k == K_TRAP) return need | (w >> 26 ? open : 0) | ((W_OP(w) == 0 && W_FN(w) == 12) ? open : 0);
        if (W_OP(w) == 0) {
            const uint32_t f = W_FN(w);
            if (f == 18) need |= open & 1;
            else if (f == 16) need |= open & 2;
            else if (f >= 24 && f <= 27) return need;
            else if (f == 19) open &= ~1;
            else if (f == 17) open &= ~2;
        }
        if ((open & ~need) == 0) return need;
        if (k == K_OP) continue;
        if (k == K_BRANCH || k == K_J) {
            const uint32_t s = !n && slot_done ? 0 : word_at(pc + 4);
            if (W_OP(s) == 0 && W_FN(s) == 18) need |= open & 1;
            if (W_OP(s) == 0 && W_FN(s) == 16) need |= open & 2;
            if (W_OP(s) == 0 && W_FN(s) >= 24 && W_FN(s) <= 27) return need;
            if (!depth || !seg_of(pc)) return need | open;
            need |= open & hl_read_(k == K_J ? W_JT(w, pc) : W_BT(w, pc), depth - 1, 0);
            if (k == K_J || (W_OP(w) == 4 && W_RS(w) == W_RT(w))) return need;
            pc += 4;
            continue;
        }
        /* a call, a return: LO may be read after it (the random numbers' functions multiply in one and take LO in the
         * next: whatever multiplied last), HI only in hand-written code */
        const uint32_t s = !n && slot_done ? 0 : word_at(pc + 4);
        if (W_OP(s) == 0 && W_FN(s) == 18) need |= open & 1;
        if (W_OP(s) == 0 && W_FN(s) == 16) need |= open & 2;
        return hand || (k == K_JR && W_RS(w) != 31) ? need | open : need | (open & 1);
    }
    return need | open;
}
static int hl_read(uint32_t pc, int slot_done) { return hl_read_(pc, 3, slot_done); }
/* Which registers' values may still be read, before each instruction (bits): a flow over all the code, backwards until
 * nothing changes. Compiler-made code follows the C calling convention; in hand-written code a return leads to every
 * return point of its calls. */
#define R_BIT(r) (1u << (r))
#define R_ARGS (R_BIT(4) | R_BIT(5) | R_BIT(6) | R_BIT(7))
#define R_KEPT (0x00FF0000u | R_BIT(26) | R_BIT(27) | R_BIT(28) | R_BIT(29) | R_BIT(30))
#define R_ALL (~1u)
static uint32_t* lv_mem;
static uint32_t* lv[RV_SEGS];
static uint32_t hand_ret[RV_HAND_N];
static uint32_t live_in(uint32_t pc) {
    const RvSeg* s = seg_of(pc);
    return s && !(s->fl[(pc - s->lo) >> 2] & F_DATA) ? lv[s - g_rv_seg][(pc - s->lo) >> 2] : R_ALL;
}
static int hand_of(uint32_t pc) {
    for (int i = 0; i < RV_HAND_N; i++) if (pc >= rv_hand[i][0] && pc < rv_hand[i][1]) return i;
    return -1;
}
/* after the transfer at pc and its slot */
static uint32_t live_after(uint32_t pc) {
    const uint32_t w = word_at(pc);
    uint32_t r, wr;
    const int k = rv_info(w, &r, &wr), h = hand_of(pc);
    switch (k) {
    case K_BRANCH: {
        const uint32_t t = live_in(W_BT(w, pc)), n = live_in(pc + 8);
        if (wr) return h >= 0 ? (t | n) & ~R_BIT(31) : R_ALL;
        return (W_OP(w) == 4 && W_RS(w) == W_RT(w)) ? t : t | n;
    }
    case K_J: return live_in(W_JT(w, pc));
    case K_JAL:
        if (h >= 0) return (live_in(W_JT(w, pc)) | live_in(pc + 8)) & ~R_BIT(31);
        return R_ARGS | R_KEPT;
    case K_JALR: return h >= 0 ? R_ALL : R_ARGS | R_KEPT;
    case K_JR:
        if (W_RS(w) != 31) return R_ALL;
        return (h >= 0 ? hand_ret[h] : 0) | R_KEPT | R_BIT(2) | R_BIT(3) | R_BIT(31);
    }
    return R_ALL;
}
static int load_delay(uint32_t pc);
static uint8_t* lv_done; /* per function (rv_funcs): its registers are final */
static int lv_open; /* the function depends on ones that are not */
static void lv_on(uint32_t t) {
    const int f = rv_function(t);
    if (f < 0 || !lv_done[f]) lv_open = 1;
}
static uint32_t lv_op(uint32_t pc, uint32_t r, uint32_t wr) {
    return r | (live_in(pc + 4) & ~wr) | (W_IS_LOAD(word_at(pc)) && load_delay(pc) ? wr : 0);
}
static int is_slot(const RvSeg* s, uint32_t i) { /* of a transfer, and nothing else leads there */
    uint32_t r, wr;
    if (!i || (s->fl[i] & F_LABEL) || (s->fl[i - 1] & F_DATA)) return 0;
    const int k = rv_info(s->w[i - 1], &r, &wr);
    return k != K_OP && k != K_TRAP;
}
/* once over a function, last instruction first. 0: its registers are as the ones it depends on say */
static int lv_sweep(int si, uint32_t lo, uint32_t hi) {
    const RvSeg* s = &g_rv_seg[si];
    const int h = hand_of(lo);
    struct { uint32_t i, t, sw; } back[32]; /* its branches backwards: their targets were not up to date */
    int changed = 0, nback = 0;
    lv_open = h >= 0;
    for (uint32_t pc = hi - 4; pc >= lo; pc -= 4) {
        const uint32_t i = (pc - s->lo) >> 2;
        if (s->fl[i] & F_DATA) continue;
        uint32_t r, wr, in;
        const int k = rv_info(s->w[i], &r, &wr);
        if (k == K_TRAP) in = R_ALL;
        else if (k == K_OP) {
            if (pc + 4 == hi) {
                if (is_slot(s, i)) continue; /* (liveness() does it last: nothing else depends on it) */
                lv_on(hi);
            }
            in = lv_op(pc, r, wr);
        } else {
            uint32_t sr, sw = 0;
            if (pc + 4 >= s->hi) in = R_ALL;
            else {
                rv_info(s->w[i + 1], &sr, &sw);
                in = r | sr | (live_after(pc) & ~sw);
            }
            if (k == K_BRANCH || k == K_J) {
                const uint32_t t = k == K_J ? W_JT(s->w[i], pc) : W_BT(s->w[i], pc);
                if (t < lo || t >= hi) lv_on(t);
                else if (t <= pc) {
                    if (nback == 32) lv_open = 1;
                    else { back[nback].i = i; back[nback].t = (t - s->lo) >> 2; back[nback++].sw = sw; }
                }
                if (k == K_BRANCH && pc + 8 >= hi) lv_on(pc + 8);
            }
            if (h >= 0 && (k == K_JAL || k == K_JALR || wr & R_BIT(31))) {
                const uint32_t n = hand_ret[h] | live_in(pc + 8);
                if (n != hand_ret[h]) { hand_ret[h] = n; changed = 1; }
            }
        }
        if (in != lv[si][i]) { lv[si][i] = in; changed = 1; }
    }
    if (lv_open) return changed;
    for (int b = 0; b < nback; b++)
        if (lv[si][back[b].t] & ~back[b].sw & ~lv[si][back[b].i]) return 1;
    return 0;
}
/* the last function first, each until nothing changes; then the ones that depend on others, again */
static int liveness(void) {
    int changed = 1;
#define EACH_FUNCTION(f, s, hi) \
    for (int f = RV_FUNCS_N - 1; f >= 0; f--) \
        for (const RvSeg* s = seg_of(rv_funcs[f]); s; s = NULL) \
            for (uint32_t hi = f + 1 < RV_FUNCS_N && rv_funcs[f + 1] < s->hi ? rv_funcs[f + 1] : s->hi; hi; hi = 0)
    for (int round = 0; round < 40 && changed; round++) {
        changed = 0;
        EACH_FUNCTION(f, s, hi) {
            if (lv_done[f]) continue;
            while (lv_sweep((int)(s - g_rv_seg), rv_funcs[f], hi)) {
                changed = 1;
                if (lv_open) break;
            }
            lv_done[f] = !lv_open;
        }
    }
    EACH_FUNCTION(f, s, hi) {
        const uint32_t i = (hi - 4 - s->lo) >> 2;
        uint32_t r, wr;
        if (!(s->fl[i] & F_DATA) && rv_info(s->w[i], &r, &wr) == K_OP && is_slot(s, i)) lv[s - g_rv_seg][i] = lv_op(hi - 4, r, wr);
    }
    return !changed;
}
/* (slot_done: pc is a transfer whose slot has run; what it reads itself counts) */
static uint32_t live_done(uint32_t pc) {
    uint32_t r, wr;
    rv_info(word_at(pc), &r, &wr);
    return live_after(pc) | r;
}
static int live(int r, uint32_t pc, int slot_done) { return (slot_done ? live_done(pc) : live_in(pc)) >> r & 1; }
static int slack; /* (nothing is certain: everything counts as read) */
static uint32_t out; /* the registers read after the instruction being translated */

/* ---- registers ---- */
static int off_of(int r) { return r == 29 ? XSP_OFF : R_OFF(r); }
static uint32_t konst(int r) { return S.raw >> r & 1 ? S.val[r] : rv_host(S.val[r]); }
static void mat(int r) { /* a constant to its place (x5) */
    if (HM[r] > 0) li(HM[r], konst(r));
    else if (!S.val[r]) SW_(X0, off_of(r), BZ);
    else { li(X5, konst(r)); SW_(X5, off_of(r), BZ); }
    S.pend &= ~(1u << r);
}
static int use(int r, int tmp) { /* the host register with guest register r (tmp if it has none) */
    if (!r || ((S.known >> r & 1) && !S.val[r])) return X0;
    if (HM[r] > 0) { if (S.pend >> r & 1) mat(r); return HM[r]; }
    if (S.pend >> r & 1) { li(tmp, konst(r)); return tmp; }
    if (J.t1 == r) return T1;
    LW_(tmp, off_of(r), BZ);
    if (tmp == T1) J.t1 = r;
    return tmp;
}
static int dst(int r) { return HM[r] > 0 ? HM[r] : T1; }
static void forget(int r) {
    const uint32_t m = ~(1u << r);
    S.known &= m;
    S.pend &= m;
    S.ok &= m;
    if (J.t1 == r) J.t1 = -1;
    for (int k = 0; k < 2; k++) if (S.ck[k] == r) S.ck[k] = -1;
}
static void done(int r, int h) { /* r := h (dst's, or another) */
    if (HM[r] <= 0) {
        if (out >> r & 1) SW_(h, off_of(r), BZ);
        forget(r);
        if (h == T1) J.t1 = r;
        return;
    } else if (HM[r] != h) MV(HM[r], h);
    forget(r);
}
static void hl_op(int hi, int d, int a, int b) {
    static const uint8_t f3[2][4] = {{0, 0, 4, 5}, {1, 3, 6, 7}}; /* MUL MUL DIV DIVU, MULH MULHU REM REMU */
    E(RT(1, b, a, f3[hi][S.hl - 24], d));
}
static void hl_flush(uint32_t pc, int slot_done) { /* HI and LO to their place, if the code from pc on may read them (x5, x6) */
    if (!S.hl) return;
    const int need = hl_read(pc, slot_done) & ~S.lo_done;
    if (need) {
        const int a = use(S.hrs, T1), b = use(S.hrt, X5);
        if (need & 1) { hl_op(0, need & 2 ? C0 : X5, a, b); SW_(need & 2 ? C0 : X5, LO_OFF, BZ); if (need & 2) S.ck[0] = -1; }
        if (need & 2) { hl_op(1, X5, a, b); SW_(X5, HI_OFF, BZ); }
    }
    S.hl = 0;
}
static void guard(int r, uint32_t next) { /* before r changes */
    if (S.hl && (S.hrs == r || S.hrt == r)) hl_flush(next, 0);
}
static void setk(int r, uint32_t v, int raw) {
    if (!r) return;
    forget(r);
    S.raw = (S.raw & ~(1u << r)) | (uint32_t)raw << r;
    S.known |= 1u << r;
    S.pend |= 1u << r;
    S.val[r] = v;
}
static void finish(uint32_t pc, int slot_done) { /* everything the code from pc on may read to its place */
    hl_flush(pc, slot_done); /* (first: a factor can be a constant that nothing else reads any more) */
    for (uint32_t m = S.pend; m; m &= m - 1) {
        const int r = __builtin_ctz(m);
        if (live(r, pc, slot_done)) mat(r);
        else S.known &= ~(1u << r);
    }
    S.pend = 0;
}
static void reset(void) {
    const uint8_t lock = S.lock;
    S.known = S.pend = S.ok = 0;
    J.t1 = -1;
    S.ck[0] = S.ck[1] = -1;
    S.hl = 0;
    S.lock = lock;
}

/* ---- out of the way: the pointers that are not to memory ---- */
static void cold_flush(int over) {
    if (!ncold) return;
    jc* const j = J.p;
    if (over) E4(0);
    const St keep = S;
    const int plain_ = plain, hand_ = hand, rg_ = rg;
    for (int i = 0; i < ncold; i++) {
        Cold* c = &cold[i];
        const int32_t d = dist(J.p, c->at);
        if (d >= 4096) { J.full = 1; break; }
        put(c->at, bt(BLT, c->a, RLOW, d));
        S = c->s;
        hand = c->hand;
        regs_of(c->rg, c->plain);
        for (uint32_t m = S.pend; m; m &= m - 1) mat(__builtin_ctz(m));
        if (S.hl) {
            /* (as hl_flush, by x5 x6 alone: C0 may be the other pointer) */
            const int need = hl_read(c->pc, 0) & ~S.lo_done;
            if (need & 1) { const int a = use(S.hrs, T1), b = use(S.hrt, X5); hl_op(0, X5, a, b); SW_(X5, LO_OFF, BZ); }
            if (need & 2) { const int a = use(S.hrs, T1), b = use(S.hrt, X5); hl_op(1, X5, a, b); SW_(X5, HI_OFF, BZ); }
        }
        jal_to(X5, U.interp[rg]);
        EH(c->pc & 0xFFFF);
        EH(c->pc >> 16);
    }
    J.t1 = -1;
    S = keep;
    hand = hand_;
    regs_of(rg_, plain_);
    ncold = 0;
    if (over && !J.full) put(j, jt(X0, dist(J.p, j)));
}

/* ---- accesses ---- */
static void cexec(uint32_t pc) { /* the interpreter does this one */
    uint32_t r, w;
    N.cexec++;
    for (uint32_t m = S.pend; m; m &= m - 1) mat(__builtin_ctz(m));
    if (S.hl) hl_flush(pc, 0);
    if (S.lock) SW_(C1, TMP_OFF, BZ);
    jal_to(X5, U.cexec[rg]);
    EH(pc & 0xFFFF);
    EH(pc >> 16);
    if (S.lock) LW_(C1, TMP_OFF, BZ);
    S.ck[0] = S.ck[1] = -1;
    rv_info(word_at(pc), &r, &w);
    for (; w; w &= w - 1) forget(__builtin_ctz(w));
}
static int cache(void) { /* C0 or C1 for another pointer */
    const int k = S.lock ? 0 : S.ck[0] < 0 ? 0 : S.ck[1] < 0 ? 1 : !S.last;
    S.last = (uint8_t)k;
    S.ck[k] = -1;
    return k;
}
#define CREG(k) ((k) ? C1 : C0)
/* the host address of an access at pc, base rs + imm: a register, and *off. -1: the interpreter's */
static int place(uint32_t pc, int rs, int32_t imm, int* off) {
    if (!rs || S.known >> rs & 1) {
        const uint32_t ea = (rs ? S.val[rs] : 0) + (uint32_t)imm, p = ea & 0x1FFFFFFFu;
        if (p - 0x1F800000u < SCRATCH_SIZE) { *off = RV_SCRATCH_OFF + (int)(p - 0x1F800000u); N.konst++; return BZ; }
        if (p >= 0x800000u) return -1;
        const uint32_t h = CODE_FN(g_ram) + (p & (RAM_SIZE - 1)), hi = HI20(h);
        N.konst++;
        *off = LO12(h);
        for (int k = 0; k < 2; k++)
            if (S.ck[k] == 32 && S.chi[k] == hi) { S.last = (uint8_t)k; return CREG(k); }
        const int k = cache();
        LUI(CREG(k), hi);
        S.ck[k] = 32;
        S.chi[k] = hi;
        return CREG(k);
    }
    int k = S.ck[0] == rs ? 0 : S.ck[1] == rs ? 1 : -1, base;
    if (k >= 0) { N.cached++; S.last = (uint8_t)k; base = CREG(k); }
    else {
        const int marked = site_at(pc) == P_MARKED;
        base = HM[rs];
        if (base <= 0 || marked) { /* (a copy) */
            k = cache();
            base = CREG(k);
            const int h = use(rs, base);
            if (marked) { SLLI(base, h, 1); SRLI(base, base, 1); }
            else if (h != base) MV(base, h);
            S.ck[k] = (int8_t)rs;
        }
        if (marked || S.ok >> rs & 1 || (rs == 29 && !plain) || flags_at(pc) & F_KNOWN) N.sure++;
        else {
            N.check++;
            if (ncold == COLD_MOST) { J.full = 1; return -1; }
            cold[ncold++] = (Cold){.at = J.p, .a = (uint8_t)base, .plain = (uint8_t)plain, .hand = (uint8_t)hand, .rg = (uint8_t)rg, .pc = cur, .s = S};
            E4(0);
            S.ok |= 1u << rs;
        }
    }
    if (FITS(imm)) { *off = imm; return base; }
    LUI(X5, HI20(imm));
    ADD(X5, X5, base);
    *off = LO12(imm);
    return X5;
}

/* the GTE's registers: where, and how they are kept */
enum { G_W, G_H, G_HU, G_PAIR, G_ODD };
static int gte_reg(int ctl, int n, int* off) {
#define GO(f) (*off = (int)offsetof(RvZone, gte) + (int)offsetof(RtGte, f))
    if (!ctl) {
        if (n < 6) { GO(v); *off += 8 * (n >> 1) + 4 * (n & 1); return n & 1 ? G_H : G_W; }
        if (n == 6) { GO(rgbc); return G_W; }
        if (n == 7) { GO(otz); return G_HU; }
        if (n < 12) { GO(ir); *off += 2 * (n - 8); return G_H; }
        if (n < 15) { GO(sx); *off += 2 * (n - 12); return G_PAIR; }
        if (n >= 16 && n < 20) { GO(sz); *off += 2 * (n - 16); return G_HU; }
        if (n >= 20 && n < 23) { GO(rgb); *off += 4 * (n - 20); return G_W; }
        if (n >= 24 && n < 28) { GO(mac); *off += 4 * (n - 24); return G_W; }
        return G_ODD;
    }
    if (n < 4) { GO(rt); *off += 4 * n; return G_W; }
    if (n == 4) { GO(rt[2][2]); return G_H; }
    if (n < 8) { GO(tr); *off += 4 * (n - 5); return G_W; }
    if (n < 12) { GO(llm); *off += 4 * (n - 8); return G_W; }
    if (n == 12) { GO(llm[2][2]); return G_H; }
    if (n < 16) { GO(bk); *off += 4 * (n - 13); return G_W; }
    if (n < 20) { GO(lcm); *off += 4 * (n - 16); return G_W; }
    if (n == 20) { GO(lcm[2][2]); return G_H; }
    if (n < 24) { GO(fc); *off += 4 * (n - 21); return G_W; }
    switch (n) {
    case 24: GO(ofx); return G_W;
    case 25: GO(ofy); return G_W;
    case 26: GO(h); return G_HU;
    case 27: GO(dqa); return G_H;
    case 28: GO(dqb); return G_W;
    case 29: GO(zsf3); return G_H;
    case 30: GO(zsf4); return G_H;
    default: GO(flag); return G_W;
    }
}
#define SXY_STEP ((int)offsetof(RtGte, sy) - (int)offsetof(RtGte, sx))
_Static_assert(offsetof(RtGte, v) % 4 == 0 && offsetof(RtGte, rt) % 4 == 0 && offsetof(RtGte, llm) % 4 == 0 &&
               offsetof(RtGte, lcm) % 4 == 0, "the GTE's halfword pairs are words");
static int gte_load(int d, int ctl, int n) { /* (x5) */
    int o;
    switch (gte_reg(ctl, n, &o)) {
    case G_W: LW_(d, o, BZ); return 1;
    case G_H: E(IT(o, BZ, 1, d, 0x03)); return 1;
    case G_HU: E(IT(o, BZ, 5, d, 0x03)); return 1;
    case G_PAIR:
        E(IT(o + SXY_STEP, BZ, 5, X5, 0x03));
        SLLI(X5, X5, 16);
        E(IT(o, BZ, 5, d, 0x03));
        ADD(d, d, X5);
        return 1;
    }
    return 0;
}
static int gte_store(int v, int ctl, int n) {
    int o;
    switch (gte_reg(ctl, n, &o)) {
    case G_W: SW_(v, o, BZ); return 1;
    case G_H: case G_HU: E(ST(o, v, BZ, 1)); return 1;
    case G_PAIR:
        E(ST(o, v, BZ, 1));
        SRLI(X5, v, 16);
        E(ST(o + SXY_STEP, X5, BZ, 1));
        return 1;
    }
    return 0;
}

/* the registers of m that C may change, to their places (or back) */
static void keep_for_c(uint32_t m, int save) {
    for (int r = 1; r < 32; r++) {
        const int h = HM[r];
        if (!(m >> r & 1) || h <= 0 || !((0xF003FCE2u >> h) & 1)) continue; /* (ra t0-t2 a0-a7 t3-t6) */
        if (save) SW_(h, off_of(r), BZ);
        else LW_(h, off_of(r), BZ);
    }
}
/* the access w at pc (op: the instruction's) by C: the hardware's registers. What it does may take an interrupt, so
 * everything the interrupt's code could see is where the runtime expects it */
static void io(uint32_t pc, uint32_t w) {
    const int op = (int)W_OP(w), rs = (int)W_RS(w), rt = (int)W_RT(w), store = op >= 40;
    static const uint8_t which[12] = {0, 1, 0, 2, 3, 4, 0, 0, 5, 6, 0, 7};
    N.io++;
    if (rt && !store) guard(rt, pc + 4);
    if (store && rt && (S.pend >> rt & 1)) mat(rt); /* (before the registers are kept) */
    const uint32_t m = out & (store ? ~0u : ~R_BIT(rt));
    keep_for_c(m, 1);
    SW_(BUD, BUD_OFF, BZ);
    if (S.lock) SW_(C1, TMP_OFF, BZ);
    /* x6: the address, x5: the value (a0, a1 may be guest registers these come from) */
    if (!rs || S.known >> rs & 1) li(T1, (rs ? S.val[rs] : 0) + (uint32_t)W_IMM(w));
    else {
        const int h = use(rs, T1);
        if (FITS(W_IMM(w))) ADDI(T1, h, W_IMM(w));
        else { li(X5, (uint32_t)W_IMM(w)); ADD(T1, h, X5); }
    }
    if (store) {
        const int v = use(rt, X5);
        if (v != X5) MV(X5, v);
    }
    MV(A0, T1);
    if (store) MV(A1, X5);
    jal_to(XRA, U.io[which[op - 32]]);
    if (!store) MV(T1, A0);
    keep_for_c(m, 0);
    LW_(BUD, BUD_OFF, BZ);
    if (S.lock) LW_(C1, TMP_OFF, BZ);
    S.ck[0] = S.ck[1] = -1;
    if (store || !rt) return;
    if (HM[rt] > 0) MV(HM[rt], T1);
    done(rt, HM[rt] > 0 ? HM[rt] : T1);
}

/* ---- one instruction ---- */
#define OK(r) (S.ok >> (r) & 1 | ((r) == 29 && !plain)) /* (what is computed from an address of memory is one) */
static void move(int d, int s) {
    if (!s) { setk(d, 0, 0); return; }
    if (S.known >> s & 1) { setk(d, S.val[s], S.raw >> s & 1); return; }
    if (d == s) return;
    const uint32_t ok = OK(s);
    done(d, use(s, dst(d)));
    S.ok |= ok << d;
}
static void alu(uint32_t pc, uint32_t w) {
    const int op = (int)W_OP(w), fn = (int)W_FN(w), rs = (int)W_RS(w), rt = (int)W_RT(w), d = op ? rt : (int)W_RD(w);
    const int32_t im = W_IMM(w);
    if (!d) return;
    guard(d, cur + 4);
#define KN(r) (!(r) || S.known >> (r) & 1)
#define KV(r) ((r) ? S.val[r] : 0)
    const int sh = !op && fn < 4;
    if (op ? op == 15 || KN(rs) : KN(rt) && (sh || KN(rs))) {
        /* (what is not an address any more is made of the host's) */
        const int sum = op ? op == 15 || op == 13 || op <= 9 : fn >= 32 && fn < 36;
        if (sum) setk(d, rv_alu(w, KV(rs), KV(rt)), op == 15 ? RV_RAW_LUI(pc, w) : ((S.raw >> rs) | (op ? 0 : S.raw >> rt)) & 1);
        else setk(d, rv_alu(w, rs ? konst(rs) : 0, !op && rt ? konst(rt) : 0), 1);
        return;
    }
    if (op == 8 || op == 9) {
        if (!im) { move(d, rs); return; }
        const uint32_t ok = OK(rs);
        const int a = use(rs, T1), h = dst(d);
        if (FITS(im)) ADDI(h, a, im);
        else { li(X5, (uint32_t)im); ADD(h, a, X5); }
        done(d, h);
        S.ok |= ok << d;
        return;
    }
    const int site = op ? P_NONE : site_at(pc);
    if (!op && !sh && !site && (fn == 33 || fn == 32 || fn == 37 || fn == 38) && KN(rt) && !KV(rt)) { move(d, rs); return; }
    if (!op && !sh && !site && (fn == 33 || fn == 32 || fn == 37 || fn == 38) && KN(rs) && !KV(rs)) { move(d, rt); return; }
    int a = sh ? 0 : use(rs, T1);
    if (op) {
        const int h = dst(d);
        const uint32_t iu = w & 0xFFFF;
        switch (op) {
        case 10: case 11:
            if (FITS(im)) E(IT(im, a, op == 10 ? 2 : 3, h, 0x13));
            else { li(X5, (uint32_t)im); E(RT(0, X5, a, op == 10 ? 2 : 3, h)); }
            break;
        case 12:
            if (iu < 2048) ANDI(h, a, iu);
            else if (!(iu & (iu + 1))) { const int n = __builtin_clz(iu); SLLI(h, a, n); SRLI(h, h, n); }
            else { li(X5, iu); E(RT(0, X5, a, 7, h)); }
            break;
        default: { /* ORI XORI */
            const int f3 = op == 13 ? 6 : 4;
            if (iu < 2048) E(IT(iu, a, f3, h, 0x13));
            else { li(X5, iu); E(RT(0, X5, a, f3, h)); }
        }
        }
        done(d, h);
        return;
    }
    int b = use(rt, X5);
    const int h = dst(d);
    if (site == P_TAG_RS || site == P_TAG_RT) { /* (without the host's top byte) */
        int* const p = site == P_TAG_RS ? &a : &b;
        const int tmp = p == &a && b == X5 ? T1 : X5;
        SLLI(tmp, *p, 8);
        SRLI(tmp, tmp, 8);
        *p = tmp;
    }
    if (site == P_MIXED) { /* ((a ^ $gp) | b) ^ $gp */
        const int gp = use(28, b == X5 ? T1 : X5);
        E(RT(0, gp, a, 4, h));
        E(RT(0, b, h, 6, h));
        E(RT(0, gp, h, 4, h));
        done(d, h);
        return;
    }
    switch (fn) {
    case 0: SLLI(h, b, W_SA(w)); break;
    case 2: SRLI(h, b, W_SA(w)); break;
    case 3: SRAI(h, b, W_SA(w)); break;
    case 4: E(RT(0, a, b, 1, h)); break;
    case 6: E(RT(0, a, b, 5, h)); break;
    case 7: E(RT(32, a, b, 5, h)); break;
    case 32: case 33: ADD(h, a, b); break;
    case 34: case 35: SUB(h, a, b); break;
    case 36: E(RT(0, b, a, 7, h)); break;
    case 37: E(RT(0, b, a, 6, h)); break;
    case 38: E(RT(0, b, a, 4, h)); break;
    case 39: E(RT(0, b, a, 6, h)); XORI(h, h, -1); break;
    case 42: E(RT(0, b, a, 2, h)); break;
    default: E(RT(0, b, a, 3, h)); break;
    }
    if (site == P_POINTER) { /* (null stays null) */
        jc* const null = J.p;
        E4(0);
        LUI(X5, RV_PTR24);
        E(RT(0, X5, h, 6, h));
        put(null, bt(BEQ, h, X0, dist(J.p, null)));
    }
    const uint32_t ok = (fn == 32 || fn == 33) && !site ? OK(rs) | OK(rt) : fn == 34 || fn == 35 ? OK(rs) & !OK(rt) : 0;
    done(d, h);
    S.ok |= ok << d;
}
/* the instruction at pc (cur: it, or the transfer it is the slot of). hold: a load's value stays in x6, to be put
 * into its register by the caller (the load delay) */
static void plain_op(uint32_t pc, int hold) {
    const uint32_t w = word_at(pc);
    out = pc == cur ? live_in(pc + 4) : live_done(cur); /* (the slot of cur) */
    if (S.hl) out |= R_BIT(S.hrs) | R_BIT(S.hrt); /* (read when HI, LO are) */
    if (slack || (pc != cur && pc != cur + 4)) out = R_ALL;
    const int op = (int)W_OP(w), rs = (int)W_RS(w), rt = (int)W_RT(w), rd = (int)W_RD(w);
    int off;
    if (!w) return;
    switch (op) {
    case 0:
        switch (W_FN(w)) {
        case 24: case 25: case 26: case 27:
            S.hl = (uint8_t)W_FN(w); S.hrs = (uint8_t)rs; S.hrt = (uint8_t)rt; S.lo_done = 0;
            return;
        case 16: case 18: {
            const int hi = W_FN(w) == 16;
            if (!rd) return;
            if (S.hl && (rd == S.hrs || rd == S.hrt)) {
                /* (its operand goes: the other one now, and this one if it is read again) */
                const uint8_t op_ = S.hl;
                const int a = use(S.hrs, T1), b = use(S.hrt, X5);
                const int need = hl_read(pc + 4, 0) & ~S.lo_done;
                const int free_c = need ? CREG(S.lock ? 0 : 0) : 0;
                if (need) S.ck[0] = -1;
                if (need & 1) { hl_op(0, free_c, a, b); SW_(free_c, LO_OFF, BZ); }
                if (need & 2) { hl_op(1, free_c, a, b); SW_(free_c, HI_OFF, BZ); }
                S.hl = op_;
                const int h = dst(rd);
                hl_op(hi, h, a, b);
                S.hl = 0;
                done(rd, h);
                return;
            }
            const int h = dst(rd);
            if (S.hl) {
                const int a = use(S.hrs, T1), b = use(S.hrt, X5);
                hl_op(hi, h, a, b);
                if (!hi && !S.lo_done && (hl_read(pc + 4, 0) & 1)) { SW_(h, LO_OFF, BZ); S.lo_done = 1; }
            }
            else LW_(h, hi ? HI_OFF : LO_OFF, BZ);
            done(rd, h);
            return;
        }
        case 17: case 19: {
            hl_flush(pc, 0);
            SW_(use(rs, T1), W_FN(w) == 17 ? HI_OFF : LO_OFF, BZ);
            return;
        }
        case 12: case 13: cexec(pc); return;
        }
        { uint32_t r, wr; if (rv_info(w, &r, &wr) == K_TRAP) { cexec(pc); return; } }
        alu(pc, w);
        return;
    case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: alu(pc, w); return;
    case 32: case 33: case 35: case 36: case 37: {
        static const uint8_t f3[8] = {0, 1, 0, 2, 4, 5, 0, 0};
        if (rt && !hold) guard(rt, pc + 4);
        if (!hold && flags_at(pc) & F_IO) { io(pc, w); return; }
        const int b = place(pc, rs, W_IMM(w), &off);
        if (b < 0) { if (hold) J.full = 1; io(pc, w); return; }
        const int h = hold ? T1 : rt ? dst(rt) : X5;
        E(IT(off, b, f3[op - 32], h, 0x03));
        if (op == 35 && site_at(pc) == P_MARK) { LUI(X5, 0x80000000u); E(RT(0, X5, h, 6, h)); }
        if (rt && !hold) done(rt, h);
        return;
    }
    case 40: case 41: case 43: {
        if (flags_at(pc) & F_IO) { io(pc, w); return; }
        const int b = place(pc, rs, W_IMM(w), &off);
        if (b < 0) { io(pc, w); return; }
        int v = use(rt, T1);
        const int site = op == 43 ? site_at(pc) : P_NONE;
        if (site == P_LINK) { SLLI(T1, v, 8); SRLI(T1, T1, 8); v = T1; }
        if (site == P_MARK) {
            const int bit = v == T1 ? X5 : T1;
            if (b == bit) { cexec(pc); return; }
            LUI(bit, 0x80000000u);
            E(RT(0, bit, v, 6, T1));
            v = T1;
        }
        E(ST(off, v, b, op == 43 ? 2 : op - 40));
        return;
    }
    case 34: case 38: case 42: case 46: {
        /* LWL: the bytes from the word's start up to the address into rt's top; LWR: from the address on into its
         * bottom; SWL, SWR the same way round. A pair for the same word at once (x+3, x: unaligned_pair) */
        if (hold) { cexec(pc); J.full = 1; return; }
        const int store = op >= 42;
        if (rt && !store) guard(rt, pc + 4);
        const int b = place(pc, rs, W_IMM(w), &off);
        if (b < 0 || S.lock || (!store && HM[rt] <= 0)) { cexec(pc); return; }
        const int h = store ? use(rt, T1) : HM[rt];
        if (!store) (void)use(rt, T1);
        /* x5: the address; its low bits: how many bytes */
        ADDI(X5, b, off);
        const int other = b == C0 ? C1 : C0;
        S.ck[other == C1] = -1;
        if (store) {
            /* byte by byte, away from the address, to the word's end (SWR up, SWL down) */
            const int left = op == 42;
            if (h != T1) MV(T1, h);
            jc* const loop = J.p;
            if (left) { SRLI(other, T1, 24); E(ST(0, other, X5, 0)); SLLI(T1, T1, 8); }
            else { E(ST(0, T1, X5, 0)); SRLI(T1, T1, 8); }
            if (left) { ANDI(other, X5, 3); ADDI(X5, X5, -1); }
            else { ADDI(X5, X5, 1); ANDI(other, X5, 3); }
            E4(bt(BNE, other, X0, dist(loop, J.p)));
            return;
        }
        /* w: the word; n: 8 * the byte in it */
        ANDI(other, X5, -4);
        LW_(other, 0, other);
        SLLI(X5, X5, 3); /* (shifts take its low 5 bits) */
        if (op == 38) { /* rt = rt with its low (32 - n) bits from w >> n */
            E(RT(0, X5, other, 5, other));
            ADDI(T1, X0, -1);
            E(RT(0, X5, T1, 5, T1));
        } else { /* rt's high (n + 8) bits from w << (24 - n) */
            XORI(X5, X5, 24);
            E(RT(0, X5, other, 1, other));
            ADDI(T1, X0, -1);
            E(RT(0, X5, T1, 1, T1));
        }
        XORI(T1, T1, -1);
        E(RT(0, T1, h, 7, h));
        E(RT(0, other, h, 6, h));
        forget(rt);
        return;
    }
    case 50: {
        int o2;
        if (gte_reg(0, rt, &o2) == G_ODD) { cexec(pc); return; }
        const int b = place(pc, rs, W_IMM(w), &off);
        if (b < 0) { cexec(pc); return; }
        LW_(T1, off, b);
        gte_store(T1, 0, rt);
        return;
    }
    case 58: {
        int o2;
        if (gte_reg(0, rt, &o2) == G_ODD) { cexec(pc); return; }
        const int b = place(pc, rs, W_IMM(w), &off);
        if (b < 0) { cexec(pc); return; }
        if (b == X5) { ADDI(T1, X5, off); SW_(T1, TMP_OFF + 4, BZ); gte_load(T1, 0, rt); LW_(X5, TMP_OFF + 4, BZ); SW_(T1, 0, X5); return; }
        gte_load(T1, 0, rt);
        SW_(T1, off, b);
        return;
    }
    case 18:
        if (rs & 16) {
            const uint32_t c = w & 0x1FFFFFF;
            for (unsigned i = 0; i < sizeof gte_words / sizeof gte_words[0]; i++) {
                if (gte_words[i].w != c) continue;
#ifdef RV_COUNT
                g_rv_gte[g_rv_ngte < 2000 ? g_rv_ngte++ : 0] = (RvStretch){.pc = pc, .start = out};
#endif
                if (S.lock) SW_(C1, TMP_OFF, BZ);
                keep_for_c(out, 1);
                jal_to(XRA, U.gte[!rv_flag_live(pc)][i]);
                keep_for_c(out, 0);
                if (S.lock) LW_(C1, TMP_OFF, BZ);
                S.ck[0] = S.ck[1] = -1;
                return;
            }
            cexec(pc);
            return;
        }
        if (rs == 0 || rs == 2) {
            int o2;
            if (gte_reg(rs == 2, rd, &o2) == G_ODD) { cexec(pc); if (hold) J.full = 1; return; }
            if (!rt) return;
            if (!hold) guard(rt, pc + 4);
            const int h = hold ? T1 : dst(rt);
            gte_load(h, rs == 2, rd);
            if (!hold) done(rt, h);
            return;
        }
        if (rs == 4 || rs == 6) {
            int o2;
            if (gte_reg(rs == 6, rd, &o2) == G_ODD) { cexec(pc); return; }
            gte_store(use(rt, T1), rs == 6, rd);
            return;
        }
        cexec(pc);
        return;
    default: cexec(pc);
    }
}

/* ---- transfers ---- */
static void to(uint32_t t, int counted) { /* a jump; counted: a loop's way back (rt_poll now and then) */
    if (counted) {
        ADDI(BUD, BUD, -1);
        branch_to(BGE, BUD, X0, t);
        jal_to(X5, U.poll[rg]);
    }
    jump_to(X0, t);
}
/* the transfer at cur with its slot. 1: the code goes on after it */
static int control(void) {
    const uint32_t pc = cur, w = word_at(pc), slot = word_at(pc + 4);
    uint32_t r, wr, sr, sw;
    const int k = rv_info(w, &r, &wr), rs = (int)W_RS(w), rt = (int)W_RT(w), op = (int)W_OP(w);
    const int sk = rv_info(slot, &sr, &sw);
    if (sk != K_OP && sk != K_TRAP) { cexec(pc); return 0; } /* (a table that looks like code) */
    const int held = (sw & r) != 0;
    int two = 0;
    if (held) { /* what it looks at, before the slot changes it */
        S.ck[1] = -1;
        two = k == K_BRANCH && op <= 5 && op >= 4;
        const int a = use(rs, T1);
        if (two) E(RT(0, use(rt, X5), a, 4, C1)); /* XOR */
        else MV(C1, a);
        S.lock = 1;
    }
    plain_op(pc + 4, 0);
    finish(pc, 1);
    S.lock = 0;
    if (held) S.ck[1] = -1;
    if (k == K_BRANCH) {
        const uint32_t t = W_BT(w, pc);
        const int link = op == 1 && (rt & 16), counted = !link && t <= pc && rv_same_function(t, pc);
        int f3, a, b = X0;
        if (op == 4 && rs == rt) { to(t, counted); return 0; }
        if (op == 5 && rs == rt) return 1;
        if (held) a = C1;
        else a = use(rs, T1);
        if (site_at(pc) == P_SIGN) { SLLI(X5, a, 1); a = X5; }
        switch (op) {
        case 1: f3 = rt & 1 ? BGE : BLT; break;
        case 4: case 5: f3 = op == 4 ? BEQ : BNE; if (!held) b = use(rt, X5); break;
        case 6: f3 = BGE; b = a; a = X0; break;
        default: f3 = BLT; b = a; a = X0;
        }
        if (op == 1 && a == X0 && !link) { if (f3 == BGE) { to(t, counted); return 0; } return 1; }
        if (!link && !counted) { branch_to(f3, a, b, t); return 1; }
        jc* const skip = J.p;
        E4(0);
        if (link) jump_to(XRA, t);
        else to(t, counted);
        put(skip, bt(f3 ^ 1, a, b, dist(J.p, skip)));
        if (link) reset();
        return 1;
    }
    switch (k) {
    case K_J: { const uint32_t t = W_JT(w, pc); to(t, t <= pc && rv_same_function(t, pc)); return 0; }
    case K_JAL: jump_to(XRA, W_JT(w, pc)); reset(); return 1;
    case K_JALR: {
        const int h = held ? C1 : use(rs, T1);
        if (h != T1) MV(T1, h);
        jal_to(W_RD(w) ? XRA : X0, U.ind[rg]);
        reset();
        return W_RD(w) != 0;
    }
    default:
        if (rs == 31) { JALR(X0, held ? C1 : XRA, 0); return 0; }
        {
            const int h = held ? C1 : use(rs, T1);
            if (h != T1) MV(T1, h);
        }
        jal_to(X0, U.ind[rg]);
        return 0;
    }
}
static int load_delay(uint32_t pc) { /* the next instruction reads what this one loads: the old value */
    const uint32_t w = word_at(pc), n = word_at(pc + 4);
    uint32_t r, wr, r2, wr2;
    if (!W_IS_LOAD(w)) return 0;
    rv_info(w, &r, &wr);
    if (rv_info(n, &r2, &wr2) != K_OP || !(wr & r2) || (flags_at(pc + 4) & (F_LABEL | F_DATA))) return 0;
    if ((W_OP(w) == 34 || W_OP(w) == 38) && (W_OP(n) == 34 || W_OP(n) == 38) && W_RT(w) == W_RT(n)) return 0;
    return 1;
}

/* the renderer's gates: out (its last return: $ra leads there), and in, for each way */
#define GATE_RA (TMP_OFF + 12)
static void gates(void) {
    const int8_t *const a = HM0, *const b = rgn[1].hm;
    const uint32_t out_at = CODE_FN(J.p);
    for (int r = 1; r < 31; r++) if (b[r] > 0 && b[r] != a[r] && r != 29) SW_(b[r], R_OFF(r), BZ);
    for (int r = 1; r < 31; r++) if (a[r] > 0 && b[r] != a[r]) LW_(a[r], R_OFF(r), BZ);
    LW_(XRA, GATE_RA, BZ);
    JALR(X0, XRA, 0);
    for (int i = 0; i < g_rv_ngate; i++) {
        g_rv_gate[i].at = (uint32_t)((uint8_t*)J.p - g_rv_lo);
        for (int r = 1; r < 31; r++) if (a[r] > 0 && b[r] != a[r]) SW_(a[r], R_OFF(r), BZ);
        SW_(SPH, XSP_OFF, BZ);
        SW_(XRA, GATE_RA, BZ);
        for (int r = 1; r < 31; r++) if (b[r] > 0 && b[r] != a[r] && r != 29) LW_(b[r], R_OFF(r), BZ);
        li(b[31] > 0 ? b[31] : T1, out_at);
        if (b[31] <= 0) SW_(T1, R_OFF(31), BZ);
        fix(FX_J, 0, 0, X0, g_rv_gate[i].addr);
        E4(0);
    }
}

#ifdef RV_COUNT /* bench: how often each stretch of code runs, and its length */
RvStretch* g_rv_stretch;
uint32_t g_rv_nstretch;
extern RvStretch g_rv_gte[2000];
extern uint32_t g_rv_ngte;
static void stretch_end(void) { if (g_rv_nstretch && !g_rv_stretch[g_rv_nstretch - 1].end) g_rv_stretch[g_rv_nstretch - 1].end = (uint32_t)((uint8_t*)J.p - g_rv_lo); }
static void stretch(uint32_t pc) {
    RvStretch* const q = &g_rv_stretch[g_rv_nstretch++];
    li(X5, CODE_FN(&q->count));
    LW_(T1, 0, X5);
    ADDI(T1, T1, 1);
    SW_(T1, 0, X5);
    *q = (RvStretch){.pc = pc, .start = (uint32_t)((uint8_t*)J.p - g_rv_lo)};
}
#else
#define stretch_end() ((void)0)
#endif
static void pass(void) {
#ifdef RV_COUNT
#ifdef RV_CHECK /* (bench/check.c: a trial may write to it) */
    if (!g_rv_stretch) g_rv_stretch = memset(aligned_alloc(0x200000, 0x200000), 0, 0x200000);
#endif
    if (!g_rv_stretch) g_rv_stretch = calloc(60000, sizeof *g_rv_stretch);
    g_rv_nstretch = g_rv_ngte = 0;
#endif
    nfix = ncold = 0;
    regs_of(0, 0);
    memset(&N, 0, sizeof N);
    for (int si = 0; si < nseg; si++) {
        RvSeg* const s = &g_rv_seg[si];
        sg = s;
        int falls = 0, after = 0;
        uint32_t left_out = 0;
        S.lock = 0;
        reset();
        for (uint32_t pc = s->lo; pc < s->hi && !J.full;) {
            const uint32_t i = (pc - s->lo) >> 2;
            const uint8_t fl = s->fl[i];
            if (fl & F_DATA) { pc += 4; falls = 0; continue; }
            cur = pc;
            if (rv_region(pc) != rg) {
                cold_flush(0);
                reset();
                regs_of(rv_region(pc), 0);
                falls = 0;
                if (rg) gates();
            }
            regs_of(rg, rv_is_plain(pc));
            hand = rv_in(rv_hand, RV_HAND_N, pc);
            if ((fl & F_LABEL) && falls) finish(pc, 0);
            if ((fl & F_LABEL) || after || !falls) stretch_end();
            /* the pointers' other cases: after a jump, or before their branches would be too far */
            if (ncold && ((!falls && dist(J.p, cold[0].at) > 700) || dist(J.p, cold[0].at) > 2600 || ncold > COLD_MOST - 8)) cold_flush(falls);
            if ((fl & F_LABEL) || !falls) reset();
            if (fl & F_FACT)
                for (int q = 0; q < RV_FACTS_N; q++)
                    if (rv_facts[q][0] == pc) {
                        const int r = (int)(rv_facts[q][1] >> 16);
                        S.known |= 1u << r;
                        S.raw &= ~(1u << r);
                        S.val[r] = 0x1F800000u + (rv_facts[q][1] & 0xFFFF);
                    }
            prev_at = s->map[i];
            s->map[i] = (uint32_t)((uint8_t*)J.p - g_rv_lo);
            if (fl & F_HLE) { /* the runtime's instead */
                for (unsigned h = 0; h < g_rv_nhle; h++) {
                    if (g_rv_hle[h].addr != pc) continue;
                    g_rv_hle[h].thunk = s->map[i];
#ifdef RV_CHECK
                    if (g_rv_hle[h].args >= 0) { li(T1, CODE_FN(g_rv_hle[h].check)); jal_to(X0, U.hle); }
#endif
                    li(T1, CODE_FN(g_rv_hle[h].fn));
                    jal_to(X0, g_rv_hle[h].args < 0 ? U.hle : U.native[(g_rv_hle[h].args > 4) + (g_rv_hle[h].args > 8)]);
                    g_rv_hle[h].orig = (uint32_t)((uint8_t*)J.p - g_rv_lo);
                    s->map[i] = g_rv_hle[h].orig; /* (its own loops'; rv_translate has the thunk there in the end) */
                    if (!g_rv_hle[h].wrap && (!rv_same_function(pc, pc - 4) || pc == left_out)) { /* (not one inside a block of others) */
                        do pc += 4; while (pc < s->hi && rv_same_function(pc, g_rv_hle[h].addr) && !(s->fl[(pc - s->lo) >> 2] & F_HLE));
                        left_out = pc; /* (another one in there: it needs its thunk, too, but not its code) */
                    }
                }
                if (pc != cur) { falls = 0; continue; }
            }
#ifdef RT_TRACE_CALLS
            if ((fl & F_LABEL) && !rv_same_function(pc, pc - 4)) {
                jal_to(X5, U.cexec[rg]);
                EH(pc & 0xFFFF | 1);
                EH(pc >> 16);
            }
#endif
#ifdef RV_COUNT
            if ((fl & F_LABEL) || after) stretch(pc);
#endif
            after = 0;
            for (int p = 0; p < RV_PLAIN_SP_N; p++)
                if (rv_plain_sp[p][0] == pc && !rg) SW_(SPH, XSP_OFF, BZ);
            if (pc - g_rv_interp_range[0] < g_rv_interp_range[1] - g_rv_interp_range[0]) {
                jal_to(X5, U.interp[rg]);
                EH(pc & 0xFFFF);
                EH(pc >> 16);
                do pc += 4; while (pc < s->hi && !(s->fl[(pc - s->lo) >> 2] & F_LABEL));
                falls = 0;
                continue;
            }
            for (unsigned q = 0; q < sizeof rv_unset / sizeof *rv_unset; q++)
                if (rv_unset[q][0] == pc) {
                    if (rv_unset[q][1] < 32) { setk((int)rv_unset[q][1], rv_unset[q][2], 1); continue; }
                    li(T1, rv_unset[q][2]);
                    SW_(T1, (int)rv_unset[q][1] - 32, SPH);
                }
            uint32_t r, wr;
            const int k = rv_info(s->w[i], &r, &wr);
            if (k == K_OP || k == K_TRAP) {
                falls = 1;
                if (k == K_OP && load_delay(pc)) {
                    const int d = __builtin_ctz(wr);
                    uint32_t r2, wr2;
                    rv_info(s->w[i + 1], &r2, &wr2);
                    guard(d, pc + 4);
                    slack = 1;
                    plain_op(pc, 1);
                    SW_(T1, TMP_OFF + 8, BZ);
                    plain_op(pc + 4, 0);
                    if (!(wr2 >> d & 1)) {
                        const int h = dst(d);
                        LW_(h, TMP_OFF + 8, BZ);
                        done(d, h);
                    }
                    slack = 0;
                    s->map[i + 1] = 0;
                    pc += 8;
                    continue;
                }
                plain_op(pc, 0);
                pc += 4;
                continue;
            }
            falls = control();
            after = 1;
            const uint32_t next = pc + 8;
            if (next - 4 < s->hi && (s->fl[i + 1] & F_LABEL)) {
                /* something jumps to the slot: it once more, on to the next instruction */
                jc* over = NULL;
                if (falls) { finish(next, 0); over = J.p; E4(0); }
                reset();
                s->map[i + 1] = (uint32_t)((uint8_t*)J.p - g_rv_lo);
                cur = pc + 4;
                plain_op(pc + 4, 0);
                finish(next, 0);
                reset();
                if (over) put(over, jt(X0, dist(J.p, over)));
                falls = 1;
            } else if (next - 4 < s->hi) {
                s->map[i + 1] = 0;
            }
            pc = next;
        }
        cold_flush(0);
    }
}

/* where code can be entered */
static void labels(void) {
    for (int si = 0; si < nseg; si++) {
        RvSeg* const s = &g_rv_seg[si];
        for (uint32_t pc = s->lo; pc < s->hi; pc += 4) {
            if (rv_in(rv_data_in_code, RV_DATA_IN_CODE_N, pc)) { s->fl[(pc - s->lo) >> 2] |= F_DATA; continue; }
            uint32_t r, wr;
            const uint32_t w = word_at(pc);
            const int k = rv_info(w, &r, &wr);
            uint32_t t = 0;
            if (k == K_BRANCH) t = W_BT(w, pc);
            else if (k == K_J || k == K_JAL) t = W_JT(w, pc);
            const RvSeg* q = t ? seg_of(t) : NULL;
            if (q) q->fl[(t - q->lo) >> 2] |= F_LABEL;
            if ((k == K_JAL || k == K_JALR || (k == K_BRANCH && (wr & (1u << 31)))) && pc + 8 < s->hi) s->fl[(pc + 8 - s->lo) >> 2] |= F_LABEL;
        }
    }
#define MARK(t, n, f) for (int i = 0; i < (n); i++) { const RvSeg* s = seg_of((t)[i]); if (s) s->fl[((t)[i] - s->lo) >> 2] |= (f); }
    MARK(rv_labels, RV_LABELS_N, F_LABEL)
    MARK(rv_known, RV_KNOWN_N, F_KNOWN)
    MARK(rv_io, RV_IO_N, F_IO)
    MARK(rv_ptr24_at, RV_PTR24_AT_N, F_PTR)
    MARK(rv_link_at, RV_LINK_AT_N, F_PTR)
    MARK(rv_sign_at, RV_SIGN_AT_N, F_PTR)
    MARK(rv_mixed_at, RV_MIXED_AT_N, F_PTR)
    MARK(rv_mark_at, RV_MARK_AT_N, F_PTR)
    MARK(rv_marked_at, RV_MARKED_AT_N, F_PTR)
    for (int i = 0; i < RV_TAG_AT_N; i++) { const uint32_t a = rv_tag_at[i] & ~1u; MARK(&a, 1, F_PTR) }
    for (int q = 0; q < RV_FACTS_N; q++) MARK(rv_facts[q], 1, F_FACT)
    for (unsigned h = 0; h < g_rv_nhle; h++) MARK(&g_rv_hle[h].addr, 1, F_LABEL | F_HLE)
}

static uint32_t code_id;
uint32_t rt_code_id(void) { return code_id; }
int rv_translate(const uint8_t* overlay, uint32_t overlay_bytes) {
    const uint64_t t0 = plat_time_us();
    nseg = overlay ? RV_SEGS : RV_SEGS - 1;
    const uint32_t words = RV_WORDS;
    code_id = 0;
    for (int i = 0; i < RV_SEGS; i++) {
        RvSeg* const s = &g_rv_seg[i];
        s->lo = rv_code[i][0];
        s->hi = i < nseg ? rv_code[i][1] : s->lo;
        s->w = i < 2 ? (const uint32_t*)(g_ram + (s->lo & (RAM_SIZE - 1))) : (const uint32_t*)overlay;
        if (i == 2 && overlay && s->hi > s->lo + overlay_bytes) s->hi = s->lo + overlay_bytes;
    }
    fix_most = 24000;
    fixes = malloc((size_t)fix_most * sizeof *fixes);
    cold = malloc(COLD_MOST * sizeof *cold);
    uint8_t* const fl = calloc(words, 1);
    int rc = -1;
    if (fixes && cold && fl) {
        g_rv_lo = g_rv_mem;
        g_rv_hi = g_rv_mem + RV_CODE_BYTES;
        uint32_t* map = g_rv_map;
        uint8_t* f = fl;
        memset(map, 0, 4 * words);
        for (int i = 0; i < RV_SEGS; i++) {
            g_rv_seg[i].map = map;
            g_rv_seg[i].fl = f;
            map += (rv_code[i][1] - rv_code[i][0]) >> 2;
            f += (rv_code[i][1] - rv_code[i][0]) >> 2;
        }
        g_rv_ngate = 0;
        memcpy(HMP, HM0, sizeof HMP);
        HMP[29] = -1;
        gate_to(RV_RG1_LO); /* (interpreted calls and C's ask for none) */
        labels();
        lv_mem = calloc(words, 4);
        if (lv_mem) {
            uint32_t* q = lv_mem;
            for (int i = 0; i < RV_SEGS; i++) { lv[i] = q; q += (rv_code[i][1] - rv_code[i][0]) >> 2; }
            uint8_t done[RV_FUNCS_N] = {0};
            lv_done = done;
            memset(hand_ret, 0, sizeof hand_ret);
            if (!liveness()) memset(lv_mem, 0xFF, 4 * words);
        }
        for (passno = 1; passno <= 6 && lv_mem; passno++) {
            J.p = (jc*)g_rv_lo;
            J.end = (jc*)g_rv_hi;
            J.full = 0;
            stubs();
            pass();
            if (J.full) break;
            gates_grew = 0;
            if (resolve() && passno > 1 && !gates_grew) { rc = 0; break; }
        }
        /* only the places the code can be entered stay in the maps; a replaced function's is the runtime's */
        for (int i = 0; i < nseg; i++)
            for (uint32_t k = 0; k < (g_rv_seg[i].hi - g_rv_seg[i].lo) >> 2; k++)
                if (!(g_rv_seg[i].fl[k] & F_LABEL) || (g_rv_seg[i].fl[k] & F_DATA)) g_rv_seg[i].map[k] = 0;
        /* the renderer's are for its own code only */
        for (uint32_t pc = RV_RG1_LO; pc < RV_RG1_HI; pc += 4) {
            uint32_t* const q = &seg_of(pc)->map[(pc - seg_of(pc)->lo) >> 2];
            g_rv_rg1[(pc - RV_RG1_LO) >> 2] = *q;
            *q = 0;
        }
        /* from C: through its gate */
        for (int i = 0; i < g_rv_ngate; i++) seg_of(g_rv_gate[i].addr)->map[(g_rv_gate[i].addr - seg_of(g_rv_gate[i].addr)->lo) >> 2] = g_rv_gate[i].at;
        for (unsigned h = 0; h < g_rv_nhle; h++) {
            const RvSeg* s = seg_of(g_rv_hle[h].addr);
            if (s) s->map[(g_rv_hle[h].addr - s->lo) >> 2] = g_rv_hle[h].thunk;
            if (rv_region(g_rv_hle[h].addr)) /* (the original of a replaced one: from outside, too) */
                for (int i = 0; i < g_rv_ngate; i++) if (g_rv_gate[i].addr == g_rv_hle[h].addr) g_rv_hle[h].orig = g_rv_gate[i].at;
        }
        const uint32_t used = (uint32_t)((uint8_t*)J.p - g_rv_lo);
        plat_code_sync(g_rv_lo, used);
        code_id = 2166136261u;
        for (uint32_t i = 0; i < used >> 2; i++) code_id = (code_id ^ ((const uint32_t*)g_rv_lo)[i]) * 16777619u;
        RT_LOG("translated: %u KB of code from %u instructions in %d passes, %u ms%s", (unsigned)(used >> 10), (unsigned)words, passno,
               (unsigned)((plat_time_us() - t0) / 1000), rc ? " (FAILED)" : "");
        RT_LOG("accesses: %u checked, %u sure, %u through a copy, %u constant; %u to the hardware; %u instructions left to the interpreter, %u far jumps, %u to nowhere",
               (unsigned)N.check, (unsigned)N.sure, (unsigned)N.cached, (unsigned)N.konst, (unsigned)N.io, (unsigned)N.cexec, (unsigned)N.far, (unsigned)nowhere);
    }
    free(lv_mem);
    free(fixes);
    free(cold);
    free(fl);
    return rc;
}
#endif
