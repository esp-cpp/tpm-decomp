#!/usr/bin/env python3
"""The bench's cases: what is played in each (bench_main.c's args.txt).

    cases.py <SLUS_008.84> <disc.bin> <folder> [case...]      -> <folder>/<case>/args.txt

A: the first level, nobody plays. B to F: somebody presses buttons at random (the same ones each time). M: the movies.
L1 to L10: the other levels, played at random. T1 to T3: somebody in the title's menus, with a memory card. P1 to P4:
somebody who keeps opening the menus in a level. S1, S2: a level (S2: the last one) is over, the game is saved and loaded.
Four fifths of the game's functions run in them (cover.py). The frames are those of the original's timing (check.sh, or a
build with -DRV_NO_NATIVE -DRV_COUNT); without the counting, the title comes up later.
"""
import os
import random
import sys

FRAMES = {"A": 8000, "B": 4000, "C": 4000, "D": 5000, "E": 6000, "F": 6000, "M": 3000}
SEED = {"B": 7, "C": 11, "D": 23, "E": 31, "F": 47}
CASES = list(FRAMES) + ["L%d" % n for n in range(1, 11)] + ["T1", "T2", "T3", "P1", "P2", "P3", "P4", "S1", "S2"]
MOVES = [0x10, 0x20, 0x40, 0x80, 0x90, 0x30]
BUTTONS = [0, 0, 0x4000, 0x8000, 0x2000, 0x1000, 0x800, 0x400]


CROSS, TRIANGLE, CIRCLE, SQUARE, START, SELECT = 0x4000, 0x1000, 0x2000, 0x8000, 8, 1
UP, RIGHT, DOWN, LEFT = 0x10, 0x20, 0x40, 0x80


def menus(case):
    """what is pressed when: (frame, buttons)"""
    random.seed(case)
    out, f = [], 420 if case[0] == "T" else 1700

    def press(*keys, wait=24):
        nonlocal f
        for k in keys: out.append((f, k)); f += wait
    if case[0] == "S": # (over at 1600: what is asked then, some of it wrong, a few times; then the title's Load Game)
        for part in range(3):
            f = 1600 + 1400 * part + 60
            while f < 1600 + 1400 * part + 900: press(random.choice([CROSS, CROSS, CROSS, UP, DOWN, DOWN, LEFT, RIGHT, SQUARE]), wait=random.choice([20, 30, 40]))
        while f < 5900: press(random.choice([START, UP, DOWN, DOWN, CROSS, CROSS, TRIANGLE]), wait=30)
    while f < 5900:
        if case[0] == "T": # (the title's list: New Game, Load Game, Options, Music Video. In: a page, some moves there, out)
            page = {"T1": 2, "T2": 1, "T3": 2}[case]
            press(*[UP] * 4, *[DOWN] * page, CROSS, wait=20)
            if case == "T3": press(*[DOWN] * random.choice([5, 6, 7]), CROSS, wait=16) # (Vibration, Controls, Credits)
            for _ in range(random.randint(10, 30)):
                press(random.choice([UP, DOWN, DOWN, LEFT, LEFT, RIGHT, RIGHT, CROSS, CROSS, SQUARE, CIRCLE]), wait=random.choice([14, 20, 30]))
            press(TRIANGLE, TRIANGLE, wait=50)
        else: # (the menu, some moves in it, out of it, some steps)
            press(random.choice([START, START, SELECT]), wait=40)
            for _ in range(random.randint(4, 14)):
                press(random.choice([UP, DOWN, DOWN, LEFT, RIGHT, CROSS, CROSS, CROSS, TRIANGLE, CIRCLE, SQUARE]), wait=random.choice([14, 20, 30]))
            press(TRIANGLE, TRIANGLE, TRIANGLE, wait=20)
            for _ in range(random.randint(2, 6)): press(random.choice(MOVES) | random.choice(BUTTONS), wait=random.choice([25, 60]))
    return out


def args(case, exe, disc):
    if case[0] in "TPS":
        a = [exe, disc, "--frames", "6000", "--every", "50", "--vram", "out.vram", "--card", "card.mcd"] # (the title is there at frame 300)
        if case[0] in "PS":
            for p in ("300:0x4000", "600:0x4000", "900:0x8", "1200:0x4000", "1500:0x4000"): a += ["--press", p]
            a += ["--level", {"P1": "0", "P2": "2", "P3": "5", "P4": "8", "S1": "1", "S2": "10"}[case]]
        if case[0] == "S":
            for f in (1600, 3000, 4400): a += ["--at", "%d:800B6AD8=3" % f]
        for p in menus(case): a += ["--press", "%d:%#x" % p]
        return a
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
        if os.path.exists(os.path.join(out, c, "card.mcd")): os.unlink(os.path.join(out, c, "card.mcd")) # (a new one each time)
        with open(os.path.join(out, c, "args.txt"), "w") as f:
            f.write("\n".join(args(c, os.path.abspath(exe), os.path.abspath(disc))) + "\n")
