#!/usr/bin/env python3
"""The bench's cases: what is played in each (bench_main.c's args.txt).

    cases.py <SLUS_008.84> <disc.bin> <folder> [case...]      -> <folder>/<case>/args.txt

A: the first level, nobody plays. B to F: somebody presses buttons at random (the same ones each time). M: the movies.
L1 to L10: the other levels, played at random. Two thirds of the game's functions run in them (cover.py).
"""
import os
import random
import sys

FRAMES = {"A": 8000, "B": 4000, "C": 4000, "D": 5000, "E": 6000, "F": 6000, "M": 3000}
SEED = {"B": 7, "C": 11, "D": 23, "E": 31, "F": 47}
CASES = list(FRAMES) + ["L%d" % n for n in range(1, 11)]
MOVES = [0x10, 0x20, 0x40, 0x80, 0x90, 0x30]
BUTTONS = [0, 0, 0x4000, 0x8000, 0x2000, 0x1000, 0x800, 0x400]


def args(case, exe, disc):
    a = [exe, disc, "--frames", str(FRAMES.get(case, 5000)), "--every", "50", "--vram", "out.vram"]
    for p in ("300:0x4000", "600:0x4000", "900:0x8", "1200:0x4000", "1500:0x4000"): # (through the menus)
        a += ["--press", p]
    level = int(case[1:]) if case[0] == "L" else 0
    seed, f, n, waits = (100 + level, 1500, 60, [12, 25, 60, 90]) if level else (SEED.get(case), 1700, 56, [12, 12, 25, 60])
    if case == "M": a += ["--movies"]
    if level: a += ["--level", str(level)]
    if seed:
        random.seed(seed)
        for _ in range(n):
            a += ["--press", "%d:%#x" % (f, random.choice(MOVES) | random.choice(BUTTONS))]
            f += random.choice(waits)
    return a


if __name__ == "__main__":
    exe, disc, out = sys.argv[1:4]
    for c in sys.argv[4:] or CASES:
        os.makedirs(os.path.join(out, c), exist_ok=True)
        with open(os.path.join(out, c, "args.txt"), "w") as f:
            f.write("\n".join(args(c, os.path.abspath(exe), os.path.abspath(disc))) + "\n")
