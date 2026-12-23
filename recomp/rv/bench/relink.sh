#!/bin/bash
# relink.sh OUT.elf: bench_main.c again, and the link (build.sh's objects)
set -e
B=$(cd "$(dirname "$0")" && pwd); R=$(cd "$B/../.." && pwd); D=$(cd "$R/.." && pwd); out=$1; shift
case "$(basename "$out")" in rv*) set -- -DRT_RV "$@";; esac
O=${WORK:-$D/build/rv-bench}/obj-$(basename "$out" .elf)
A="-march=rv32imafc_zicsr_zifencei_zicntr -mabi=ilp32f"
riscv32-esp-elf-gcc $A -O2 -g -w $* -I$R/runtime -I$R/rv -I$R/psyz/psyz/include -c "$B/bench_main.c" -o "$O/bench_main.o"
riscv32-esp-elf-gcc $A -nostartfiles -T "$B/link.ld" -specs=semihost.specs -Wl,--gc-sections,--no-warn-rwx-segments,--wrap=mem_read_slow,--wrap=mem_write_slow,--wrap=rt_poll -o "$out" "$B/crt0.S" "$O"/*.o -lm
