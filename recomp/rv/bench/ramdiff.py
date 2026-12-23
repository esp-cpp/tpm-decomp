"""ramdiff.py REF_DIR RV_DIR [MOST]: guest RAM of a run of the C and of the translated code (bench_main.c's --snap, cmp.sh
with ARGS="--snap snap.bin 0"), checkpoint by checkpoint. The translated game's pointers are the host's and its return
addresses its own: those are the same when they are the same place. What else differs is printed, each word once (not the
stacks: a saved register nothing reads again is not kept; nor the start's code, rv_rt.c's patches)."""
import struct
import sys

SKIP = ((0x801FC000, 0x80200000), (0x8007BC00, 0x8007C480), (0x8005E210, 0x8005E280))
SIZE = 16 + 0x200000 + 0x400
ref, rv = sys.argv[1:3]
most = int(sys.argv[3]) if len(sys.argv) > 3 else 60
lines = open(rv + "/rv.map").read().split("\n")
base = int(lines[0], 16)
code = {}
for l in lines[1:]:
    if l:
        g, h = l.split()
        code.setdefault(base + int(h, 16), set()).add(int(g, 16))


def same(x, y, ram, scr):
    """'' when x (the C's) and y are the same thing, or what is odd about them"""
    if x == y:
        return "a guest pointer?" if 0x80010000 <= x < 0x80200000 else ""
    if x in code.get(y, ()):
        return ""
    for lo, size, host in ((0x80000000, 0x200000, ram), (0xA0000000, 0x200000, ram), (0, 0x200000, ram), (0x1F800000, 0x400, scr)):
        if 0 <= x - lo <= size and y == host + x - lo:
            return ""
    lx, ly = x & 0xFFFFFF, y & 0xFFFFFF
    low = ly == (ram & 0xFFFFFF) + lx or (0x800000 <= lx < 0x800400 and ly == (scr & 0xFFFFFF) + lx - 0x800000)
    if low and x >> 24 == y >> 24:
        return ""
    if low and x >> 31 and y >> 24 == 0x80 | ram >> 24:
        return "" # (marked by its top bit)
    if x & 0xFF == y & 0xFF and (y >> 8) in ((x >> 8) + (ram & 0xFFFFFF), (x >> 8) - 0x800000 + (scr & 0xFFFFFF)):
        return "" # (24 bits, and a byte below)
    if any(x & (1 << k) - 1 == y & (1 << k) - 1 and (y - x) & 0xFFFFFFFF == ram << k & 0xFFFFFFFF for k in (9, 10, 11)):
        return "" # (what is left of one shifted up)
    return "the tag" if low else "differs"


seen = set()
with open(ref + "/snap.bin", "rb") as f, open(rv + "/snap.bin", "rb") as g:
    while True:
        a, b = f.read(SIZE), g.read(SIZE)
        if len(a) < SIZE or len(b) < SIZE:
            break
        fa, na = struct.unpack_from("<2I", a)
        fb, nb, ram, scr = struct.unpack_from("<4I", b)
        if (fa, na) != (fb, nb):
            print("the times part at frame", fa, fb)
            break
        x = struct.unpack_from("<%dI" % ((SIZE - 16) // 4), a, 16)
        y = struct.unpack_from("<%dI" % ((SIZE - 16) // 4), b, 16)
        odd = [(i, p, q, same(p, q, ram, scr)) for i, (p, q) in enumerate(zip(x, y)) if p != q or p >> 21 == 0x400]
        odd = [o for o in odd if o[3] and not any(lo <= 0x80000000 + 4 * o[0] < hi for lo, hi in SKIP)]
        bad = [o for o in odd if o[3] != "a guest pointer?" and o[0] not in seen]
        guest = [o for o in odd if o[3] == "a guest pointer?" and not 0x10000 <= 4 * o[0] < 0x71590 and not 0x838E4 <= 4 * o[0] < 0x8585C]
        seen |= {o[0] for o in bad}
        print("frame" if fa > 99 else "poll", fa, "now", na, ":", len(bad), "words newly differ,", len(guest), "may be guest pointers")
        for i, p, q, w in (bad + (guest if "guest" in sys.argv else []))[:most]:
            at = 0x80000000 + 4 * i if i < 0x80000 else 0x1F800000 + 4 * (i - 0x80000)
            print("  %08X: ref %08x rv %08x  %s" % (at, p, q, w))
        most -= min(most, len(bad))
        if not most:
            break
