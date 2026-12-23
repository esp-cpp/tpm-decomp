#!/bin/bash
# DISC=<disc.bin> check.sh [case...]: every decompiled function that runs (recomp/native.us.txt) against the original,
# call by call from the same memory (rv_rt.c's RV_CHECK), in cases.py's cases (default: one of the first level's, the
# movies and all other levels: some minutes). What differs, and how often each was compared.
#   N: so many calls of each, then every 64th (100). NOBUILD=1: with the last build. JOBS (10), T: seconds a case may take
H=$(cd "$(dirname "$0")" && pwd); D=$(cd "$H/../../.." && pwd); W=${WORK:-$D/build/rv-bench}
: "${DISC:?the disc image}"; EXE=${EXE:-$D/disks/us/SLUS_008.84}; R=$W/check
[ -n "$NOBUILD" ] || WORK=$W "$H/build.sh" rv "$W/check.elf" -DRV_CHECK=${N:-100} $CFL | grep -v '^built'
cs=${*:-A C E M L1 L2 L3 L4 L5 L6 L7 L8 L9 L10}
python3 -I "$H/cases.py" "$EXE" "$DISC" "$R" $cs || exit 1
for x in $cs; do
  while [ $(jobs -rp | wc -l) -ge ${JOBS:-10} ]; do sleep 1; done
  timeout ${T:-1500} "$H/run.sh" "$W/check.elf" "$R/$x" > "$R/$x/log" 2>&1 &
done
wait
python3 -I - "$D/recomp/native.us.txt" "$R" ${M:-4} $cs <<'PY'
import collections, re, sys
native, R, most, cases = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4:]
n, seen = collections.Counter(), collections.defaultdict(collections.Counter)
for c in cases:
    lines = 0
    for l in open(f"{R}/{c}/log", errors="ignore"):
        lines += l.startswith("F ")
        if m := re.search(r"COMPARED (\w+): (\d+) of (\d+), (\d+) differ", l):
            for k, g in zip("cnd", m.groups()[1:]): n[m[1], k] += int(g)
        elif m := re.search(r"CHECK (\w+)(.*)", l): seen[m[1]][re.sub(r", call \d+", "", m[2])] += 1
        elif re.search(r"FATAL|TRAP|\bBREAK\b", l): print(f"{c}: {l.strip()}")
    if not lines: print(f"{c}: nothing ran; see {R}/{c}/log")
for a in sorted(seen):
    for what, k in seen[a].most_common(most): print(f"{a}{what}  ({k} times)")
names = [(l.split()[0][2:].upper(), l.split()[1]) for l in open(native) if l.startswith("0x")]
ok = [a for a, _ in names if n[a, "c"] and not n[a, "d"]]
print(f"{len(ok)} of {len(names)} the same; the fewest calls compared:", " ".join(f"{a}={n[a, 'c']}" for a in sorted(ok, key=lambda a: n[a, "c"])[:12]))
print("differ:", " ".join(f"{b} ({n[a, 'd']} of {n[a, 'c']})" for a, b in names if n[a, "d"]) or "none")
print("not compared (calls):", " ".join(f"{b} ({n[a, 'n']})" for a, b in names if not n[a, "c"]))
PY
