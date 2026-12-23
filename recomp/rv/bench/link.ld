OUTPUT_ARCH(riscv)
ENTRY(_start)
MEMORY { BOOT (rx) : ORIGIN = 0x80000000, LENGTH = 4K
         RAM (rwx) : ORIGIN = 0x90000000, LENGTH = 256M
         HOST (rw) : ORIGIN = 0x4A400000, LENGTH = 1M } /* (bench_main.c, board_memory; the guest's RAM before it) */
SECTIONS {
  .boot : { KEEP(*(.boot)) } > BOOT   /* (where QEMU starts; the rest is above the guest's addresses, as on the board they differ) */
  .text : { *(.text.start) *(.text .text.*) } > RAM
  .rodata : { *(.rodata .rodata.* .srodata .srodata.*) } > RAM
  .preinit_array : { PROVIDE_HIDDEN(__preinit_array_start = .); KEEP(*(.preinit_array)) PROVIDE_HIDDEN(__preinit_array_end = .); } > RAM
  .init_array : { PROVIDE_HIDDEN(__init_array_start = .); KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array)) PROVIDE_HIDDEN(__init_array_end = .); } > RAM
  .fini_array : { PROVIDE_HIDDEN(__fini_array_start = .); KEEP(*(.fini_array)) PROVIDE_HIDDEN(__fini_array_end = .); } > RAM
  .data : { *(.data .data.*) __global_pointer$ = . + 0x800; *(.sdata .sdata.*) } > RAM
  .bss (NOLOAD) : { __bss_start = .; *(.sbss .sbss.*) *(.bss .bss.*) *(COMMON) . = ALIGN(4); __bss_end = .; } > RAM
  .hostram (NOLOAD) : { *(.hostram) } > HOST
  . = ALIGN(16);
  end = .; _end = .;
  __stack_top = ORIGIN(RAM) + LENGTH(RAM);
}
