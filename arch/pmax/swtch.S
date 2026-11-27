#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <pmax.h>

        .text
        .globl swtch

        .ent swtch
        .set noreorder
        .set noat
swtch:
        sd      $ra, 0($a0)
        sd      $sp, 8($a0)

        sd      $s0, 16($a0)
        sd      $s1, 24($a0)
        sd      $s2, 32($a0)
        sd      $s3, 40($a0)
        sd      $s4, 48($a0)
        sd      $s5, 56($a0)
        sd      $s6, 64($a0)
        sd      $s7, 72($a0)

        sd      $fp, 80($a0)

        ld      $ra, 0($a1)

        ld      $sp, 8($a1)
        ld      $s0, 16($a1)
        ld      $s1, 24($a1)

        ld      $s2, 32($a1)
        ld      $s3, 40($a1)
        ld      $s4, 48($a1)
        ld      $s5, 56($a1)
        ld      $s6, 64($a1)
        ld      $s7, 72($a1)
        ld      $fp, 80($a1)


        jr      $ra
        nop
        .end swtch
