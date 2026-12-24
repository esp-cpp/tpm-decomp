"""report.py ROOT LOGS MOST CASES FUNCTIONS: what check.sh prints"""
import collections
import re
import sys

root, logs, most, cases, only = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4].split(), sys.argv[5].split()
n, seen, blocks, nulls, dead = collections.Counter(), collections.defaultdict(collections.OrderedDict), {}, collections.defaultdict(set), []
for c in cases:
    done = False
    for l in open("%s/%s/log" % (logs, c), errors="ignore"):
        if m := re.search(r"COMPARED (\w+): (\d+) of (\d+), (\d+) differ; (\d+) trials of (\d+), (\d+) differ", l):
            done = True
            for k, g in zip("cndvte", m.groups()[1:]): n[m[1], k] += int(g)
        elif m := re.match(r"ENDED (\w+): (\d+) (\d+) (\d+) (\d+); registers (\d+); null(.*)", l):
            for k, g in zip("1234r", m.groups()[1:6]): n[m[1], k] += int(g)
            nulls[m[1]] |= set(m[7].split())
        elif m := re.match(r"SPEED (\w+): (\d+) calls, the original (\d+) \D*(\d+)", l):
            for k, g in zip("st", m.groups()[2:]): n[m[1], k + "p"] += int(m[2]) * int(g)
            n[m[1], "np"] += int(m[2])
        elif m := re.match(r"BLOCKS (\w+):(.*)", l):
            b = blocks.setdefault(m[1], {})
            for x in m[2].split(): b[x[1:]] = b.get(x[1:], False) or x[0] == "+"
        elif m := re.search(r"CHECK (\w+)(.*)", l): # (the same place once, with how often)
            key = re.sub(r"changed.*?(: |$)", "changed: ", re.sub(r"call \d+", "call", re.sub(r"[0-9A-F]{8}, the C's.*", "", m[2])))
            seen[m[1]].setdefault(key, [c + m[2], 0])[1] += 1
        elif re.search(r"FATAL|TRAP", l): print("%s: %s" % (c, l.strip()))
    if not done:
        dead.append(c)
        print("%s: did not get to its end, what it had is missing; see %s/%s/log" % (c, logs, c))
for a in sorted(seen):
    for x, k in list(seen[a].values())[:most]: print("%s %s%s" % (a, x, "  (%d times)" % k if k > 1 else ""))
    if len(seen[a]) > most: print("%s   and %d more places" % (a, len(seen[a]) - most))
names = [(l.split()[0][2:].upper(), l.split()[1]) for l in open(root + "/recomp/native.us.txt") if l.startswith("0x")]
names = [(a, b) for a, b in names if not only or a in only]
for a, b in names if only else []:
    bl = blocks.get(a, {})
    left = [x for x, h in bl.items() if not h]
    print("%s: %d calls compared of %d, %d trials (%d did not count: the original met %d bad addresses, %d endless loops, %d others); %d of %d blocks%s%s%s" % (
        b, n[a, "c"], n[a, "n"], n[a, "v"], n[a, "t"] - n[a, "v"], n[a, "1"], n[a, "2"], n[a, "3"] + n[a, "4"], len(bl) - len(left), len(bl),
        "; not: " + " ".join(left) if left else "", "; reads through null in trials at " + " ".join(sorted(nulls[a])) if nulls[a] else "",
        "; what hand-written code keeps in the scratchpad (registers, 0x1FC to 0x21F; addresses on the stack) differs" if n[a, "r"] else ""))
for a, b in names: # (-DRV_SPEED)
    if n[a, "np"]: print("%s: %.0f instructions a call, the C %.0f" % (b, n[a, "sp"] / n[a, "np"], n[a, "tp"] / n[a, "np"]))
done = [a for a, _ in names if n[a, "c"] + n[a, "v"]]
bad = [(a, b) for a, b in names if n[a, "d"] + n[a, "e"]]
print("%d of %d compared, %d of them without a difference; %d of %d blocks" % (len(done), len(names), len(done) - len(bad), sum(sum(b.values()) for b in blocks.values()), sum(len(b) for b in blocks.values())))
print("differ:", " ".join("%s (%d of %d calls, %d of %d trials)" % (b, n[a, "d"], n[a, "c"], n[a, "e"], n[a, "v"]) for a, b in bad) or "none")
print("never compared:", " ".join(b for a, b in names if a not in done) or "none")
sys.exit(2 if dead else 1 if bad or len(done) < len(names) else 0)
