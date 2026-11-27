#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <pmax.h>

        .section .text.trampoline, "ax", @progbits
        .balign 4096

        .set noreorder
        .set noat


        .globl trampoline
trampoline:

        .globl uservec
        .ent uservec
uservec:
        # Save user registers into trapframe at $k0 (or load TRAPFRAME)
        dla     $k0, TRAPFRAME
        sd      $ra, 40($k0)

        sd      $sp, 48($k0)
        sd      $gp, 56($k0)
        sd      $28, 64($k0)
        sd      $t0, 72($k0)
        sd      $t1, 80($k0)
        sd      $t2, 88($k0)
        sd      $s0, 96($k0)
        sd      $s1, 104($k0)
        sd      $a0, 112($k0)
        sd      $a1, 120($k0)
        sd      $a2, 128($k0)
        sd      $a3, 136($k0)
        sd      $a4, 144($k0)
        sd      $a5, 152($k0)
        sd      $a6, 160($k0)
        sd      $a7, 168($k0)
        sd      $s2, 176($k0)
        sd      $s3, 184($k0)
        sd      $s4, 192($k0)
        sd      $s5, 200($k0)
        sd      $s6, 208($k0)
        sd      $s7, 216($k0)
        sd      $fp, 224($k0)
        sd      $t3, 256($k0)
        sd      $t8, 264($k0)
        sd      $t9, 272($k0)

        mfc0    $t0, $14, 0              # EPC
        sd      $t0, 280($k0)

        ld      $sp, 8($k0)             # kernel_sp
        ld      $28, 32($k0)            # kernel_cpuid
        ld      $t9, 16($k0)            # kernel_trap
        dla     $gp, _gp


        jalr    $t9
        nop

        .end uservec

        .globl userret
        .ent userret
userret:
        dla     $k0, TRAPFRAME
        ld      $t0, 280($k0)
        dmtc0   $t0, $14, 0
        ehb

        ld      $ra, 40($k0)
        ld      $sp, 48($k0)
        ld      $gp, 56($k0)
        ld      $28, 64($k0)
        ld      $t0, 72($k0)
        ld      $t1, 80($k0)

        ld      $t2, 88($k0)
        ld      $s0, 96($k0)
        ld      $s1, 104($k0)
        ld      $a1, 120($k0)
        ld      $a2, 128($k0)
        ld      $a3, 136($k0)
        ld      $a4, 144($k0)
        ld      $a5, 152($k0)
        ld      $a6, 160($k0)
        ld      $a7, 168($k0)
        ld      $s2, 176($k0)
        ld      $s3, 184($k0)
        ld      $s4, 192($k0)
        ld      $s5, 200($k0)
        ld      $s6, 208($k0)
        ld      $s7, 216($k0)
        ld      $fp, 224($k0)
        ld      $t3, 256($k0)
        ld      $t8, 264($k0)
        ld      $t9, 272($k0)
        ld      $a0, 112($k0)

        eret
        nop
        .end userret

        .globl sigreturn_trampoline
        .ent sigreturn_trampoline

sigreturn_trampoline:
        li      $v0, 119
        syscall

        .end sigreturn_trampoline
