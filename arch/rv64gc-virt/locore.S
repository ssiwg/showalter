/*
 * Copyright (c) 2026
 * Entry point and per-hart stack setup for rv64gc-virt.
 */

#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <sys/machdep.h>
#include <sys/memlayout.h>

#define STACKSIZE	4096

	.section .bss
	.globl boot_hartid, boot_dtb, ap_release
	.extern stack0
	.align 8
boot_hartid:
	.quad 0
boot_dtb:
	.quad 0
ap_release:
	.quad 0

	.section .text
	.globl _entry
	.align 4
_entry:
	csrw	sie, zero
	mv	tp, a0

	beqz	a0, .Lhart0_boot

.Lap_wait:
	la	t0, ap_release
	ld	t1, 0(t0)
	beqz	t1, .Lap_wait

	la	sp, stack0
	li	t0, STACKSIZE
	addi	t1, tp, 1
	mul	t0, t1, t0
	add	sp, sp, t0

	mv	a0, tp
	call	ap_start

.Lap_spin:
	wfi
	j	.Lap_spin

.Lhart0_boot:
	la	t0, boot_hartid
	sd	a0, 0(t0)
	la	t0, boot_dtb
	sd	a1, 0(t0)

	la	sp, stack0
	li	t0, STACKSIZE
	add	sp, sp, t0

	la	t0, boot_hartid
	ld	a0, 0(t0)
	la	t0, boot_dtb
	ld	a1, 0(t0)
	call	start

.Lspin:
	wfi
	j	.Lspin
