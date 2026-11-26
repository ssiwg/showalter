/*
 * Self-contained VAX runtime and atomic helpers.
 */
#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <hal.h>

/* VAX Internal Processor Register (IPR) numbers */
#define IPR_IPL         0x12

        .text

/*
 * uint32 __atomic_exchange_4(volatile void *ptr, uint32 val, int model)
 * AP layout: 4(ap) = ptr, 8(ap) = val, 12(ap) = model.
 */
        .globl  __atomic_exchange_4
        .type   __atomic_exchange_4, @function
        .align  2
__atomic_exchange_4:
        .word   0x0000
        movl    4(%ap), %r0
        movl    8(%ap), %r1
        mfpr    $IPR_IPL, %r2
        mtpr    $HAL_IPL_HIGH, $IPR_IPL
        movl    (%r0), %r3
        movl    %r1, (%r0)
        mtpr    %r2, $IPR_IPL
        movl    %r3, %r0
        ret
        .size   __atomic_exchange_4, . - __atomic_exchange_4

/*
 * uint32 __udiv(uint32 dividend, uint32 divisor)
 * AP layout: 4(ap) = dividend, 8(ap) = divisor.
 */
        .globl  __udiv
        .type   __udiv, @function
        .align  2
__udiv:
        .word   0x0000
        movl    4(%ap), %r0
        movl    8(%ap), %r1
        tstl    %r1
        beql    .Ludiv_zero
        clrl    %r2
        movl    $32, %r3
.Ludiv_loop:
        addl2   %r2, %r2
        bbc     $31, %r0, .Ludiv_nocarry
        incl    %r2
.Ludiv_nocarry:
        addl2   %r0, %r0
        cmpl    %r2, %r1
        blssu   .Ludiv_next
        subl2   %r1, %r2
        incl    %r0
.Ludiv_next:
        sobgtr  %r3, .Ludiv_loop
        ret
.Ludiv_zero:
        clrl    %r0
        ret
        .size   __udiv, . - __udiv

/*
 * uint32 __urem(uint32 dividend, uint32 divisor)
 * AP layout: 4(ap) = dividend, 8(ap) = divisor.
 */
        .globl  __urem
        .type   __urem, @function
        .align  2
__urem:
        .word   0x0000
        movl    4(%ap), %r0
        movl    8(%ap), %r1
        tstl    %r1
        beql    .Lurem_zero
        clrl    %r2
        movl    $32, %r3
.Lurem_loop:
        addl2   %r2, %r2
        bbc     $31, %r0, .Lurem_nocarry
        incl    %r2
.Lurem_nocarry:
        addl2   %r0, %r0
        cmpl    %r2, %r1
        blssu   .Lurem_next
        subl2   %r1, %r2
.Lurem_next:
        sobgtr  %r3, .Lurem_loop
        movl    %r2, %r0
        ret
.Lurem_zero:
        clrl    %r0
        ret
        .size   __urem, . - __urem

/*
 * uint64 __udivdi3(uint64 n, uint64 d)
 * AP layout: 4(ap)=n_lo, 8(ap)=n_hi, 12(ap)=d_lo, 16(ap)=d_hi.
 * Returns 64-bit quotient in r0 (low) and r1 (high).
 */
        .globl  __udivdi3
        .type   __udivdi3, @function
        .align  2
__udivdi3:
        .word   0x0000
        movl    4(%ap), %r0
        movl    8(%ap), %r1
        movl    12(%ap), %r2
        movl    16(%ap), %r3
        movl    %r2, %r4
        bisl2   %r3, %r4
        beql    .Ludiv64_zero
        clrl    %r4
        clrl    %r5
        clrl    %r6
        clrl    %r7
        movl    $64, %r8
.Ludiv64_loop:
        addl2   %r6, %r6
        adwc    %r7, %r7
        bbc     $31, %r1, .Ludiv64_nocarry
        incl    %r6
.Ludiv64_nocarry:
        addl2   %r0, %r0
        adwc    %r1, %r1
        cmpl    %r7, %r3
        blssu   .Ludiv64_shq
        bgtru   .Ludiv64_sub
        cmpl    %r6, %r2
        blssu   .Ludiv64_shq
.Ludiv64_sub:
        subl2   %r2, %r6
        sbwc    %r3, %r7
        addl2   %r4, %r4
        adwc    %r5, %r5
        incl    %r4
        brb     .Ludiv64_next
.Ludiv64_shq:
        addl2   %r4, %r4
        adwc    %r5, %r5
.Ludiv64_next:
        decl    %r8
        bneq    .Ludiv64_loop
        movl    %r4, %r0
        movl    %r5, %r1
        ret
.Ludiv64_zero:
        clrl    %r0
        clrl    %r1
        ret
        .size   __udivdi3, . - __udivdi3

/*
 * uint64 __umoddi3(uint64 n, uint64 d)
 * Returns 64-bit remainder in r0 (low) and r1 (high).
 */
        .globl  __umoddi3
        .type   __umoddi3, @function
        .align  2
__umoddi3:
        .word   0x0000
        movl    4(%ap), %r0
        movl    8(%ap), %r1
        movl    12(%ap), %r2
        movl    16(%ap), %r3
        movl    %r2, %r4
        bisl2   %r3, %r4
        beql    .Lumod64_zero
        clrl    %r6
        clrl    %r7
        movl    $64, %r8
.Lumod64_loop:
        addl2   %r6, %r6
        adwc    %r7, %r7
        bbc     $31, %r1, .Lumod64_nocarry
        incl    %r6
.Lumod64_nocarry:
        addl2   %r0, %r0
        adwc    %r1, %r1
        cmpl    %r7, %r3
        blssu   .Lumod64_next
        bgtru   .Lumod64_sub
        cmpl    %r6, %r2
        blssu   .Lumod64_next
.Lumod64_sub:
        subl2   %r2, %r6
        sbwc    %r3, %r7
.Lumod64_next:
        decl    %r8
        bneq    .Lumod64_loop
        movl    %r6, %r0
        movl    %r7, %r1
        ret
.Lumod64_zero:
        clrl    %r0
        clrl    %r1
        ret
        .size   __umoddi3, . - __umoddi3

/*
 * int64 __divdi3(int64 n, int64 d)
 * AP layout: 4(ap)=n_lo, 8(ap)=n_hi, 12(ap)=d_lo, 16(ap)=d_hi.
 * Returns 64-bit quotient in r0 (low) and r1 (high).
 */
        .globl  __divdi3
        .type   __divdi3, @function
        .align  2
__divdi3:
        .word   0x0200
        movl    4(%ap), %r0
        movl    8(%ap), %r1
        movl    12(%ap), %r2
        movl    16(%ap), %r3
        clrl    %r9

        tstl    %r1
        bgeq    .Ldiv64_n_pos
        incl    %r9
        mcoml   %r0, %r0
        mcoml   %r1, %r1
        addl2   $1, %r0
        adwc    $0, %r1
.Ldiv64_n_pos:

        tstl    %r3
        bgeq    .Ldiv64_d_pos
        xorl2   $1, %r9
        mcoml   %r2, %r2
        mcoml   %r3, %r3
        addl2   $1, %r2
        adwc    $0, %r3
.Ldiv64_d_pos:

        pushl   %r3
        pushl   %r2
        pushl   %r1
        pushl   %r0
        calls   $4, __udivdi3

        blbc    %r9, .Ldiv64_done
        mcoml   %r0, %r0
        mcoml   %r1, %r1
        addl2   $1, %r0
        adwc    $0, %r1
.Ldiv64_done:
        ret
        .size   __divdi3, . - __divdi3

/*
 * int64 __moddi3(int64 n, int64 d)
 * AP layout: 4(ap)=n_lo, 8(ap)=n_hi, 12(ap)=d_lo, 16(ap)=d_hi.
 * Returns 64-bit remainder in r0 (low) and r1 (high).
 */
        .globl  __moddi3
        .type   __moddi3, @function
        .align  2
__moddi3:
        .word   0x0200
        movl    4(%ap), %r0
        movl    8(%ap), %r1
        movl    12(%ap), %r2
        movl    16(%ap), %r3
        movl    %r1, %r9

        tstl    %r1
        bgeq    .Lmod64_n_pos
        mcoml   %r0, %r0
        mcoml   %r1, %r1
        addl2   $1, %r0
        adwc    $0, %r1
.Lmod64_n_pos:

        tstl    %r3
        bgeq    .Lmod64_d_pos
        mcoml   %r2, %r2
        mcoml   %r3, %r3
        addl2   $1, %r2
        adwc    $0, %r3
.Lmod64_d_pos:

        pushl   %r3
        pushl   %r2
        pushl   %r1
        pushl   %r0
        calls   $4, __umoddi3

        tstl    %r9
        bgeq    .Lmod64_done
        mcoml   %r0, %r0
        mcoml   %r1, %r1
        addl2   $1, %r0
        adwc    $0, %r1
.Lmod64_done:
        ret
        .size   __moddi3, . - __moddi3
