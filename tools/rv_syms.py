#!/usr/bin/env python3
"""The game's names for decompiled C that runs beside the translated code (recomp/rv/rv_syms_us.S): its variables are
places in guest RAM, its functions still to be decompiled are calls into the translated code.

    tools/rv_syms.py <nm> <object files of src/> > recomp/rv/rv_syms_us.S

Only what the objects need: run it again when a function is added to recomp/native.us.txt. Names and addresses only.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")


def main():
    nm, objs = sys.argv[1], sys.argv[2:]
    native = {l.split()[1] for l in open(os.path.join(ROOT, "recomp", "native.us.txt")) if l.startswith("0x")}
    syms = {}
    for f in ("symbols.psyq.us.txt", "symbols.us.txt"):
        for m in re.finditer(r"^(\w+)\s*=\s*0x([0-9A-Fa-f]+)", open(os.path.join(ROOT, "config", f)).read(), re.M):
            syms[m[1]] = int(m[2], 16)
    cfg = open(os.path.join(ROOT, "recomp", "rv", "rv_config_us.h")).read()
    code = re.findall(r"\{0x(\w+), 0x(\w+)\}", re.search(r"rv_code\[\]\[2\] = (.*?);", cfg, re.S)[1])
    code = [(int(a, 16), int(b, 16)) for a, b in code]
    # what the wanted functions use: each is in a section of its own (-ffunction-sections), with its relocations
    want, done, uses, defined = set(native), set(), {}, set()
    for o in objs:
        out = subprocess.run([nm.replace("-nm", "-objdump"), "-r", o], capture_output=True, text=True, check=True).stdout
        sec = None
        for l in out.split("\n"):
            m = re.match(r"RELOCATION RECORDS FOR \[(.*)\]", l)
            if m:
                sec = m[1]
                continue
            w = l.split()
            if sec and len(w) == 3 and re.match(r"[0-9a-f]{8}$", w[0]):
                uses.setdefault(sec, set()).add(re.split(r"[+-]0x", w[2])[0])
        out = subprocess.run([nm, o], capture_output=True, text=True, check=True).stdout
        defined |= {l.split()[2] for l in out.split("\n") if len(l.split()) == 3 and l.split()[1] in "TDBR"}
    need = set()
    while want:
        n = want.pop()
        done.add(n)
        sec = n if n.startswith(".") else ".text." + n
        for u in uses.get(sec, ()):
            if u.startswith(".L") or u in done or u in ("*ABS*",):
                continue
            if u.startswith(".") or (u in defined and u in native):
                want.add(u)
            else:
                need.add(u)
    print("/* Made by tools/rv_syms.py: the game's names in the decompiled functions that run. Names and addresses only. */")
    print("""/* Guest RAM (a part of its own in a platform's save states). Its pointers are the host's: at a multiple of its size, in
 * the first 4 MB of 16, and the scratchpad (g_rv_page) in the first 8 of the same (rv.h) */
    .section .bss.g_ram, "aw", @nobits
    .balign 0x200000
    .globl g_ram
    .type g_ram, @object
    .size g_ram, 0x200000
g_ram:
    .skip 0x200000
/* the game's variables in it */
.macro VAR name, at
    .globl \\name
    .set \\name, g_ram + \\at
.endm""")
    print("/* functions that are translated: by their code's place in the map (g_rv_call: rv_xlate.c) */")
    print(".macro FUNC name, word\n    .section .text.\\name, \"ax\"\n    .globl \\name\n    .type \\name, @function\n\\name:")
    print("    lui t1, %hi(g_rv_map + 4 * \\word)\n    lw t1, %lo(g_rv_map + 4 * \\word)(t1)")
    print("    lui t0, %hi(g_rv_call)\n    lw t0, %lo(g_rv_call)(t0)\n    jr t0\n.endm\n")
    for n in sorted(need):
        m = re.match(r"(?:D|func)_([0-9A-F]{8})$", n)
        a = int(m[1], 16) if m else syms.get(n)
        if a is None:
            print("rv_syms.py: %s? (not of the game: left to the linker)" % n, file=sys.stderr)
            continue
        at = 0
        for lo, hi in code:
            if lo <= a < hi:
                print("FUNC %s, %d" % (n, at + (a - lo) // 4))
                break
            at += (hi - lo) // 4
        else:
            print("VAR %s, 0x%X" % (n, a & 0x1FFFFF))


main()
