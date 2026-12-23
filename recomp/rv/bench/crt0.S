# bare-metal start for qemu-system-riscv32 -M virt: stack, FPU on, .bss cleared, main()
	.section .boot, "ax"
	lui t0, %hi(_start)
	jr %lo(_start)(t0)
	.section .text.start
	.globl _start
_start:
	.option push
	.option norelax
	la gp, __global_pointer$
	.option pop
	la sp, __stack_top
	li t0, (1 << 13)          # mstatus.FS = initial: the FPU on
	csrs mstatus, t0
	csrwi fcsr, 0
	la t0, _trap
	csrw mtvec, t0
	la t0, __bss_start
	la t1, __bss_end
1:	bgeu t0, t1, 2f
	sw zero, 0(t0)
	addi t0, t0, 4
	j 1b
2:	call __libc_init_array
	li a0, 0
	li a1, 0
	call main
	call exit
3:	j 3b
	# a trap: say so (semihosting's exit with an error code) instead of looping
	.globl _trap
	.balign 4
_trap:	csrr a2, mepc
	csrr a3, mcause
	csrr a4, mtval
	mv a5, ra
	la a0, trap_text
	la sp, __stack_top
	mv a1, a2
	mv a2, a3
	mv a3, a4
	mv a4, a5
	call printf
	li a0, 99
	call exit
	.section .rodata
trap_text: .asciz "TRAP at %08x cause %x value %08x ra %08x\n"
