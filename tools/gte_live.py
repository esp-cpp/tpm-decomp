#!/usr/bin/env python3
"""Which of the GTE's registers does somebody still read after a function has returned?

    tools/gte_live.py 80059C04 ...        for each register: the instructions that read what the function has left there
    tools/gte_live.py --paths 80059C04    and how one gets to them: returns (ret) and calls

C that computes without the GTE leaves other values in its registers than the original. That is all right if nobody reads
them before they are written again. This follows every path from where the function returns, through all of the original's
code (what is C now does the same). It knows more paths than there are: a call through a pointer can go to any function
whose address is somewhere, and a function returns to all of its callers. So "nobody" is certain, and what it lists has to
be looked at: a command reads registers whose part of the result is not used, or that it multiplies by 0. FLAG is left out:
the commands before a cfc2 of it set it.
"""
import bisect
import collections
import os
import sys

args = sys.argv[1:]
sys.argv = sys.argv[:1]
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import recomp as R

NAMES = ("VXY0 VZ0 VXY1 VZ1 VXY2 VZ2 RGBC OTZ IR0 IR1 IR2 IR3 SXY0 SXY1 SXY2 SXYP SZ0 SZ1 SZ2 SZ3 RGB0 RGB1 RGB2 RES1 "
         "MAC0 MAC1 MAC2 MAC3 IRGB ORGB LZCS LZCR R11R12 R13R21 R22R23 R31R32 R33 TRX TRY TRZ L11L12 L13L21 L22L23 L31L32 "
         "L33 RBK GBK BBK LR1LR2 LR3LG1 LG2LG3 LB1LB2 LB3 RFC GFC BFC OFX OFY H DQA DQB ZSF3 ZSF4 FLAG").split()
N = {n: k for k, n in enumerate(NAMES)}


def m(names):
    return sum(1 << N[n] for n in names.split())


# What an instruction does to them, as steps one after the other, each a list of (written, read). None: the CPU gets it. One
# register to another: it is only moved on (the last points, depths and colors).
MACIR = "MAC1 MAC2 MAC3 IR1 IR2 IR3"
FC = "RFC GFC BFC"
MOVES = [1 << N[n] for n in "SXY0 SXY1 SXY2 SZ0 SZ1 SZ2 SZ3 RGB0 RGB1 RGB2".split()]
PUSH = [[("RGB0", "RGB1")], [("RGB1", "RGB2")], [("RGB2", "MAC1 MAC2 MAC3 RGBC")]]


def command(w):
    f = w & 63
    if f in (0x01, 0x30):  # RTPS, RTPT
        o = []
        for k in range(1 if f == 1 else 3):
            s = "R11R12 R13R21 R22R23 R31R32 R33 TRX TRY TRZ VXY%d VZ%d" % (k, k)
            o += [[(MACIR, s)], [("SZ0", "SZ1")], [("SZ1", "SZ2")], [("SZ2", "SZ3")], [("SZ3", s)], [("SXY0", "SXY1")],
                  [("SXY1", "SXY2")], [("SXY2 SXYP", s + " OFX OFY H")], [("MAC0", s + " H OFY DQA DQB")]]
        return o + [[("IR0", s + " H DQA DQB")]]
    if f == 0x12:  # MVMVA
        t = ["TRX TRY TRZ", "RBK GBK BBK", FC, ""][w >> 13 & 3].split()
        r = ["R11R12 R13R21 R22R23 R31R32 R33", "L11L12 L13L21 L22L23 L31L32 L33", "LR1LR2 LR3LG1 LG2LG3 LB1LB2 LB3"][w >> 17 & 3].split()
        v = ["VXY0 VZ0", "VXY1 VZ1", "VXY2 VZ2", "IR1 IR2 IR3"][w >> 15 & 3]
        return [[("MAC%d IR%d" % (k + 1, k + 1), " ".join([v, r[a], r[b]] + t[k:k + 1])) for k, (a, b) in enumerate(((0, 1), (1, 2), (3, 4)))]]
    one = {0x06: ("MAC0", "SXY0 SXY1 SXY2"), 0x0C: (MACIR, "IR1 IR2 IR3 R11R12 R22R23 R33"), 0x28: (MACIR, "IR1 IR2 IR3"),
           0x2D: ("MAC0 OTZ", "ZSF3 SZ1 SZ2 SZ3"), 0x2E: ("MAC0 OTZ", "ZSF4 SZ0 SZ1 SZ2 SZ3")}
    if f in one:
        return [[one[f]]]
    color = {0x10: "RGBC IR0 " + FC, 0x11: "IR0 IR1 IR2 IR3 " + FC, 0x29: "RGBC IR0 IR1 IR2 IR3 " + FC, 0x2A: "RGB0 IR0 " + FC,
             0x3D: "IR0 IR1 IR2 IR3", 0x3E: "IR0 IR1 IR2 IR3 MAC1 MAC2 MAC3"}
    return ([[(MACIR, color[f])]] + PUSH) * (3 if f == 0x2A else 1)


def write(r):
    n = NAMES[r]
    if n == "SXYP":
        return [[("SXY0", "SXY1")], [("SXY1", "SXY2")], [("SXY2 SXYP", "")]]
    return {"IRGB": [[("IR1 IR2 IR3", "")]], "LZCS": [[("LZCS LZCR", "")]], "ORGB": [], "LZCR": []}.get(n, [[(n, "")]])


def read(r):
    n = NAMES[r]
    return [] if n == "FLAG" else [[(None, {"SXYP": "SXY2", "IRGB": "IR1 IR2 IR3", "ORGB": "IR1 IR2 IR3"}.get(n, n))]]


prog = R.Program(open(os.path.join(R.ROOT, "disks/us/SLUS_008.84"), "rb").read())
ents, _ = R.load_entries(prog)
INS = R.scan(prog)
taken = R.address_taken(prog, INS)
INS.reach = R.reachable(INS, ents, taken)
quiet, sys.stderr = sys.stderr, open(os.devnull, "w")
starts = sorted((f.start, f) for f in R.build_functions(INS, ents, taken))
sys.stderr = quiet
STEPS = {}
for a, i in INS.items():
    if a in INS.reach:
        o = {"cop2": lambda: command(i.w & 0x1FFFFFF), "mtc2": lambda: write(i.rd), "ctc2": lambda: write(32 + i.rd),
             "mfc2": lambda: read(i.rd), "cfc2": lambda: read(32 + i.rd), "lwc2": lambda: write(i.rt), "swc2": lambda: read(i.rt)}.get(i.op)
        if o:
            STEPS[a] = [[(None if d is None else m(d), m(s)) for d, s in step] for step in o()]


def after(a, held):
    """the registers (bits) with something of the function's in them, after this instruction; and is any of that read?"""
    reads = 0
    for step in STEPS.get(a, ()):
        new = held
        for d, s in step:
            if d is not None:
                new &= ~d
            if s & held:
                if d in MOVES and s in MOVES:
                    new |= d
                else:
                    reads |= s & held  # (what is computed from it is not followed)
        held = new
    return held, reads


def links(i):
    return i.kind == "jal" or i.op in ("bgezal", "bltzal")


def body(e):
    """{an instruction (with its delay slot's) of the function: (what, where it goes on)}"""
    seen, work = {}, [e]
    while work:
        a = work.pop()
        if a in seen or a not in INS:
            continue
        i = INS[a]
        if links(i) or i.kind == "jalr":
            seen[a] = ("call", [i.target] if links(i) else POINTERS)
            work.append(a + 8)
            continue
        if i.kind == "branch":
            always = (i.op == "beq" and i.rs == i.rt) or (i.op in ("bgez", "blez") and i.rs == 0)
            seen[a] = ("branch", [i.target] + ([] if always else [a + 8]))
        elif i.kind == "jump":
            seen[a] = ("branch", [i.target])
        elif i.kind == "jr":
            f = starts[bisect.bisect_right(starts, a, key=lambda x: x[0]) - 1][1]
            seen[a] = ("return", [] if i.rs == R.RA else [t for t in f.jr_targets if t in INS.reach])
        else:
            seen[a] = ("", [a + 4])
        work += seen[a][1]
    return seen


ENTRIES = {e for e in set(ents) | {i.target for a, i in INS.items() if a in INS.reach and links(i)} | {f[0] for f in starts} if e in INS.reach}
POINTERS = sorted(ENTRIES & taken)
BODY = {e: body(e) for e in ENTRIES}
callers = collections.defaultdict(list)
for e in ENTRIES:
    for a, (what, to) in BODY[e].items():
        if what == "call":
            for t in to:
                callers[t].append((e, a))
matters = {e for e in ENTRIES if any(a in STEPS or (w and a + 4 in STEPS) for a, (w, _) in BODY[e].items())}
while True:  # (and who calls one)
    more = {e for t in matters for e, _ in callers[t]} - matters
    if not more:
        break
    matters |= more
keeps = {}  # which registers can still be the same after a function,
wants = {}  # and which ones it reads as they were


def through(t, held):
    """what is left of `held` when the function is over"""
    if t not in matters:
        return held
    return sum(1 << r for r in range(64) if held >> r & 1 and keeps[t] >> r & 1)


def solve():
    for t in matters:
        keeps[t] = wants[t] = 0
    changed = True
    while changed:
        changed = False
        for t in matters:
            state, work, out, use = {t: (1 << 64) - 1}, [t], 0, 0
            while work:
                a = work.pop()
                what, to = BODY[t].get(a, ("", []))
                held, r = after(a, state[a])
                use |= r
                if what:
                    held, r = after(a + 4, held)
                    use |= r
                if what == "return":
                    out |= held
                if what == "call":
                    use |= held & _or(wants.get(c, 0) for c in to)
                    held, to = _or(through(c, held) for c in to if c in ENTRIES), [a + 8]
                for n in to:
                    if held & ~state.get(n, 0):
                        state[n] = state.get(n, 0) | held
                        work.append(n)
            if out & ~keeps[t] or use & ~wants[t]:
                keeps[t] |= out
                wants[t] |= use
                changed = True


def _or(values):
    r = 0
    for v in values:
        r |= v
    return r


def readers(f, reg):
    """{instruction: how one gets there}"""
    found, seen, returned = {}, set(), set()
    work = collections.deque((e, a + 8, reg, True, "ret %05X" % (a + 8 & 0xFFFFF)) for e, a in callers[f])
    while work:
        e, a, reg, up, way = work.popleft()  # (up: not in something that was called on the way)
        if (e, a, reg, up) in seen or a not in BODY[e]:
            continue
        seen.add((e, a, reg, up))
        what, to = BODY[e][a]
        held = reg
        for x in (a, a + 4) if what else (a,):
            if held:
                held, r = after(x, held)
                if r:
                    found.setdefault(x, way)
        if not held:
            continue
        if what == "return" and up and (e, held) not in returned:
            returned.add((e, held))
            work.extend((c, b + 8, held, True, way + " ret %05X" % (b + 8 & 0xFFFFF)) for c, b in callers[e])
        if what == "call":
            work.extend((t, t, held, False, way + " call %05X" % (t & 0xFFFFF)) for t in to if wants.get(t, 0) & held)
            left = _or(through(t, held) for t in to if t in ENTRIES)
            if left:
                work.append((e, a + 8, left, up, way))
        else:
            work.extend((e, t, held, up, way) for t in to)
    return found


solve()
for f in args:
    if f == "--paths":
        continue
    f = int(f, 16)
    nobody = []
    for r, name in enumerate(NAMES[:-1]):
        if name in ("SXYP", "IRGB", "ORGB", "RES1"):
            continue
        found = readers(f, 1 << r)
        if not found:
            nobody.append(name)
            continue
        print("%08X %-6s %s" % (f, name, " ".join("%05X" % (x & 0xFFFFF) for x in sorted(found))))
        if "--paths" in args:
            for x, way in sorted(found.items()):
                print("    %05X: %s" % (x & 0xFFFFF, way))
    print("%08X nobody reads: %s" % (f, " ".join(nobody)))
