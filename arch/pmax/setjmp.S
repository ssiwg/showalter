#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <pmax.h>

        .text
        .set noreorder
        .set noat

        # int setjmp(jmp_buf env)
        # $a0 = env pointer
        .globl setjmp
        .ent setjmp
setjmp:
        sd      $ra,  0($a0)
        sd      $sp,  8($a0)

        sd      $fp, 16($a0)
        sd      $s0, 24($a0)
        sd      $s1, 32($a0)
        sd      $s2, 40($a0)
        sd      $s3, 48($a0)
        sd      $s4, 56($a0)
        sd      $s5, 64($a0)
        sd      $s6, 72($a0)
        sd      $s7, 80($a0)
        sd      $gp, 88($a0)
        sd      $zero, 96($a0)

        move    $v0, $zero
        jr      $ra
        nop
        .end setjmp


        # void longjmp(jmp_buf env, int val)
        # $a0 = env pointer, $a1 = return value
        .globl longjmp
        .ent longjmp
longjmp:
        ld      $ra,  0($a0)
        ld      $sp,  8($a0)
        ld      $fp, 16($a0)

        ld      $s0, 24($a0)
        ld      $s1, 32($a0)
        ld      $s2, 40($a0)
        ld      $s3, 48($a0)
        ld      $s4, 56($a0)
        ld      $s5, 64($a0)
        ld      $s6, 72($a0)
        ld      $s7, 80($a0)

        ld      $gp, 88($a0)

        move    $v0, $a1
        bnez    $v0, 1f
        nop
        li      $v0, 1
1:
        jr      $ra
        nop
        .end longjmp


        # int sigsetjmp(sigjmp_buf env, int savemask)
        # $a0 = env pointer, $a1 = savemask

        .globl sigsetjmp
        .ent sigsetjmp
sigsetjmp:
        sd      $ra,  0($a0)
        sd      $sp,  8($a0)
        sd      $fp, 16($a0)
        sd      $s0, 24($a0)
        sd      $s1, 32($a0)
        sd      $s2, 40($a0)
        sd      $s3, 48($a0)
        sd      $s4, 56($a0)
        sd      $s5, 64($a0)
        sd      $s6, 72($a0)

        sd      $s7, 80($a0)
        sd      $gp, 88($a0)
        sd      $a1, 96($a0)

        move    $v0, $zero
        jr      $ra
        nop

        .end sigsetjmp

        # void siglongjmp(sigjmp_buf env, int val)
        # $a0 = env pointer, $a1 = return value
        .globl siglongjmp
        .ent siglongjmp

siglongjmp:
        b       longjmp
        nop
        .end siglongjmp
