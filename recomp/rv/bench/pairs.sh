#!/bin/bash
# DISC=<disc.bin> pairs.sh ONE.elf OTHER.elf [case...]: two builds of the game (build.sh rv) in the bench's cases, and
# whether the pictures and the sound are the same all the time. The same functions have to be C in both: C takes other
# time than what it replaces, and then the frames are not the same ones any more.
#   build.sh rv a.elf; build.sh rv b.elf -DRV_SCRAMBLE; pairs.sh a.elf b.elf     does anything use a register nobody set?
#   JOBS (8): QEMUs at a time. T (1500): seconds a run may take. NORUN=1: compares what is there
H=$(cd "$(dirname "$0")" && pwd); D=$(cd "$H/../../.." && pwd); W=${WORK:-$D/build/rv-bench}
: "${DISC:?the disc image}"; EXE=${EXE:-$D/disks/us/SLUS_008.84}; a=$1; b=$2; shift 2
cs=${*:-$(python3 -I -c "import runpy; print(*runpy.run_path('$H/cases.py', run_name='x')['CASES'])")}
if [ -z "$NORUN" ]; then
  for c in $cs; do for e in "$a" "$b"; do
    d=$W/pairs/$(basename "$e" .elf)
    python3 -I "$H/cases.py" "$EXE" "$DISC" "$d" "$c" || exit 1
    while [ $(jobs -rp | wc -l) -ge ${JOBS:-8} ]; do sleep 1; done
    timeout ${T:-1500} "$H/run.sh" "$e" "$d/$c" > "$d/$c/log" 2>&1 &
  done; done
  wait
fi
python3 -I - "$W/pairs/$(basename "$a" .elf)" "$W/pairs/$(basename "$b" .elf)" $cs <<'EOF'
import sys


def frames(p):
    r = []
    for l in open(p, errors="replace"):
        q = l.split()
        if l.startswith("F ") and "ram" in q: r.append((q[1], q[q.index("vram") + 1], q[q.index("audio") + 1]))
        elif "TRAP" in l or "FATAL" in l: print(p, l.strip())
    return r


one, other = sys.argv[1:3]
n = bad = 0
for c in sys.argv[3:]:
    x, y = frames("%s/%s/log" % (one, c)), frames("%s/%s/log" % (other, c))
    k = [i for i in range(min(len(x), len(y))) if x[i] != y[i]]
    n += min(len(x), len(y))
    bad += len(k)
    if k or len(x) != len(y): print("%s: %d and %d checkpoints, %d different%s" % (c, len(x), len(y), len(k), ", from frame " + x[k[0]][0] if k else ""))
print("%d checkpoints, %d different" % (n, bad))
EOF
