#!/usr/bin/env python3
"""A function of the original executable as compact pseudo-C: something to read while writing the real C in src/.

    tools/show.py 80037E0C [more addresses or names...]      (disks/us/SLUS_008.84)
    tools/show.py --asm 80037E0C ...      the instructions, five to a line
    tools/show.py @src/anim.c             those of a file that are not decompiled yet (--all: all of them)
    tools/show.py --who 8002FE68 ...      who calls it
    tools/show.py --native                recomp/native.us.txt's arguments and results against what the original reads and gives

Expressions are folded, delay slots are in their place, what saves registers is left out, and forward branches and loops
are nested where they nest. p->h1E is the s16 at p + 0x1E (w: s32, hu: u16, b: s8, bu: u8), D_xxxxxxxx.w8 the s32 at
that address + 8. Registers keep their names; `!` marks one that a call or the function's caller left. It does not know
types, and it is no translation: check what it says against asm/us when in doubt.
"""
import os
import re
import struct
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
R = ("zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra").split()
exe = open(os.path.join(ROOT, "disks/us/SLUS_008.84"), "rb").read()
SYM = {}
for f in ("symbols.psyq.us.txt", "symbols.us.txt"):
    for m in re.finditer(r"^(\w+)\s*=\s*0x([0-9A-Fa-f]+)", open(os.path.join(ROOT, "config", f)).read(), re.M):
        SYM.setdefault(int(m[2], 16), m[1])
cfg = open(os.path.join(ROOT, "recomp/rv/rv_config_us.h")).read()
FUNCS = sorted(int(x, 16) for x in re.findall(r"0x(\w+)", re.search(r"rv_funcs\[\] = \{(.*?)\}", cfg, re.S)[1]) if int(x, 16) < 0x80086000)
FSET = set(FUNCS)


def word(a):
    if not 0x80010000 <= a < 0x80086800: return 0
    return struct.unpack_from("<I", exe, a - 0x80010000 + 0x800)[0]


SITES = {}
for _lo, _hi in ((0x80010000, 0x80071590), (0x800838E4, 0x8008585C)):
    for _p in range(_lo, _hi, 4):
        if word(_p) >> 26 == 3: SITES.setdefault(0x80000000 | (word(_p) & 0x3FFFFFF) << 2, []).append(_p)

FUNCS = sorted(set(FUNCS) | set(SITES))
FSET = set(FUNCS)


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


# expressions: ("c", n) ("r", name) ("op", o, a, b) ("m", type, base, off) ("call", ...) ("cast", t, e) ("sum", ((atom, k)...), c)
def const(n):
    return ("c", n & 0xFFFFFFFF)


def lin(e):
    if e[0] == "c":
        return {}, e[1]
    if e[0] == "sum":
        return dict(e[1]), e[2]
    return {e: 1}, 0


def mk(d, c):
    c &= 0xFFFFFFFF
    d = {k: v for k, v in d.items() if v}
    if not d:
        return ("c", c)
    if c == 0 and len(d) == 1 and list(d.values()) == [1]:
        return next(iter(d))
    return ("sum", tuple(d.items()), c)


def add(a, b, k=1):
    d, c = lin(a)
    e, f = lin(b)
    d = dict(d)
    for x, n in e.items():
        d[x] = d.get(x, 0) + k * n
    return mk(d, c + k * f)


def shl(a, n):
    d, c = lin(a)
    if n == 16 or n == 24 or n > 12:
        return ("op", "<<", a, const(n)) if a[0] != "c" else const(a[1] << n)
    return mk({k: v << n for k, v in d.items()}, c << n)


def subs(e):
    if e[0] == "op":
        return [x for x in e[2:]]
    if e[0] == "m":
        return [e[2]]
    if e[0] == "cast":
        return [e[2]]
    if e[0] == "sum":
        return [k for k, _ in e[1]]
    return []


def regs(e):
    if e[0] == "r":
        return {e[1]}
    out = set()
    for x in subs(e):
        out |= regs(x)
    return out


def has_mem(e):
    return e[0] == "m" or any(has_mem(x) for x in subs(e))


def num(n):
    n &= 0xFFFFFFFF
    s = n - (1 << 32) if n >> 31 else n
    if 0x80010000 <= n < 0x80200000:
        return name(n)
    if 0x1F800000 <= n <= 0x1F800400:
        return "SPAD(%#x)" % (n - 0x1F800000)
    return str(s) if -4096 < s < 256 else ("%#X" % n if s >= 0 else "%d" % s if s > -70000 else "%#X" % n).replace("0X", "0x")


def name(n):
    return SYM.get(n) or ("func_%08X" % n if n in FSET or n in SITES else "D_%08X" % n)


PREC = {"*": 10, "/": 10, "%": 10, "+": 9, "-": 9, "<<": 8, ">>": 8, ">>>": 8, "<": 7, "<u": 7, ">=": 7, ">=u": 7, "<=": 7, ">": 7, "==": 6, "!=": 6, "&": 5, "^": 4, "|": 3}


def show(e, p=0):
    k = e[0]
    if k == "c":
        return num(e[1])
    if k == "r":
        return e[1]
    if k == "cast":
        return "(%s)%s" % (e[1], show(e[2], 11))
    if k == "m":
        off = e[3]
        b = e[2]
        if b[0] == "c":
            a = (b[1] + off) & 0xFFFFFFFF
            if 0x80010000 <= a < 0x80200000 or 0x1F800000 <= a < 0x1F800400:
                return "%s.%s" % (num(a), e[1])
            return "*(%s*)%s" % (e[1], num(a))
        if b[0] == "sum" and b[2]:
            c = b[2]
            if 0x80010000 <= c < 0x80200000:  # table[...]
                q = mk(dict(b[1]), 0)
                return "%s[%s].%s" % (name((c + off) & 0xFFFFFFFF), show(q), e[1])
            off = (off + c) & 0xFFFFFFFF
            b = mk(dict(b[1]), 0)
        off = off - (1 << 32) if off >> 31 else off
        return "%s->%s%s" % (show(b, 12), e[1], "%X" % off if off >= 0 else "_%X" % -off)
    if k == "sum":
        out = ""
        if e[1][0][1] < 0 and 0 < e[2] < 1 << 31:
            return show(("sum", ((("r", num(e[2])), 1),) + e[1], 0), p)
        for a, n in sorted(e[1], key=lambda x: x[1] < 0):
            t = show(a, 10 if abs(n) == 1 else 10)
            t = t if abs(n) == 1 else "%s*%d" % (t, abs(n)) if abs(n) < 1 << 31 else t + "*?"
            out += (" - " if n < 0 else " + " if out else "") + t
        c = e[2]
        if c:
            s = c - (1 << 32) if c >> 31 and not 0x80010000 <= c < 0x80200000 else c
            out += " - %s" % num(-s) if s < 0 else " + %s" % num(c)
        pr = 10 if len(e[1]) == 1 and not c else 9
        return "(%s)" % out if pr < p or (pr == 10 and p > 10) else out
    if k == "op":
        o = e[1]
        if o == "~":
            return "~" + show(e[2], 11)
        if o in ("abs", "f"):
            return "%s(%s)" % (o, show(e[2]))
        pr = PREC[o]
        t = "%s %s %s" % (show(e[2], pr), o, show(e[3], pr + 1))
        return "(%s)" % t if pr < p else t
    return str(e)


NEG = {"<": ">=", ">=": "<", "<u": ">=u", ">=u": "<u", "==": "!=", "!=": "==", ">": "<=", "<=": ">"}


def neg(e):
    if e[0] == "op" and e[1] in NEG:
        return ("op", NEG[e[1]], e[2], e[3])
    if e[0] == "op" and e[1] in ("&&", "||"):
        return ("op", "||" if e[1] == "&&" else "&&", neg(e[2]), neg(e[3]))
    return ("op", "==", e, const(0))


PREC.update({"&&": 2, "||": 1})
LOADS = {32: "b", 33: "h", 35: "w", 36: "bu", 37: "hu", 34: "wl", 38: "wr"}
STORES = {40: "b", 41: "h", 43: "w", 42: "wl", 46: "wr"}
KEPT = {"s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "fp", "ra", "gp", "sp"}


def info(w):
    """reads, writes (register names)"""
    o, s, t, d, f = w >> 26, R[w >> 21 & 31], R[w >> 16 & 31], R[w >> 11 & 31], w & 63
    if o == 0:
        if f in (0, 2, 3): r = ({t}, {d})
        elif f == 8: r = ({s}, set())
        elif f == 9: r = ({s}, {"ra"})
        elif f in (12, 13): r = (set(), set())
        elif f in (16, 18): r = ({"hi" if f == 16 else "lo"}, {d})
        elif f in (17, 19): r = ({s}, {"hi" if f == 17 else "lo"})
        elif 24 <= f < 28: r = ({s, t}, {"hi", "lo"})
        else: r = ({s, t}, {d})
    elif o == 1: r = ({s}, set())
    elif o in (2, 3): r = (set(), set())
    elif o in (4, 5): r = ({s, t}, set())
    elif o in (6, 7): r = ({s}, set())
    elif o == 15: r = (set(), {t})
    elif o < 15: r = ({s}, {t})
    elif o in (34, 38): r = ({s, t}, {t})
    elif o in LOADS: r = ({s}, {t})
    elif o in STORES: r = ({s, t}, set())
    elif o == 18: r = (set(), {t}) if (w >> 21 & 31) in (0, 2) else ({t}, set()) if (w >> 21 & 31) in (4, 6) else (set(), set())
    elif o in (50, 58): r = ({s}, set())
    else: r = (set(), {t}) if o == 16 and not w >> 21 & 31 else ({t}, set())
    return r[0] - {"zero"}, r[1] - {"zero"}


def is_jump(w):
    o = w >> 26
    return o in (1, 2, 3, 4, 5, 6, 7) or (o == 0 and w & 63 in (8, 9))


ARITY, RESULT, FN = {}, {}, {}
def fn(a):
    if a not in FN:
        FN[a] = None
        FN[a] = Fn(a)
    return FN[a]


def arity(a):
    if a not in FSET: return None
    if a not in ARITY: fn(a)
    return ARITY[a]


def result(a):
    """whether a caller looks at $v0 (None: it is only called through pointers)"""
    if a not in RESULT:
        RESULT[a] = False if a in SITES else None
        for p in SITES.get(a, ()):
            q = p + 8
            for _ in range(12):
                r, wr = info(word(q))
                if "v0" in r: RESULT[a] = True; break
                if "v0" in wr: break
                if is_jump(word(q)):
                    r, wr = info(word(q + 4))
                    if "v0" in r: RESULT[a] = True
                    if word(q) >> 26 == 3 or "v0" in wr or word(q) >> 26 == 0: break
                    q = (0x80000000 | (word(q) & 0x3FFFFFF) << 2) - 4 if word(q) >> 26 == 2 else q + 4
                q += 4
    return RESULT[a] is not False


class Fn:
    def __init__(self, a):
        self.a = a
        i = FUNCS.index(a)
        e = FUNCS[i + 1] if i + 1 < len(FUNCS) else a + 0x1000
        while e > a + 8 and word(e - 4) == 0:
            e -= 4
        if is_jump(word(e - 4)):
            e += 4
        self.e = e
        self.run()

    def run(self):
        """blocks, what is live"""
        a, e = self.a, self.e
        ARITY[a] = None  # (being looked at)
        W = {p: word(p) for p in range(a, e, 4)}
        # what a divide's checks are: gone
        skip = set()
        for p in range(a, e, 4):
            if W[p] >> 26 == 0 and W[p] & 63 == 13:
                q = p - 8
                skip.add(p)
                if q in W and W[q] >> 26 == 5:
                    skip |= {q, q + 4} if W[q + 4] == 0 else {q}
                    if W[p] >> 16 & 0x3FF == 6 or (W[q - 8] >> 26 == 5 and W[q - 4] >> 16 == 0x3C01):
                        for z in (q - 12, q - 8, q - 4): skip.add(z)
        for p in skip: W[p] = 0
        labels, tables = set(), {}
        for p, w in W.items():
            o = w >> 26
            if o in (1, 4, 5, 6, 7): labels.add(p + 4 + s16(w & 0xFFFF) * 4)
            elif o == 2:
                t = 0x80000000 | (w & 0x3FFFFFF) << 2
                if a <= t < e: labels.add(t)
            elif o == 0 and w & 63 == 8 and w >> 21 & 31 != 31:
                # a switch: lui/addiu of the table a few words before
                hi = {}
                for q in range(p - 40, p, 4):
                    if q not in W: continue
                    x = W[q]
                    if x >> 26 == 15: hi[x >> 16 & 31] = (x & 0xFFFF) << 16
                    elif x >> 26 == 9 and x >> 21 & 31 in hi: tables[p] = hi[x >> 21 & 31] + s16(x & 0xFFFF)
                    elif x >> 26 == 35 and x >> 21 & 31 in hi and x >> 21 & 31 == x >> 16 & 31 and p not in tables: tables[p] = hi[x >> 21 & 31] + s16(x & 0xFFFF)
                if p in tables:
                    L = []
                    t = tables[p] & 0xFFFFFFFF
                    while 0x80010000 <= t < 0x80086000 and a <= word(t) < e and not word(t) & 3:
                        L.append(word(t)); t += 4
                    tables[p] = L
                    labels |= set(L)
        # blocks (a jump with its slot ends one)
        starts = {a} | {x for x in labels if a <= x < e}
        p = a
        while p < e:
            if is_jump(W[p]):
                w = W[p]
                if not (w >> 26 == 3 or (w >> 26 == 0 and w & 63 == 9)): starts.add(p + 8)
                p += 8
            else: p += 4
        starts = sorted(x for x in starts if x < e)
        slots = {p + 4 for p in range(a, e, 4) if is_jump(W[p])}
        # (a slot that is a label: shown at both places)
        blocks = []
        for k, s in enumerate(starts):
            end = starts[k + 1] if k + 1 < len(starts) else e
            L, p = [], s
            while p < end or (L and p == end and is_jump(W[L[-1]]) and p < e):
                L.append(p); p += 4
            blocks.append(L)
        at = {b[0]: k for k, b in enumerate(blocks)}
        succ = []
        for k, b in enumerate(blocks):
            j = next((p for p in b if is_jump(W[p]) and not self.call(W[p])), None)
            nxt = [k + 1] if k + 1 < len(blocks) else []
            if j is None: succ.append(nxt); continue
            w = W[j]; o = w >> 26
            if o == 0: succ.append([at[x] for x in dict.fromkeys(tables.get(j, []) or [])])
            elif o == 2:
                t = 0x80000000 | (w & 0x3FFFFFF) << 2
                succ.append([at[t]] if t in at else [])
            else:
                t = j + 4 + s16(w & 0xFFFF) * 4
                always = (o == 4 and w >> 16 & 0x3FF == 0) or (o == 1 and w >> 16 & 0x3FF == 1)
                succ.append(([at[t]] if t in at else []) + ([] if always else nxt))
        # which argument registers a call takes: those set since the last one (or the function's own, passed on)
        def use_def(b):
            u, d = set(), set()
            for p in b:
                r, wr = info(W[p])
                if self.call(W[p]):
                    u |= r - d
                    d |= wr
                    continue
                u |= r - d
                d |= wr
                if p in slots and p - 4 in b and self.call(W[p - 4]):
                    n = self.args(b, p - 4, W)
                    u |= set(n) - d
                    d |= {"v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7", "t8", "t9", "at", "hi", "lo"}
            return u, d
        ud = [use_def(b) for b in blocks]
        live = [set() for _ in blocks]
        ends = {k for k, b in enumerate(blocks) if any(W[p] >> 26 == 0 and W[p] & 63 == 8 and W[p] >> 21 & 31 == 31 for p in b) or not succ[k]}
        ch = True
        lin_ = [set() for _ in blocks]
        while ch:
            ch = False
            for k in reversed(range(len(blocks))):
                lo = set().union(*[lin_[x] for x in succ[k]]) if succ[k] else set()
                if k in ends and result(a): lo |= {"v0"}
                li = ud[k][0] | (lo - ud[k][1])
                if lo != live[k] or li != lin_[k]: live[k], lin_[k], ch = lo, li, True
        ARITY[a] = [r for r in ("a0", "a1", "a2", "a3") if r in lin_[0]]
        if any(W[p] >> 26 == 0 and W[p] & 63 == 8 and W[p] >> 21 & 31 != 31 and not tables.get(p) for p in W): ARITY[a] = None
        self.W, self.blocks, self.succ, self.live, self.lin, self.slots, self.tables = W, blocks, succ, live, lin_, slots, tables
        # constants where a block starts
        TOP = None
        inn = [TOP] * len(blocks)
        inn[0] = {}
        work = [0]
        while work:
            k = work.pop()
            c = dict(inn[k])
            for p in blocks[k]:
                w = W[p]
                o, rs, rt, rd = w >> 26, R[w >> 21 & 31], R[w >> 16 & 31], R[w >> 11 & 31]
                v = None
                g = lambda r: 0 if r == "zero" else c.get(r)
                if o == 15: v = (w << 16) & 0xFFFFFFFF
                elif o in (8, 9) and g(rs) is not None: v = (g(rs) + s16(w & 0xFFFF)) & 0xFFFFFFFF
                elif o == 13 and g(rs) is not None: v = g(rs) | w & 0xFFFF
                elif o == 0 and w & 63 in (33, 37) and g(rs) is not None and g(rt) is not None and w:
                    v = (g(rs) + g(rt)) & 0xFFFFFFFF
                for r in info(w)[1]: c.pop(r, None)
                if v is not None:
                    d = rd if o == 0 else rt
                    if d not in ("zero", "sp"): c[d] = v
                if p in slots and self.call(W[p - 4]):
                    for r in list(c):
                        if r not in KEPT: del c[r]
            for n in succ[k]:
                m = c if inn[n] is TOP else {r: v for r, v in inn[n].items() if c.get(r) == v}
                if inn[n] is TOP or m != inn[n]:
                    inn[n] = dict(m); work.append(n)
        self.inn = inn

    def text_quiet(self):
        """the frame and what is loaded from the stack, without a word"""
        self.frame, self.loads = 0, set()
        for p in self.blocks[0]:
            if self.W[p] >> 16 == 0x27BD: self.frame = max(self.frame, -s16(self.W[p] & 0xFFFF))
        for w in self.W.values():
            if w >> 26 in LOADS and w >> 21 & 31 == 29: self.loads.add(s16(w & 0xFFFF))

    def keeps(self, k, r, v):
        """whether everything that reads r after block k knows it is the constant v"""
        seen, work = set(), list(self.succ[k])
        while work:
            n = work.pop()
            if n in seen or r not in self.lin[n]: continue
            seen.add(n)
            if (self.inn[n] or {}).get(r) != v: return False
            if not any(r in info(self.W[p])[1] for p in self.blocks[n]): work += self.succ[n]
        return True

    def text(self):
        a, e, W, blocks, succ, live, lin_, slots, tables, inn = self.a, self.e, self.W, self.blocks, self.succ, self.live, self.lin, self.slots, self.tables, self.inn
        # statements of each block
        self.frame = 0
        self.saved = {} # where the caller's registers are
        for p in blocks[0]:
            w = W[p]
            if w >> 16 == 0x27BD: self.frame = -s16(w & 0xFFFF)
        st = []
        for k, b in enumerate(blocks):
            same = lambda r, v, k=k: self.keeps(k, r, v)
            st.append(self.block(b, W, live[k], slots, tables, k == 0, inn[k] or {}, same))
        # (nest them)
        items = []
        targets = {}
        for k, (stm, end) in enumerate(st):
            items.append(("L", blocks[k][0]))
            items += [("s", x) for x in stm]
            if end[0] == "if": items.append(("if", end[1], end[2]))
            elif end[0] == "goto": items.append(("goto", end[1]))
            elif end[0] == "ret": items.append(("s", end[1]) if k != len(st) - 1 or end[1] != "return" else ("s", ""))
            elif end[0] == "switch":
                items.append(("switch", end[1], end[2]))
        self.items = items
        self.ref = {}
        for x in items:
            if x[0] == "if": self.ref[x[2]] = self.ref.get(x[2], 0) + 1
            if x[0] == "goto": self.ref[x[1]] = self.ref.get(x[1], 0) + 1
            if x[0] == "switch":
                for t in x[2]: self.ref[t] = self.ref.get(t, 0) + 1
        nargs = [r if r in lin_[0] else "_" for r in ("a0", "a1", "a2", "a3")[:max([int(r[1]) + 1 for r in lin_[0] if r in ("a0", "a1", "a2", "a3")] or [0])]]
        print("%s %s(%s)  /* %d instructions, frame %d */" % ({True: "s32", False: "void", None: "?"}[RESULT.get(a)], name(a), ", ".join(nargs), (e - a) // 4, self.frame))
        self.dump(self.nest(items), 1)
        print()

    @staticmethod
    def call(w):
        return w >> 26 == 3 or (w >> 26 == 0 and w & 63 == 9)

    def args(self, b, p, W):
        """argument registers of the call at p: what it reads; if that is not known, those written since the last call"""
        if W[p] >> 26 == 3:
            q = arity(0x80000000 | (W[p] & 0x3FFFFFF) << 2)
            if q is not None: return q
        i = b.index(p)
        seen = set()
        if i + 1 < len(b): seen |= info(W[b[i + 1]])[1]
        j = i - 1
        while j >= 0 and not (j >= 1 and self.call(W[b[j - 1]])):
            seen |= info(W[b[j]])[1]
            j -= 1
        n = 0
        for k, r in enumerate(("a0", "a1", "a2", "a3")):
            if r in seen: n = k + 1
        return ["a0", "a1", "a2", "a3"][:n]

    def block(self, b, W, live_out, slots, tables, first, inn, same):
        out = []
        reg = {r: const(v) for r, v in inn.items()}
        live_out = set(live_out)
        written = set().union(*[info(W[p])[1] for p in b])
        at_end = lambda: [q for q in sorted(live_out) if not (q in reg and reg[q][0] == "c" and (q not in written or same(q, reg[q][1])))]
        # liveness inside
        need = [None] * len(b)
        lv = set(live_out)
        for i in reversed(range(len(b))):
            p = b[i]
            need[i] = set(lv)
            r, wr = info(W[p])
            if p in slots and i > 0 and self.call(W[p - 4]):
                lv -= {"v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7", "t8", "t9", "at", "hi", "lo"}
                lv |= set(self.args(b, p - 4, W))
                need[i] = set(lv)
            lv = (lv - wr) | r

        def get(r):
            if r == "zero": return const(0)
            return reg.get(r, ("r", r))

        def simple(e):
            return e[0] in ("c", "r") or (e[0] == "sum" and len(e[1]) == 1 and e[1][0][1] == 1 and e[1][0][0][0] == "r")

        def put(r):
            """its value into the variable of its name"""
            e = reg.get(r)
            if e is None or e == ("r", r): return
            for q in list(reg):
                if q in reg and q != r and r in regs(reg[q]) and reg[q] != ("r", q):
                    if q in busy: continue
                    if q not in now[0]: del reg[q]; continue
                    busy.add(q); put(q); busy.discard(q)
            out.append("%s = %s" % (r, show(reg[r])))
            reg[r] = ("r", r)
        def assign(r, text):
            """r's variable gets something: what still needs its old value first"""
            for q in list(reg):
                if q != r and q in now[0] and r in regs(reg[q]): put(q)
            out.append("%s = %s" % (r, text))
            reg[r] = ("r", r)
        busy = set()
        now = [set(live_out)]

        def use(r, i):
            """its value for the instruction at i"""
            e = get(r)
            if not simple(e) and r in need[i] and r != "zero" and r not in info(W[b[i]])[1]: put(r)
            return get(r)

        def flush_mem(i, keep=()):
            for q in list(reg):
                if q in need[i] and q not in keep and has_mem(reg[q]): put(q)

        def step(i):
            p = b[i]
            now[0] = need[i] | info(W[p])[0]
            w = W[p]
            o, rs, rt, rd, sa, f = w >> 26, R[w >> 21 & 31], R[w >> 16 & 31], R[w >> 11 & 31], w >> 6 & 31, w & 63
            im = s16(w & 0xFFFF)
            if w == 0: return
            def setr(r, e):
                if r == "zero": return
                if r in need[i] or True: reg[r] = e
            if o == 0:
                if f in (0, 2, 3):
                    x = use(rt, i)
                    if f == 0: e = shl(x, sa)
                    else:
                        t = {24: ("s8", "u8"), 16: ("s16", "u16")}.get(sa)
                        if x[0] == "op" and x[1] == "<<" and x[3] == const(sa) and t: e = ("cast", t[f == 2], x[2])
                        elif x[0] == "op" and x[1] == "<<" and x[3][0] == "c" and x[3][1] in (16, 24) and x[3][1] > sa and f == 3:
                            e = shl(("cast", "s16" if x[3][1] == 16 else "s8", x[2]), x[3][1] - sa)
                        elif x[0] == "op" and x[1] == "<<" and x[3][0] == "c" and x[3][1] == 16 and f == 3 and sa > 16:
                            e = ("op", ">>", ("cast", "s16", x[2]), const(sa - 16))
                        elif x[0] == "op" and x[1] == "<<" and x[3][0] == "c" and x[3][1] == 24 and f == 3 and sa > 24:
                            e = ("op", ">>", ("cast", "s8", x[2]), const(sa - 24))
                        else: e = ("op", ">>" if f == 3 else ">>>", x, const(sa))
                    setr(rd, e)
                elif f in (4, 6, 7): setr(rd, ("op", {4: "<<", 6: ">>>", 7: ">>"}[f], use(rt, i), use(rs, i)))
                elif f in (16, 18): setr(rd, get("hi" if f == 16 else "lo"))
                elif f in (17, 19): setr("hi" if f == 17 else "lo", use(rs, i))
                elif f in (24, 25):
                    x, y = use(rs, i), use(rt, i)
                    setr("lo", ("op", "*", x, y)); setr("hi", ("op", "f", ("op", "*", x, y)))
                elif f in (26, 27):
                    x, y = use(rs, i), use(rt, i)
                    setr("lo", ("op", "/", x, y)); setr("hi", ("op", "%", x, y))
                elif f in (32, 33):
                    x, y = use(rs, i), use(rt, i)
                    setr(rd, add(x, y))
                elif f in (34, 35): setr(rd, add(use(rs, i), use(rt, i), -1))
                elif f == 39:
                    x, y = use(rs, i), use(rt, i)
                    setr(rd, ("op", "~", x if y == const(0) else ("op", "|", x, y), const(0)))
                elif f in (36, 37, 38):
                    x, y = use(rs, i), use(rt, i)
                    if f == 37 and const(0) in (x, y): setr(rd, y if x == const(0) else x)
                    else: setr(rd, ("op", {36: "&", 37: "|", 38: "^"}[f], x, y))
                elif f in (42, 43): setr(rd, ("op", "<" if f == 42 else "<u", use(rs, i), use(rt, i)))
                elif f == 12: out.append("syscall()")
                elif f == 13: out.append("break(%d)" % (w >> 6 & 0xFFFFF))
            elif o in (8, 9): setr(rt, add(use(rs, i), const(im)))
            elif o in (10, 11): setr(rt, ("op", "<" if o == 10 else "<u", use(rs, i), const(im)))
            elif o in (12, 13, 14):
                x = use(rs, i)
                if x[0] == "c": setr(rt, const({12: x[1] & (w & 0xFFFF), 13: x[1] | w & 0xFFFF, 14: x[1] ^ (w & 0xFFFF)}[o]))
                else: setr(rt, ("op", {12: "&", 13: "|", 14: "^"}[o], x, const(w & 0xFFFF)))
            elif o == 15: setr(rt, const(w << 16))
            elif o in LOADS:
                if rs == "sp" and rt in KEPT and rt != "gp" and self.saved.get(rt) == im: return  # (restores)
                e = ("m", LOADS[o], use(rs, i), im & 0xFFFFFFFF)
                if rs == "sp" and "sp" not in reg: e = ("m", LOADS[o], ("r", "sp"), im & 0xFFFFFFFF)
                if o in (34, 38):
                    e = ("op", "|", e, get(rt)) if False else e
                    assign(rt, show(e)); return
                if rt in regs(e) and False: pass
                setr(rt, e)
            elif o in STORES:
                if rs == "sp" and first and rt in KEPT and get(rt) == ("r", rt) and rt not in self.saved: # (saves)
                    self.saved[rt] = im
                    return
                x, y = use(rs, i), use(rt, i)
                flush_mem(i)
                x, y = (get(rs) if x != get(rs) else x), (get(rt) if y != get(rt) else y)
                out.append("%s = %s" % (show(("m", STORES[o], x, im & 0xFFFFFFFF)), show(y)))
            elif o == 18:
                c = w >> 21 & 31
                if c & 16: flush_mem(i); out.append("GTE(%#x)" % (w & 0x1FFFFFF))
                elif c in (0, 2): assign(rt, "GTE%s[%d]" % ("c" if c else "", w >> 11 & 31))
                else: out.append("GTE%s[%d] = %s" % ("c" if c == 6 else "", w >> 11 & 31, show(use(rt, i))))
            elif o == 50: out.append("GTE[%d] = %s" % (w >> 16 & 31, show(("m", "w", use(rs, i), im & 0xFFFFFFFF))))
            elif o == 58: flush_mem(i); out.append("%s = GTE[%d]" % (show(("m", "w", use(rs, i), im & 0xFFFFFFFF)), w >> 16 & 31))
            elif o == 16: out.append("cop0 %08x" % w)

        end = ("fall",)
        i = 0
        while i < len(b):
            p = b[i]
            w = W[p]
            o = w >> 26
            if not is_jump(w):
                step(i)
                # sp is known: a frame's variable
                if w >> 16 == 0x27BD: reg.pop("sp", None)
                i += 1
                continue
            slot = i + 1 if i + 1 < len(b) else None
            if self.call(w):
                fnp = None
                if o == 0: fnp = use(R[w >> 21 & 31], i)
                if slot is not None: step(slot)
                k = slot if slot is not None else i
                ar = self.args(b, p, W)
                vals = [get(r) for r in ar]
                more = []
                now[0] = set(need[k])
                for q in [q for q in reg if q in need[k] and q in KEPT and (has_mem(reg[q]) or regs(reg[q]) - KEPT)]: put(q)
                vals = [get(r) if r in ar else ("r", "_") for r in ("a0", "a1", "a2", "a3")[:max([int(r[1]) + 1 for r in ar] or [0])]]
                t = name(0x80000000 | (w & 0x3FFFFFF) << 2) if o == 3 else "(*%s)" % show(fnp)
                nx = need[k] if slot is None else need[slot]
                after = set(live_out) if slot is None or slot + 1 >= len(b) else self.need_after(b, slot + 1, W, live_out, slots)
                c = "%s(%s)" % (t, ", ".join(show(v) for v in vals))
                for q in list(reg):
                    if q not in KEPT: reg.pop(q)
                for q in ("hi", "lo"): reg.pop(q, None)
                if "v0" in after: out.append("v0 = " + c)
                else: out.append(c)
                i += 2
                continue
            # a branch: its condition, then its slot
            s, t = R[w >> 21 & 31], R[w >> 16 & 31]
            cond = None
            if o in (4, 5):
                x, y = use(s, i), use(t, i)
                if x == y: cond = None if o == 4 else "never"
                elif y == const(0) and x[0] == "op" and x[1] in NEG: cond = x if o == 5 else neg(x)
                else: cond = ("op", "==" if o == 4 else "!=", x, y)
            elif o in (6, 7): cond = ("op", "<=" if o == 6 else ">", use(s, i), const(0))
            elif o == 1 and s == "zero" and t == "at": cond = None
            elif o == 1: cond = ("op", ">=" if t in ("at", "s1") else "<", use(s, i), const(0))
            tgt = p + 4 + s16(w & 0xFFFF) * 4 if o not in (0, 2) else None
            jr = use(s, i) if o == 0 else None
            if slot is not None:
                n0 = len(out)
                wr = info(W[b[slot]])[1]
                if cond and cond != "never" and W[b[slot]]:
                    # (the condition is from before the slot)
                    o2 = W[b[slot]] >> 26
                    if o2 in STORES and has_mem(cond): out.append("cond = " + show(cond)); cond = ("r", "cond")
                step(slot)
                if cond and cond != "never" and wr & regs(cond):
                    r = next(iter(wr))
                    if r in live_out and reg.get(r) != ("r", r):
                        out.append("cond = " + show(cond)); cond = ("r", "cond")
            now[0] = set(live_out)
            for q in at_end():
                if q in reg and reg[q] != ("r", q):
                    if cond and cond != "never" and q in regs(cond):
                        out.append("cond = " + show(cond)); cond = ("r", "cond")
            ret = o == 0 and s == "ra"
            if ret:
                v = reg.get("v0", ("r", "v0")) if result(self.a) else None
                return out, ("ret", "return" + (" " + show(v) if v is not None else ""))
            for q in at_end(): put(q)
            if o == 0: return out, ("switch", show(jr), tables.get(p, []) or [])
            if o == 2: return out, ("goto", 0x80000000 | (w & 0x3FFFFFF) << 2)
            if cond == "never": return out, ("fall",)
            if cond is None: return out, ("goto", tgt)
            return out, ("if", cond, tgt)
        now[0] = set(live_out)
        for q in at_end(): put(q)
        return out, end

    def need_after(self, b, i, W, live_out, slots):
        lv = set(live_out)
        for k in reversed(range(i, len(b))):
            p = b[k]
            r, wr = info(W[p])
            if p in slots and k > 0 and self.call(W[p - 4]):
                lv -= {"v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7", "t8", "t9", "at", "hi", "lo"}
                lv |= set(self.args(b, p - 4, W))
            lv = (lv - wr) | r
        return lv

    # nesting: items in the order of the code
    def nest(self, items):
        out = []
        i = 0
        pos = {x[1]: k for k, x in enumerate(items) if x[0] == "L"}

        def inside(i, j):
            """nothing outside [i, j) jumps to a label in it (except its first)"""
            cnt = {}
            for x in items[i:j]:
                if x[0] == "if": cnt[x[2]] = cnt.get(x[2], 0) + 1
                if x[0] == "goto": cnt[x[1]] = cnt.get(x[1], 0) + 1
                if x[0] == "switch":
                    for t in x[2]: cnt[t] = cnt.get(t, 0) + 1
                if x[0] == "nested":
                    for t, n in x[4].items(): cnt[t] = cnt.get(t, 0) + n
            for x in items[i:j]:
                for t in ([x[1]] if x[0] == "L" else x[5] if x[0] == "nested" else []):
                    if self.ref.get(t, 0) != cnt.get(t, 0): return False
            return cnt

        # innermost first: loops, then ifs, until nothing changes
        changed = True
        while changed:
            changed = False
            pos = {}
            for k, x in enumerate(items):
                if x[0] == "L": pos[x[1]] = k
            best = None
            for k, x in enumerate(items):
                if x[0] == "if" or x[0] == "goto":
                    t = x[2] if x[0] == "if" else x[1]
                    if t in pos and pos[t] <= k:  # a loop
                        i0 = pos[t]
                        # (its head's label may be jumped to from inside and from before by falling only)
                        body = items[i0 + 1:k]
                        save = self.ref.get(t)
                        c = inside(i0 + 1, k)
                        if c is not False:
                            best = ("loop", i0, k)
                            break
                    elif x[0] == "if" and t in pos:
                        c = inside(k + 1, pos[t])
                        if c is not False:
                            if best is None or pos[t] - k < best[2] - best[1]: best = ("then", k, pos[t])
            if best is None: break
            kind, i0, k = best
            x = items[i0 if kind == "then" else k]
            if kind == "loop":
                t = items[i0][1]
                body = items[i0 + 1:k]
                self.ref[t] -= 1
                body = self.nest(body)
                node = ("nested", "loop", x[1] if x[0] == "if" else None, body, self.count(body), self.labels(body), t, items[k + 1][1] if k + 1 < len(items) and items[k + 1][0] == "L" else None)
                items[i0 + 1:k + 1] = [node]
            else:
                t = x[2]
                body = items[i0 + 1:k]
                els = None
                self.ref[t] -= 1
                last = [y for y in body if y[0] != "L" or self.ref.get(y[1], 0)]
                # else: the body ends with a jump further on
                if last and last[-1][0] == "goto" and last[-1][1] in pos and pos[last[-1][1]] > k and body[-1] is last[-1]:
                    m = last[-1][1]
                    c = inside(k + (0 if self.ref.get(t, 0) else 1), pos[m]) if not self.ref.get(t, 0) else False
                    if c is not False:
                        els = items[k + 1:pos[m]]
                        self.ref[m] -= 1
                        body = body[:-1]
                        node = ("nested", "if", neg(x[1]), body, self.count(body + els), self.labels(body + els), els)
                        items[i0:pos[m]] = [node]
                        changed = True
                        continue
                node = ("nested", "if", neg(x[1]), body, self.count(body), self.labels(body), None)
                items[i0:k] = [node]
            changed = True
        return items

    def count(self, body):
        cnt = {}
        for x in body:
            if x[0] == "if": cnt[x[2]] = cnt.get(x[2], 0) + 1
            if x[0] == "goto": cnt[x[1]] = cnt.get(x[1], 0) + 1
            if x[0] == "switch":
                for t in x[2]: cnt[t] = cnt.get(t, 0) + 1
            if x[0] == "nested":
                for t, n in x[4].items(): cnt[t] = cnt.get(t, 0) + n
        return cnt

    def labels(self, body):
        out = []
        for x in body:
            if x[0] == "L": out.append(x[1])
            if x[0] == "nested": out += x[5]
        return out

    def dump(self, items, d, brk=None):
        """statements, a line for several short ones"""
        line = ""
        pad = "  " * d

        def flush():
            nonlocal line
            if line: print(pad + line)
            line = ""

        def stmt(s):
            nonlocal line
            if not s: return
            if len(line) + len(s) > 110 - 2 * d: flush()
            line += ("; " if line else "") + s

        def jump(t): return "break" if t == brk and t is not None else "goto L%05X" % (t & 0xFFFFF)
        for x in items:
            if x[0] == "L":
                if self.ref.get(x[1], 0) and x[1] != brk: flush(); print("  " * (d - 1) + "L%05X:" % (x[1] & 0xFFFFF))
            elif x[0] == "s": stmt(x[1])
            elif x[0] == "goto": stmt(jump(x[1])); flush()
            elif x[0] == "if": stmt("if (%s) %s" % (show(x[1]), jump(x[2]))); flush()
            elif x[0] == "switch":
                flush()
                g = {}
                for n, t in enumerate(x[2]): g.setdefault(t, []).append(n)
                print(pad + "switch (%s) { %s }" % (x[1], "; ".join("%s: L%05X" % (",".join(map(str, n)), t & 0xFFFFF) for t, n in g.items())))
            elif x[0] == "nested" and x[1] == "loop":
                flush()
                print(pad + "do {")
                self.dump(x[3], d + 1, x[7])
                print(pad + "} while (%s)" % (show(x[2]) if x[2] else "1"))
            elif x[0] == "nested":
                flush()
                one = [y for y in x[3] if y[0] != "L" or self.ref.get(y[1], 0)]
                if len(one) == 1 and one[0][0] in ("s", "goto") and not x[6] and len(one[0][1] if one[0][0] == "s" else "") < 70:
                    print(pad + "if (%s) %s" % (show(x[2]), one[0][1] if one[0][0] == "s" else jump(one[0][1])))
                    continue
                print(pad + "if (%s) {" % show(x[2]))
                self.dump(x[3], d + 1, brk)
                if x[6]:
                    print(pad + "} else {")
                    self.dump(x[6], d + 1, brk)
                print(pad + "}")
        flush()


def dis(a):
    w = word(a)
    op, s, t, d, sa, f, im = w >> 26, R[w >> 21 & 31], R[w >> 16 & 31], R[w >> 11 & 31], w >> 6 & 31, w & 63, w & 0xFFFF
    si, bt = s16(im), "%05X" % ((a + 4 + s16(im) * 4) & 0xFFFFF)
    if not w: return "nop"
    if op == 0:
        if f in (0, 2, 3): return "%s %s,%s,%d" % ({0: "sll", 2: "srl", 3: "sra"}[f], d, t, sa)
        if f == 8: return "jr " + s
        if f == 9: return "jalr " + s
        if f in (4, 6, 7): return "%s %s,%s,%s" % ({4: "sllv", 6: "srlv", 7: "srav"}[f], d, t, s)
        if f in (12, 13): return ("syscall", "break")[f - 12]
        if 16 <= f < 20: return ("mfhi ", "mthi ", "mflo ", "mtlo ")[f - 16] + (s if f & 1 else d)
        if 24 <= f < 28: return "%s %s,%s" % (("mult", "multu", "div", "divu")[f - 24], s, t)
        n = {32: "add", 33: "addu", 34: "sub", 35: "subu", 36: "and", 37: "or", 38: "xor", 39: "nor", 42: "slt", 43: "sltu"}
        return "%s %s,%s,%s" % (n.get(f, "special%d" % f), d, s, t)
    if op == 1: return "%s %s,%s" % ("bgez" if w >> 16 & 1 else "bltz", s, bt)
    if op in (2, 3): return "%s %s" % (("j", "jal")[op - 2], ("%05X" % ((w & 0x3FFFFFF) << 2 & 0xFFFFF)) if op == 2 else name(0x80000000 | (w & 0x3FFFFFF) << 2))
    if op in (4, 5): return "%s %s,%s,%s" % (("beq", "bne")[op - 4], s, t, bt)
    if op in (6, 7): return "%s %s,%s" % (("blez", "bgtz")[op - 6], s, bt)
    if op == 15: return "lui %s,%#x" % (t, im)
    if op < 16: return "%s %s,%s,%s" % (("addi", "addiu", "slti", "sltiu", "andi", "ori", "xori")[op - 8], t, s, si if op < 12 else hex(im))
    if op == 18: return "gte %07x" % (w & 0x1FFFFFF) if w >> 25 & 1 else "%s %s,%d" % ({0: "mfc2", 2: "cfc2", 4: "mtc2", 6: "ctc2"}.get(w >> 21 & 31, "cop2"), t, w >> 11 & 31)
    n = {32: "lb", 33: "lh", 34: "lwl", 35: "lw", 36: "lbu", 37: "lhu", 38: "lwr", 40: "sb", 41: "sh", 42: "swl", 43: "sw", 46: "swr", 50: "lwc2", 58: "swc2"}
    return "%s %s,%#x(%s)" % (n.get(op, "op%d" % op), t, si, s)


if __name__ == "__main__":
    back = {v: k for k, v in SYM.items()}
    sys.setrecursionlimit(10000)
    args = sys.argv[1:]
    opts = [x for x in args if x.startswith("--")]
    todo = []
    for q in args:
        if q[0] == "@":
            text = open(os.path.join(ROOT, q[1:])).read()
            for m in re.finditer(r'(#ifndef NON_MATCHING\n)?INCLUDE_ASM\("[^"]*", (\w+)\)', text):
                if not m[1] or "--all" in opts: todo.append(m[2])
        elif not q.startswith("--"): todo.append(q)
    if "--native" in opts:
        for l in open(os.path.join(ROOT, "recomp/native.us.txt")):
            if not l.startswith("0x"): continue
            x = l.split()
            a, f = int(x[0], 16), fn(int(x[0], 16))
            f.text_quiet()
            stack = max([(k - f.frame) // 4 + 1 for k in f.loads if k >= f.frame + 16] or [0])
            most = max([int(r[1]) + 1 for r in f.lin[0] if r in ("a0", "a1", "a2", "a3")] + [stack])
            if most > int(x[2]): print("%s: %s arguments in native.us.txt, the original reads %d" % (x[1], x[2], most))
            if "v" in x[3:] and result(a) and RESULT[a]: print("%s: no result in native.us.txt, and callers read one" % x[1])
    for q in todo:
        a = back[q] if q in back else int(q.replace("func_", ""), 16)
        if "--who" in opts:
            # (hand-written code also calls with a branch: such a function may have to keep every register, and cannot be C then)
            bal = [p for p in range(0x80052070, 0x80060000, 4) if word(p) >> 26 == 1 and word(p) >> 20 & 1 and p + 4 + s16(word(p) & 0xFFFF) * 4 == a]
            who = sorted({name(FUNCS[max(0, sum(1 for x in FUNCS if x <= p) - 1)]) + (" (a branch)" if p in bal else "") for p in [*SITES.get(a, ()), *bal]})
            print("%s: %s" % (name(a), " ".join(who) or "nobody directly (a pointer, or never)"))
        elif "--asm" in opts:
            f = fn(a)
            print("%s" % name(a))
            L = ["%05X %s" % (x & 0xFFFFF, dis(x)) for x in range(a, f.e, 4)]
            for k in range(0, len(L), 5): print(" | ".join(x.ljust(26) for x in L[k:k + 5]).rstrip())
        else: fn(a).text()
