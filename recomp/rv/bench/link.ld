OUTPUT_ARCH(riscv)
ENTRY(_boot)
/* The program is where the board has a core, at 0x4A000000 (its pointers and the game's are the same kind: rv.h): in the
 * RAM of a PCI test device (run.sh) that .boot puts there and copies the program to. */
MEMORY { BOOT (rx) : ORIGIN = 0x80000000, LENGTH = 4K
         HOST (rwx) : ORIGIN = 0x4A000000, LENGTH = 32M }
LOAD = 0x90000000 - 0x4A000000; /* where QEMU puts it */
SECTIONS {
  .boot : { KEEP(*(.boot)) } > BOOT
  .text : AT(ADDR(.text) + LOAD) { __image_start = .; *(.text.start) *(.text .text.*) } > HOST
  .rodata : AT(ADDR(.rodata) + LOAD) { *(.rodata .rodata.* .srodata .srodata.*) } > HOST
  .preinit_array : AT(ADDR(.preinit_array) + LOAD) { PROVIDE_HIDDEN(__preinit_array_start = .); KEEP(*(.preinit_array)) PROVIDE_HIDDEN(__preinit_array_end = .); } > HOST
  .init_array : AT(ADDR(.init_array) + LOAD) { PROVIDE_HIDDEN(__init_array_start = .); KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array)) PROVIDE_HIDDEN(__init_array_end = .); } > HOST
  .fini_array : AT(ADDR(.fini_array) + LOAD) { PROVIDE_HIDDEN(__fini_array_start = .); KEEP(*(.fini_array)) PROVIDE_HIDDEN(__fini_array_end = .); } > HOST
  .data : AT(ADDR(.data) + LOAD) { *(.data .data.*) __global_pointer$ = . + 0x800; *(.sdata .sdata.*) . = ALIGN(4); } > HOST
  __image_load = LOADADDR(.text);
  __image_end = .;
  .bss (NOLOAD) : { __bss_start = .; *(.bss.g_ram) *(.bss.g_rv_page) . = ALIGN(256); g_rv_kept = .; *(.bss.kept) . = g_rv_kept + 256; *(.sbss .sbss.*) *(.bss .bss.*) *(COMMON) . = ALIGN(4); __bss_end = .; } > HOST
  . = ALIGN(16);
  end = .; _end = .;
  __stack_top = ORIGIN(HOST) + LENGTH(HOST);
}
