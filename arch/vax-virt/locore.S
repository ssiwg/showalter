#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <sys/machdep.h>
#include <sys/memlayout.h>

#define STACKSIZE 4096

        .bss
        .globl boot_hartid, boot_dtb
        .align 2
boot_hartid:
        .long 0
boot_dtb:
        .long 0

        .text
        .globl _entry
        .align 2
_entry:
        /* Mask all interrupts (IPL = 0x1f) and disable MAPEN (0x38) during early boot. */
        movl $0x1f, %r2
        mtpr %r2, $0x12
        movl $0, %r2
        mtpr %r2, $0x38

        /* Save boot arguments passed into _entry (%r10, %r11) using physical addresses. */
        movab boot_hartid, %r2
        bicl2 $0x80000000, %r2
        movl %r10, (%r2)

        movab boot_dtb, %r2
        bicl2 $0x80000000, %r2
        movl %r11, (%r2)

        /* Ensure cpuid index (%r0) starts at 0 before sizing initial stack. */
        movl $0, %r0

        /* Set up initial kernel stack: sp = pa(stack0) + ((cpuid + 1) * STACKSIZE). */
        movab stack0, %sp
        bicl2 $0x80000000, %sp
        movl %r0, %r1
        incl %r1
        mull2 $STACKSIZE, %r1
        addl2 %r1, %sp

        /* Point ISP (IPR 0x04) at a valid physical stack before any trap/interrupt. */
        movl %sp, %r2
        addl2 $STACKSIZE, %r2
        mtpr %r2, $0x04

        /* Call start(boot_hartid, boot_dtb) using VAX CALLS frame. */
        movab boot_dtb, %r2
        bicl2 $0x80000000, %r2
        pushl (%r2)

        movab boot_hartid, %r2
        bicl2 $0x80000000, %r2
        pushl (%r2)

        pushl $2
        movl %sp, %ap

        movab start, %r2
        bicl2 $0x80000000, %r2
        calls $2, (%r2)

spin:
        brb spin
