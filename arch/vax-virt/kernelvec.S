#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <sys/machdep.h>
#include <sys/memlayout.h>

/* Save R0..R11 (bits 0..11), AP (bit 12), and FP (bit 13). */
#define KTF_REG_MASK 0x3fff

        .text
        .globl kernelvec
        .globl timervec
        .globl console_rx_vec
        .globl console_tx_vec
        .align 2

kernelvec:
        pushr $KTF_REG_MASK
        movl %sp, -(%sp)
        pushl $1
        movl %sp, %ap
        calls $1, kerneltrap

        popr $KTF_REG_MASK
        rei

timervec:
        pushr $KTF_REG_MASK
        /* Clear ICCS interrupt bit (0x80) while preserving RUN (0x01) and IE (0x40). */
        mfpr $0x18, %r0
        bicl2 $0x80, %r0
        mtpr %r0, $0x18

        calls $0, timerintr

        popr $KTF_REG_MASK
        rei

console_rx_vec:
        pushr $KTF_REG_MASK
        calls $0, uartintr
        popr $KTF_REG_MASK
        rei

console_tx_vec:
        pushr $KTF_REG_MASK
        calls $0, uartintr
        popr $KTF_REG_MASK
        rei
