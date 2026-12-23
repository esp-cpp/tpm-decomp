"""report.py ROOT LOGS MOST CASES FUNCTIONS: what check.sh prints"""
import collections
import re
import sys

root, logs, most, cases, only = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4].split(), sys.argv[5].split()
n, seen, blocks = collections.Counter(), collections.defaultdict(list), {}
for c in cases:
    done = False
    for l in open("%s/%s/log" % (logs, c), errors="ignore"):
        if m := re.search(r"COMPARED (\w+): (\d+) of (\d+), (\d+) differ; (\d+) trials of (\d+), (\d+) differ", l):
            done = True
            for k, g in zip("cndvte", m.groups()[1:]): n[m[1], k] += int(g)
        elif m := re.match(r"BLOCKS (\w+):(.*)", l):
            b = blocks.setdefault(m[1], {})
            for x in m[2].split(): b[x[1:]] = b.get(x[1:], False) or x[0] == "+"
        elif m := re.search(r"CHECK (\w+)(.*)", l): seen[m[1]].append(c + m[2])
        elif re.search(r"FATAL|TRAP", l): print("%s: %s" % (c, l.strip()))
    if not done: print("%s: did not get to its end; see %s/%s/log" % (c, logs, c))
for a in sorted(seen):
    for x in seen[a][:most]: print("%s %s" % (a, x))
    if len(seen[a]) > most: print("%s   and %d more lines" % (a, len(seen[a]) - most))
names = [(l.split()[0][2:].upper(), l.split()[1]) for l in open(root + "/recomp/native.us.txt") if l.startswith("0x")]
names = [(a, b) for a, b in names if not only or a in only]
for a, b in names if only else []:
    bl = blocks.get(a, {})
    left = [x for x, h in bl.items() if not h]
    print("%s: %d calls compared of %d, %d trials; %d of %d blocks%s" % (b, n[a, "c"], n[a, "n"], n[a, "v"], len(bl) - len(left), len(bl), "; not: " + " ".join(left) if left else ""))
done = [a for a, _ in names if n[a, "c"] + n[a, "v"]]
bad = [(a, b) for a, b in names if n[a, "d"] + n[a, "e"]]
print("%d of %d compared, %d of them without a difference; %d of %d blocks" % (len(done), len(names), len(done) - len(bad), sum(sum(b.values()) for b in blocks.values()), sum(len(b) for b in blocks.values())))
print("differ:", " ".join("%s (%d of %d calls, %d of %d trials)" % (b, n[a, "d"], n[a, "c"], n[a, "e"], n[a, "v"]) for a, b in bad) or "none")
print("never compared:", " ".join(b for a, b in names if a not in done) or "none")
