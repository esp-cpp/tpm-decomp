#!/bin/bash
# DISC=<disc.bin> check.sh [function or case...]: decompiled functions that run (recomp/native.us.txt) against the
# original, call by call from the same memory, and in trials with other values (check.c), in cases.py's cases.
#   check.sh                                all of them, in all cases but B D F (some minutes on ten cores)
#   check.sh func_80020B40 0x80022280 ...   these, in the cases that call them most (CASES=4 of them)
#   check.sh @src/effects.c                 those of a file; add cases by name (A, L3) to choose them yourself
# Prints what differs, and which blocks of the original (addresses without 0x800) were never compared.
#   TRIALS (12): for each call that gets some; 0: none. N (100): calls compared, then every 64th. M (4): differences shown
#   for each function. NOBUILD=1: with the last build. JOBS (10): QEMUs at a time, on the whole machine. T: seconds a case may take
H=$(cd "$(dirname "$0")" && pwd); D=$(cd "$H/../../.." && pwd); W=${WORK:-$D/build/rv-bench}
: "${DISC:?the disc image}"; EXE=${EXE:-$D/disks/us/SLUS_008.84}; R=$W/check; mkdir -p "$R"
[ -n "$NOBUILD" ] || WORK=$W "$H/build.sh" rv "$W/check.elf" -DRV_CHECK=${N:-100} -DRV_COUNT -DRV_CODE_BYTES=0x200000u $CFL | grep -v '^built'
[ -f "$W/check.elf" ] || exit 1
plan=$(python3 -I "$H/plan.py" "$D" "${CASES:-4}" "$@") || exit 1 # a line of cases, a line of functions (none: all)
cs=$(sed -n 1p <<< "$plan"); fs=$(sed -n 2p <<< "$plan")
python3 -I "$H/cases.py" "$EXE" "$DISC" "$R" $cs || exit 1
for x in $cs; do
  { [ "${TRIALS:-12}" = 0 ] || printf -- '--trials\n%s\n' "${TRIALS:-12}"; for f in $fs; do printf -- '--only\n%s\n' "$f"; done; } >> "$R/$x/args.txt"
  ( slots=${TMPDIR:-/tmp}/tpm-bench-slots; mkdir -p "$slots" # (a place among the machine's QEMUs)
    while :; do for k in $(seq ${JOBS:-10}); do
      if mkdir "$slots/$k" 2>/dev/null; then echo $BASHPID > "$slots/$k/pid"; s=$slots/$k; break 2; fi
      p=$(cat "$slots/$k/pid" 2>/dev/null); [ -n "$p" ] && ! kill -0 "$p" 2>/dev/null && rm -f "$slots/$k/pid" && rmdir "$slots/$k" 2>/dev/null
    done; sleep 1; done
    trap 'rm -f "$s/pid"; rmdir "$s"' EXIT
    timeout ${T:-1500} "$H/run.sh" "$W/check.elf" "$R/$x" 2>&1 | head -c 30000000 > "$R/$x/log" ) &
done
wait
python3 -I "$H/report.py" "$D" "$R" ${M:-4} "$cs" "$fs"
