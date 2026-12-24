# bare-metal start for qemu-system-riscv32 -M virt: stack, FPU on, .bss cleared, main()
	.section .boot, "ax"
	.globl _boot
_boot:
	csrr t0, mhartid          # a second hart (helper.c) waits until it is called
	bnez t0, 4f
	li t0, 0x30000000         # the PCI devices: the test device (1B36:0005), its RAM (BAR 2, 64 MB)
	li t1, 0x00051B36
1:	lw t2, 0(t0)
	beq t2, t1, 2f
	li t2, 0x8000
	add t0, t0, t2
	j 1b
2:	li t1, 0x48000000         # at 0x48000000
	sw t1, 0x18(t0)
	sw zero, 0x1C(t0)
	lw t1, 4(t0)
	ori t1, t1, 2
	sw t1, 4(t0)
	la t0, __image_load       # the program into it
	la t1, __image_start
	la t2, __image_end
3:	lw t3, 0(t0)
	sw t3, 0(t1)
	addi t0, t0, 4
	addi t1, t1, 4
	bltu t1, t2, 3b
	fence.i
	lui t0, %hi(_start)
	jr %lo(_start)(t0)
4:	csrr t0, mip              # (its software interrupt)
	andi t0, t0, 8
	beqz t0, 4b
	li t0, 0x2000004
	sw zero, 0(t0)
	li t0, (1 << 13)
	csrs mstatus, t0
	csrwi fcsr, 0
	.option push
	.option norelax
	la gp, __global_pointer$
	lui t0, %hi(_trap)
	addi t0, t0, %lo(_trap)
	csrw mtvec, t0
	lui t0, %hi(helper_hart_to)
	lw sp, %lo(helper_hart_to)(t0)
	lw t1, %lo(helper_hart_to + 4)(t0)
	.option pop
	jr t1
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
_trap:	csrw mscratch, t0
	la t0, g_rv_guard         # (a comparison's: check.c goes on)
	lw t0, 0(t0)
	bnez t0, 1f
	csrr t0, mscratch
	csrr a2, mepc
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
1:	csrr t0, mepc
	csrw mscratch, t0
	la t0, rv_trial_trap      # in machine mode again
	csrw mepc, t0
	csrw mie, zero            # (the timer's would come again)
	li t0, 0x1800
	csrs mstatus, t0
	mv a2, a1
	mv a1, a0
	csrr a0, mcause
	mret
	.section .rodata
trap_text: .asciz "TRAP at %08x cause %x value %08x ra %08x\n"
