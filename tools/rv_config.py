#!/usr/bin/env python3
"""Configuration for the RV32 translator (recomp/rv): addresses in SLUS_008.84, from tools/recomp.py's analysis.

    tools/rv_config.py <SLUS_008.84> <disc.bin> > recomp/rv/rv_config_us.h

Only addresses (where functions start, which code is reached by pointers, which accesses go to the scratchpad):
no code or data of the game.
"""
import io
import os
import sys
from contextlib import redirect_stderr

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import recomp as R  # noqa: E402

# hand-written routines that use $sp as a data register: [from, to)
PLAIN_SP = [(0x80052618, 0x800545B4), (0x800545B4, 0x80054B78), (0x8005A7E4, 0x8005B204), (0x8005B3A0, 0x8005B670)]


# words of the data in the range of RAM's addresses that are not pointers: a table of sound levels
NUMBERS = [0x8007DA4C]


def hand_written(insns, funcs):
    """Where the code is hand-written, and may pass anything in any register: the game's compiler never makes ADDI, ADD,
    SUB. Functions between such ones (at most 6) count too, and the overlay."""
    out = []
    last = -10
    for k, f in enumerate(funcs):
        if f.start >= 0x80160000:
            continue
        if any(insns[a].op in ("addi", "add", "sub") for a in range(f.start, f.end, 4) if a in insns.reach):
            if k - last <= 6:
                out[-1] = (out[-1][0], f.end)
            else:
                out.append((f.start, f.end))
            last = k
    return out


def main():
    exe, disc = sys.argv[1:3]
    prog = R.Program(open(exe, "rb").read())
    for line in open(os.path.join(R.ROOT, "config", "scratch_sites.us.txt")):
        line = line.split("#")[0].strip()
        if line:
            R.SCRATCH_SITES.add(int(line, 16))
    hard = set()
    for line in open(os.path.join(R.ROOT, "config", "io_sites.us.txt")):
        w = line.split("#")[0].split()
        if w:
            hard.add(int(w[0], 16))
    overlay = []
    for name, base, entries in R.OVERLAYS:
        prog.add_overlay(base, R.disc_file(prog, disc, name))
        overlay += entries
    insns = R.scan(prog)
    ents, names = R.load_entries(prog)
    ents |= {0x8005E210} | set(overlay)
    taken = R.address_taken(prog, insns)
    stubs = [a for a, i in insns.items() if i.w == 0x240A00A0 and a + 8 in insns and
             insns[a + 4].w == 0x01400008 and insns[a + 8].w == 0x24090013]
    setjmp = [a + 8 for a, i in insns.items() if i.kind == "jal" and i.target in stubs]
    ents |= set(setjmp)
    for base, data in prog.segments[1:]:
        ents |= {t for t in taken if base <= t < base + len(data) and t in insns and
                 (insns[t].w & 0xFFFF8000) == 0x27BD8000}
    for t in taken:
        p = insns.get(t - 8)
        if p is not None and p.kind == "jr" and p.rs == R.RA:
            ents.add(t)
    with redirect_stderr(io.StringIO()):
        insns.reach = R.reachable(insns, ents, taken)
        funcs = R.build_functions(insns, ents, taken)
        fstarts = {e for f in funcs for e in f.entries}
        ptrs = {i.w for i in insns.values() if i.w in fstarts}
        em = R.Emitter(prog, insns, funcs, names, taken | ptrs, set(overlay) | {0x8005E210} | set(setjmp))
        em.flow = R.RegFlow(em)
        em.flow.run()
        live = R.flag_live_sites(insns, funcs)
        known = set()
        facts = set()
        for f in funcs:
            em.emit_func_body(f)
            known |= set(R.KNOWN_SCRATCH)
            for pc, regs in em.label_consts.items():
                facts |= {(pc, r, v) for r, v in regs.items() if R.SCR_LO <= v < R.SCR_HI and 0 < r < 32}

    def table(name, addrs, what):
        addrs = sorted(addrs)
        print("/* %s */\nstatic const uint32_t %s[] = {" % (what, name))
        for k in range(0, len(addrs), 10):
            print("    " + " ".join("0x%08X," % a for a in addrs[k:k + 10]))
        print("};\n#define %s_N %d\n" % (name.upper(), len(addrs)))

    def ranges(name, rs, what):
        print("/* %s */\nstatic const uint32_t %s[][2] = {%s};\n#define %s_N %d\n" % (
            what, name, ", ".join("{0x%08X, 0x%08X}" % r for r in rs), name.upper(), len(rs)))

    print("/* Made by tools/rv_config.py for SLUS_008.84 (USA Rev 1): addresses only. */\n#pragma once\n#include <stdint.h>\n")
    ranges("rv_code", [c for c in R.CODE], "where the code is")
    print("/* its instructions */\n#define RV_WORDS %du\n" % (sum(hi - lo for lo, hi in R.CODE) // 4))
    ranges("rv_data_in_code", R.DATA_IN_TEXT, "data between it")
    ranges("rv_plain_sp", PLAIN_SP, "routines with $sp as a data register")
    ranges("rv_hand", hand_written(insns, funcs) + [(b, b + len(d)) for b, d in prog.segments[1:]], "hand-written code, the overlay")
    table("rv_funcs", {f.start for f in funcs}, "function starts")
    table("rv_labels", {t for t in taken | ents | fstarts if t in insns}, "code reached through pointers")
    table("rv_io", hard, "accesses to the hardware's registers")
    table("rv_known", known, "accesses that always go to the scratchpad")
    print("/* registers that always hold a scratchpad address at a label: the label, the register << 16 | the offset */")
    print("static const uint32_t rv_facts[][2] = {")
    fs = sorted(facts)
    for k in range(0, len(fs), 5):
        print("    " + " ".join("{0x%08X, 0x%06X}," % (pc, r << 16 | v - R.SCR_LO) for pc, r, v in fs[k:k + 5]))
    print("};\n#define RV_FACTS_N %d\n" % len(fs))
    table("rv_flag_live_at", live or [], "GTE commands whose FLAG is read")
    sites = [l.split("#")[0].split() for l in open(os.path.join(R.ROOT, "config", "ptr_sites.us.txt"))]
    table("rv_ptr24_at", [int(w[0], 16) for w in sites if w[1:] == ["pointer"]],
          "addresses made of a word's low 24 bits (config/ptr_sites.us.txt)")
    table("rv_tag_at", [int(w[0], 16) | (w[2] == "rt") for w in sites if w[1:2] == ["tag"]],
          "a top byte put over an address (+ 1: the one in rt)")
    table("rv_sign_at", [int(w[0], 16) for w in sites if w[1:] == ["sign"]], "an address told from a number by its sign")
    table("rv_mixed_at", [int(w[0], 16) for w in sites if w[1:] == ["mixed"]], "bits put into a number that $gp is XORed with")
    table("rv_mark_at", [int(w[0], 16) for w in sites if w[1:] == ["mark"]], "addresses loaded or stored with the top bit on")
    table("rv_marked_at", [int(w[0], 16) for w in sites if w[1:] == ["marked"]], "accesses through such a one")
    table("rv_link_at", [int(w[0], 16) for w in sites if w[1:] == ["link"]], "addresses stored in 24 bits")
    regs = "zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra".split()
    unset = [l.split("#")[0].split() for l in open(os.path.join(R.ROOT, "config", "unset_regs.us.txt"))]
    print("/* registers the game uses without having set them (config/unset_regs.us.txt): before this instruction, that one is this\n * (32 and more: a word of the stack) */")
    print("static const uint32_t rv_unset[][3] = {%s};" % ", ".join("{0x%08X, %d, 0x%X}" % (int(w[0], 16), 32 + int(w[1][3:], 0) if w[1][:3] == "sp+" else regs.index(w[1]), int(w[2], 0) & 0xFFFFFFFF) for w in unset if w))
    table("rv_numbers", NUMBERS, "words of the data that look like pointers and are numbers")
    ram = range(0x80010000, 0x80200000, 4)
    table("rv_overlay_ptrs", [b + k for b, d in prog.segments[1:] for k in range(0, len(d) - 3, 4)
                              if b + k not in insns.reach and int.from_bytes(d[k:k + 4], "little") in ram],
          "pointers in the overlay's data")
    hle = []
    for line in open(R.HLE_FILE):
        w = line.split("#")[0].split()
        if len(w) >= 2:
            hle.append((int(w[0], 0), w[1], "wrap" in w[2:]))
    print("/* functions replaced by the runtime's (hle.us.txt): X(address, name, the original is called too) */")
    print("#define RV_HLE(X) \\\n    " + " \\\n    ".join("X(0x%08X, %s, %d)" % h for h in sorted(hle)))
    native = [l.split("#")[0].split() for l in open(os.path.join(R.ROOT, "recomp", "native.us.txt"))]
    print("/* decompiled functions (native.us.txt): X(address, name, arguments, a result, may run twice) */")
    print("#define RV_NATIVE(X) \\\n    " + " \\\n    ".join(
        "X(%s, %s, %s, %d, %d)" % (w[0], w[1], w[2], "v" not in w[3:], "hw" not in w[3:]) for w in sorted(filter(None, native))))


if __name__ == "__main__":
    main()
