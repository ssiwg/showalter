#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <pmax.h>

        .section .bss
        .globl boot_cpu, boot_arg1, ap_release
        .extern stack0
        .align 8
boot_cpu:
        .dword  0
boot_arg1:
        .dword  0
ap_release:
        .dword  0

        .section .text.entry, "ax", @progbits

        .globl _entry
        .ent _entry

        .set noreorder
        .set noat
_entry:
        # Enable CP0 CU0 (bit 28) and KX (bit 7), clear IE (bit 0)
        mfc0    $t0, $12, 0
        lui     $t1, 0x1000
        or      $t0, $t0, $t1

        ori     $t0, $t0, 0x0080
        ori     $t0, $t0, 0x0001
        xori    $t0, $t0, 0x0001
        mtc0    $t0, $12, 0
        ehb


        # Force boot CPU 0 for initial bring-up
        move    $28, $zero
        b       .Lcpu0_boot
        nop

.Lap_wait:
        dla     $t0, ap_release
        ld      $t1, 0($t0)
        beqz    $t1, .Lap_wait
        nop

        dla     $gp, _gp
        dla     $sp, stack0
        li      $t0, STACKSIZE
        daddiu  $t1, $28, 1
        dmult   $t1, $t0
        mflo    $t2
        daddu   $sp, $sp, $t2

        daddiu  $sp, $sp, -32

        move    $a0, $28
        dla     $t9, ap_start
        jalr    $t9
        nop

.Lap_spin:
        wait
        b       .Lap_spin
        nop

.Lcpu0_boot:
        dla     $t0, boot_cpu
        sd      $a0, 0($t0)

        dla     $t0, boot_arg1
        sd      $a1, 0($t0)


        dla     $gp, _gp
        dla     $sp, stack0
        li      $t0, STACKSIZE
        daddu   $sp, $sp, $t0
        daddiu  $sp, $sp, -32

        dla     $t0, boot_cpu
        ld      $a0, 0($t0)
        dla     $t0, boot_arg1
        ld      $a1, 0($t0)


        dla     $t9, start
        jalr    $t9

        nop

.Lspin:
        wait
        b       .Lspin
        nop
        .end _entry
