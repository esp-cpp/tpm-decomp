#!/bin/bash
# DISC=<disc.bin> names.sh: what is made for the decompiled functions, again: after a line in recomp/native.us.txt, or
# when a function in src/ uses a new name (tools/rv_config.py, tools/rv_syms.py)
D=$(cd "$(dirname "$0")/../.." && pwd); : "${DISC:?the disc image}"; CC=${CC:-riscv32-esp-elf-gcc}
O=$(mktemp -d); trap 'rm -r "$O"' EXIT
set -e
python3 "$D/tools/rv_config.py" "${EXE:-$D/disks/us/SLUS_008.84}" "$DISC" > "$O/config.h" && cp "$O/config.h" "$D/recomp/rv/rv_config_us.h"
for s in "$D"/src/*.c; do
  $CC -march=rv32imafc_zicsr_zifencei_zicntr -mabi=ilp32f -O2 -w -fno-strict-aliasing -fwrapv -ffunction-sections -fdata-sections \
    -fomit-frame-pointer -DTPM_PORT -DNON_MATCHING -DRT_RV -Dmain=tpm_main -I"$D/include" -I"$D/recomp/runtime" -I"$D/recomp/rv" -c "$s" -o "$O/$(basename "$s" .c).o"
done
python3 "$D/tools/rv_syms.py" "${CC%gcc}nm" "$O"/*.o > "$O/syms.S" && cp "$O/syms.S" "$D/recomp/rv/rv_syms_us.S"
