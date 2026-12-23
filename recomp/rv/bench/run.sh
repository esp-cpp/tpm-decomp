#!/bin/bash
# run.sh ELF DIR: ELF under QEMU in DIR, which has its args.txt (bench_main.c)
elf=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); cd "$2"
exec qemu-system-riscv32 -M virt -cpu rv32,v=true,vlen=1024 -m 512M -device pci-testdev,membar=64M,membar-backed=on -bios none -kernel "$elf" -icount shift=0 \
  -semihosting-config enable=on,target=native -nographic -monitor none -serial none
