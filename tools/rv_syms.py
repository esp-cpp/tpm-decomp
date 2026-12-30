#!/usr/bin/env python3
"""The game's names for decompiled C that runs beside the translated code (recomp/rv/rv_syms_us.S): its variables are
places in guest RAM, and so are its functions that are still translated (rv.h: a jump to their code is there).

    tools/rv_syms.py <nm> <object files of src/> > recomp/rv/rv_syms_us.S

Only what the objects need: run it again when a function is added to recomp/native.us.txt. Names and addresses only.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
# The game has these too, but a name is one for the whole program: they are the host's C library's, which does the same
# (GCC calls memcpy and memset itself, for structures)
HOST = {"memcpy", "memset", "memmove", "memcmp", "strcmp", "strncmp", "strcpy", "strncpy", "strcat", "strlen", "sprintf"}


def main():
    nm, objs = sys.argv[1], sys.argv[2:]
    native = {l.split()[1] for l in open(os.path.join(ROOT, "recomp", "native.us.txt")) if l.startswith("0x")}
    syms = {}
    for f in ("symbols.psyq.us.txt", "symbols.us.txt"):
        for m in re.finditer(r"^(\w+)\s*=\s*0x([0-9A-Fa-f]+)", open(os.path.join(ROOT, "config", f)).read(), re.M):
            syms[m[1]] = int(m[2], 16)
    cfg = open(os.path.join(ROOT, "recomp", "rv", "rv_config_us.h")).read()
    funcs = {int(a, 16) for a in re.findall(r"0x(\w+)", re.search(r"rv_funcs\[\] = \{(.*?)\}", cfg, re.S)[1])}
    lo, hi = (int(x, 16) for x in re.search(r"rv_code\[\]\[2\] = \{\{0x(\w+), 0x(\w+)\}", cfg).groups())
    hand = re.search(r"rv_hand\[\]\[2\] = \{(.*?)\};", cfg)[1]
    hand = [(int(a, 16), int(b, 16)) for a, b in re.findall(r"\{0x(\w+), 0x(\w+)\}", hand)]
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
        defined |= {l.split()[2] for l in out.split("\n") if len(l.split()) == 3 and l.split()[1] in "TDBRtdbr"}
    need = set()
    while want:
        n = want.pop()
        done.add(n)
        sec = n if n.startswith(".") else ".text." + n
        for u in uses.get(sec, ()):
            if u.startswith(".L") or u in done or u in ("*ABS*",):
                continue
            if "." in u or u in defined: # (a section; a part of a function GCC made, or a static one it calls; C that is not in native.us.txt)
                want.add(u)
            else:
                need.add(u)
    print("/* Made by tools/rv_syms.py: the game's names in the decompiled functions that run. Names and addresses only. */")
    print("""#if defined(RV_INTERP) && defined(__XTENSA__)
/* An ESP32-S3: guest RAM is where the platform has put it (sdk/tpm_engine.cpp), and a function's name a stub for it
 * (rv_in_xtensa.S) */
    .globl g_ram
    .set g_ram, 0x3D000000
.macro VAR name, at
    .globl \\name
    .set \\name, g_ram + \\at
.endm
    .section .text.in_stubs, "ax"
.macro FUNC name, at
    .align 4
    .globl \\name
    .type \\name, @function
\\name:
    entry a1, 64
    movi a8, g_ram + \\at
    movi a9, in_stub_common
    jx a9
.endm
.macro HAND name, at
    FUNC \\name, \\at
.endm
#else
/* Guest RAM (a part of its own in a platform's save states). Its pointers are the host's: at a multiple of its size, in
 * the first 4 MB of 16, and the scratchpad (g_rv_page) in the first 8 of the same (rv.h) */
    .section .bss.g_ram, "aw", @nobits
    .balign 0x200000
    .globl g_ram
    .type g_ram, @object
    .size g_ram, 0x200000
g_ram:
    .skip 0x200000
/* the game's variables in it, and its functions: called there too (rv.h) */
.macro VAR name, at
    .globl \\name
    .set \\name, g_ram + \\at
.endm
.macro FUNC name, at
    VAR \\name, \\at
.endm
/* a hand-written function */
.macro HAND name, at
    .section .text.\\name, "ax"
    .globl \\name
    .type \\name, @function
\\name:
    la t1, g_ram + \\at + 8
    lui t0, %hi(g_rv_call)
    lw t0, %lo(g_rv_call)(t0)
    jr t0
.endm
#endif
""")
    for n in sorted(need):
        m = re.match(r"(?:D|func)_([0-9A-F]{8})$", n)
        a = int(m[1], 16) if m else syms.get(n)
        if n in ("g_ram", "g_rv_page", "rv_waits", "leftOver") or n in HOST:
            continue
        if a is None:
            print("rv_syms.py: %s? (not of the game: left to the linker)" % n, file=sys.stderr)
            continue
        # (a variable between two of them can have an address that is listed as a function's: D_80059AC4)
        is_hand = any(x <= a < y for x, y in hand) and (a in funcs or n.startswith("func_")) and not n.startswith("D_")
        if lo <= a < hi and a not in funcs and not is_hand and not n.startswith("D_"):
            sys.exit("rv_syms.py: %s is no function's start" % n)
        print("%s %s, 0x%X" % ("HAND" if is_hand else "FUNC" if a in funcs and not n.startswith("D_") else "VAR", n, a & 0x1FFFFF))


main()
