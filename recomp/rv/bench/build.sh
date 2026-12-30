#!/bin/bash
# build.sh c|rv|in OUT.elf [cflags...]: the game on a bare RV32 machine for QEMU (run.sh), its code by tools/recomp.py
# and GCC (c) or by the translator at start (rv), or what is not C of it interpreted (in). GEN: recomp.py's output (made if missing), DISC, EXE.
set -e
B=$(cd "$(dirname "$0")" && pwd); R=$(cd "$B/../.." && pwd); D=$(cd "$R/.." && pwd)
kind=$1; out=$2; shift 2
CC=${CC:-riscv32-esp-elf-gcc}
ARCH="-march=rv32imafc_zicsr_zifencei_zicntr -mabi=ilp32f"
P=${PSYZ:-$R/psyz}/psyz
WORK=${WORK:-$D/build/rv-bench}; O=$WORK/obj-$(basename "$out" .elf); GEN=${GEN:-$WORK/gen}
mkdir -p "$O"
EXE=${EXE:-$D/disks/us/SLUS_008.84}
CF="$ARCH -O2 -g -w -fno-strict-aliasing -ffunction-sections -fdata-sections -fomit-frame-pointer -I$R/runtime -I$P/include -I$P/src -I${PSYZ:-$R/psyz}/decomp/src/libspu -DSOFT_RASTER_NO_PIE -Dgetenv=bench_getenv -D_Thread_local= -D__thread= $*"
srcs=("$R"/runtime/*.c "$P/src/psyz/psyz_spu.c" "$P/src/psyz/psyz_mcd.c")
if [ "$kind" = c ]; then
  [ -f "$GEN/recomp_table.c" ] || python3 "$D/tools/recomp.py" "$EXE" "$GEN" --files 16 --scratch-sites "$D/config/scratch_sites.us.txt" ${DISC:+--disc "$DISC"} $RECOMP_FLAGS
  CF="$CF -I$GEN"; srcs+=("$GEN"/recomp_*.c)
else
  [ "$kind" != in ] || CF="$CF -DRV_INTERP"
  CF="$CF -DRT_RV -I$R/rv"; native=("$D"/src/*.c "$R"/rv/*.S); srcs+=("$R"/rv/*.c "$B/check.c")
fi
srcs+=("$B/helper.c")
# (an object is good if nothing it can depend on is newer, and the flags are the same)
[ "$(cat "$O/flags" 2>/dev/null)" = "$CC $CF" ] || rm -f "$O"/*.o; echo "$CC $CF" > "$O/flags"
newest=$(ls -t "$R"/runtime/*.h "$R"/rv/*.h "$P"/src/platform/*.inc.c "$B/build.sh" | head -1)
good() { [ -f "$2" ] && [ "$2" -nt "$1" ] && [ "$2" -nt "$newest" ]; }
objs=()
for s in "${srcs[@]}"; do
  o=$O/$(basename "$s" .c).o; objs+=("$o")
  good "$s" "$o" && continue
  rm -f "$o" # (one that does not compile is missed at the link)
  while [ $(jobs -rp | wc -l) -ge 8 ]; do sleep 0.05; done
  $CC $CF -c "$s" -o "$o" &
done
for s in "${native[@]}"; do # the decompiled functions (recomp/native.us.txt), and the game's names for them
  o=$O/$(basename "${s%.*}").o; objs+=("$o"); rm -f "$o"
  $CC $ARCH -O2 -g -w -fno-strict-aliasing -fwrapv -ffunction-sections -fdata-sections -fomit-frame-pointer -DTPM_PORT -DNON_MATCHING -DRT_RV $([ "$kind" != in ] || echo -DRV_INTERP) -Dmain=tpm_main -I"$D/include" -I"$D/recomp/runtime" -I"$D/recomp/rv" -c "$s" -o "$o" &
done
rm -f "$O/bench_main.o"; $CC $CF -c "$B/bench_main.c" -o "$O/bench_main.o" || { wait; exit 1; }
wait
rm -f "$out"
$CC $ARCH -nostartfiles -T "$B/link.ld" -specs=semihost.specs -Wl,--gc-sections,--no-warn-rwx-segments,--wrap=mem_read_slow,--wrap=mem_write_slow,--wrap=rt_poll -o "$out" "$B/crt0.S" "$O/bench_main.o" "${objs[@]}" -lm
echo "built $out"
