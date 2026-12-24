#!/bin/bash
# run.sh ELF DIR: ELF under QEMU in DIR, which has its args.txt (bench_main.c). HARTS=2: with two harts that run at once
# (bench_main.c's --hart); the instructions are not counted then
elf=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); cd "$2"
harts="-icount shift=0"; [ "${HARTS:-1}" -gt 1 ] && harts="-smp $HARTS -accel tcg,thread=multi"
exec qemu-system-riscv32 -M virt -cpu rv32,v=true,vlen=1024 -m 512M -device pci-testdev,membar=64M,membar-backed=on -bios none -kernel "$elf" $harts \
  -semihosting-config enable=on,target=native -nographic -monitor none -serial none
