#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <pmax.h>

        .text
        .set noreorder
        .set noat

        .globl __atomic_exchange_4
        .ent __atomic_exchange_4
__atomic_exchange_4:
        sync
1:
        ll      $v0, 0($a0)
        move    $t0, $a1
        sc      $t0, 0($a0)
        beqz    $t0, 1b
        nop
        sync
        ehb
        jr      $ra

        nop
        .end __atomic_exchange_4


        .globl __udiv
        .ent __udiv
__udiv:
        beqz    $a1, .Ludiv_zero
        nop
        divu    $zero, $a0, $a1

        mflo    $v0
        jr      $ra
        nop
.Ludiv_zero:
        move    $v0, $zero
        jr      $ra
        nop
        .end __udiv

        .globl __urem
        .ent __urem
__urem:
        beqz    $a1, .Lurem_zero
        nop

        divu    $zero, $a0, $a1
        mfhi    $v0
        jr      $ra
        nop
.Lurem_zero:
        move    $v0, $zero
        jr      $ra
        nop
        .end __urem

        .globl __udivdi3
        .ent __udivdi3
__udivdi3:
        beqz    $a1, .Ludiv64_zero
        nop
        ddivu   $zero, $a0, $a1
        mflo    $v0
        jr      $ra
        nop
.Ludiv64_zero:
        move    $v0, $zero
        jr      $ra
        nop
        .end __udivdi3

        .globl __umoddi3
        .ent __umoddi3
__umoddi3:
        beqz    $a1, .Lumod64_zero
        nop
        ddivu   $zero, $a0, $a1
        mfhi    $v0
        jr      $ra

        nop
.Lumod64_zero:
        move    $v0, $zero
        jr      $ra
        nop
        .end __umoddi3

        .globl __divdi3
        .ent __divdi3
__divdi3:
        beqz    $a1, .Ldiv64_zero

        nop
        ddiv    $zero, $a0, $a1
        mflo    $v0
        jr      $ra
        nop
.Ldiv64_zero:
        move    $v0, $zero
        jr      $ra

        nop
        .end __divdi3


        .globl __moddi3
        .ent __moddi3
__moddi3:

        beqz    $a1, .Lmod64_zero
        nop
        ddiv    $zero, $a0, $a1
        mfhi    $v0
        jr      $ra
        nop
.Lmod64_zero:
        move    $v0, $zero

        jr      $ra
        nop
        .end __moddi3

        .globl r_tp
        .ent r_tp
r_tp:

        move    $v0, $28
        jr      $ra
        nop
        .end r_tp

        .globl w_tp
        .ent w_tp
w_tp:

        move    $28, $a0
        jr      $ra
        nop
        .end w_tp

        .globl intr_on
        .ent intr_on
intr_on:
        mfc0    $t0, $12, 0
        ori     $t0, $t0, 0x0001
        mtc0    $t0, $12, 0
        ehb
        jr      $ra
        nop
        .end intr_on

        .globl intr_off
        .ent intr_off

intr_off:
        mfc0    $t0, $12, 0
        ori     $t0, $t0, 0x0001
        xori    $t0, $t0, 0x0001

        mtc0    $t0, $12, 0
        ehb
        jr      $ra
        nop
        .end intr_off

        .globl intr_get
        .ent intr_get
intr_get:
        mfc0    $t0, $12, 0
        andi    $v0, $t0, 0x0001
        jr      $ra
        nop
        .end intr_get

        .globl sfence_vma
        .ent sfence_vma
sfence_vma:
        sync
        ehb
        jr      $ra
        nop
        .end sfence_vma

        .globl r_sstatus
        .ent r_sstatus
r_sstatus:
        dmfc0   $v0, $12, 0
        jr      $ra
        nop
        .end r_sstatus

        .globl w_sstatus
        .ent w_sstatus
w_sstatus:
        dmtc0   $a0, $12, 0
        ehb
        jr      $ra
        nop
        .end w_sstatus


        .globl r_scause
        .ent r_scause
r_scause:
        dmfc0   $v0, $13, 0
        jr      $ra
        nop
        .end r_scause

        .globl r_sepc
        .ent r_sepc
r_sepc:
        dmfc0   $v0, $14, 0
        jr      $ra
        nop
        .end r_sepc

        .globl w_sepc
        .ent w_sepc
w_sepc:
        dmtc0   $a0, $14, 0
        ehb
        jr      $ra
        nop

        .end w_sepc

        .globl r_stval
        .ent r_stval
r_stval:
        dmfc0   $v0, $8, 0

        jr      $ra
        nop
        .end r_stval


        .globl r_time
        .ent r_time

r_time:
        mfc0    $v0, $9, 0
        jr      $ra
        nop

        .end r_time

        .globl w_stimecmp
        .ent w_stimecmp
w_stimecmp:
        mtc0    $a0, $11, 0
        ehb

        jr      $ra
        nop
        .end w_stimecmp
