#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <pmax.h>

        .text
        .globl kernelvec
        .globl kerneltrap

        .ent kernelvec
        .set noreorder
        .set noat
kernelvec:
        daddiu  $sp, $sp, -256

        sd      $ra, 0($sp)
        sd      $gp, 16($sp)
        sd      $t0, 32($sp)
        sd      $t1, 40($sp)
        sd      $t2, 48($sp)

        sd      $a0, 72($sp)
        sd      $a1, 80($sp)
        sd      $a2, 88($sp)
        sd      $a3, 96($sp)
        sd      $a4, 104($sp)

        sd      $a5, 112($sp)
        sd      $a6, 120($sp)

        sd      $a7, 128($sp)
        sd      $t3, 216($sp)
        sd      $t8, 224($sp)
        sd      $t9, 232($sp)


        jal     kerneltrap

        nop

        ld      $ra, 0($sp)
        ld      $gp, 16($sp)
        ld      $t0, 32($sp)
        ld      $t1, 40($sp)
        ld      $t2, 48($sp)
        ld      $a0, 72($sp)
        ld      $a1, 80($sp)
        ld      $a2, 88($sp)

        ld      $a3, 96($sp)
        ld      $a4, 104($sp)
        ld      $a5, 112($sp)
        ld      $a6, 120($sp)
        ld      $a7, 128($sp)
        ld      $t3, 216($sp)
        ld      $t8, 224($sp)
        ld      $t9, 232($sp)

        daddiu  $sp, $sp, 256
        eret
        nop
        .end kernelvec
