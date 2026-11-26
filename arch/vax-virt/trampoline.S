#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <sys/machdep.h>
#include <sys/memlayout.h>
#include <sys/syscall.h>

/* Save R0..R11 (bits 0..11), AP (bit 12), and FP (bit 13). */
#define TF_REG_MASK 0x3fff

        .text
        .globl trampoline
        .globl uservec
        .globl userret
        .globl sigreturn_trampoline
        .align 2

trampoline:
uservec:
        /*
         * Hardware has switched to the Kernel stack and pushed user PC
         * and user PSL (plus CHMK code if entered via CHMK).
         */
        pushr $TF_REG_MASK
        movl %sp, -(%sp)
        pushl $1
        movl %sp, %ap
        calls $1, usertrap

        popr $TF_REG_MASK
        rei

userret:
        popr $TF_REG_MASK
        rei

sigreturn_trampoline:
        movl $SYS_sigreturn, %r0
        chmk $SYS_sigreturn
        halt
