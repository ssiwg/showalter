/*
- stand_start.S - Standalone MIPS64 entry stub for sash.elf.
 */

        .set noreorder

        .set noat
        .globl _stand_start
        .section .text.start, "ax", @progbits

_stand_start:
        dla     $gp, _gp
        dla     $sp, _stand_stack_top
        daddiu  $sp, $sp, -32

        dla     $t0, __bss_start
        dla     $t1, _end
1:
        sltu    $at, $t0, $t1
        beqz    $at, 2f
        sd      $zero, 0($t0)

        daddiu  $t0, $t0, 8

        b       1b
        nop

2:
        jal     boot_main
        nop

3:

        b       3b
        nop

        .section .bss
        .align 4
_stand_stack:
        .space  16384
_stand_stack_top:
