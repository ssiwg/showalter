/*
 * Self-contained RV64GC runtime and atomic helpers.
 */
#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <hal.h>

        .text

/*
 * uint32 __atomic_exchange_4(volatile void *ptr, uint32 val, int model)
 * a0 = ptr, a1 = val, a2 = model.
 * Returns previous 32-bit value sign/zero-extended in a0.
 */
        .globl  __atomic_exchange_4
        .type   __atomic_exchange_4, @function
        .align  2
__atomic_exchange_4:
        amoswap.w.aqrl a0, a1, (a0)
        sext.w  a0, a0
        ret
        .size   __atomic_exchange_4, . - __atomic_exchange_4

/*
 * uint32 __udiv(uint32 dividend, uint32 divisor)
 * a0 = dividend, a1 = divisor.
 */
        .globl  __udiv
        .type   __udiv, @function
        .align  2
__udiv:
        beqz    a1, .Ludiv_zero
        divuw   a0, a0, a1
        ret
.Ludiv_zero:
        li      a0, 0
        ret
        .size   __udiv, . - __udiv

/*
 * uint32 __urem(uint32 dividend, uint32 divisor)
 * a0 = dividend, a1 = divisor.
 */
        .globl  __urem
        .type   __urem, @function
        .align  2
__urem:
        beqz    a1, .Lurem_zero
        remuw   a0, a0, a1
        ret
.Lurem_zero:
        li      a0, 0
        ret
        .size   __urem, . - __urem

/*
 * uint64 __udivdi3(uint64 n, uint64 d)
 * a0 = n, a1 = d. Returns 64-bit quotient in a0.
 */
        .globl  __udivdi3
        .type   __udivdi3, @function
        .align  2
__udivdi3:
        beqz    a1, .Ludiv64_zero
        divu    a0, a0, a1
        ret
.Ludiv64_zero:
        li      a0, 0
        ret
        .size   __udivdi3, . - __udivdi3

/*
 * uint64 __umoddi3(uint64 n, uint64 d)
 * a0 = n, a1 = d. Returns 64-bit remainder in a0.
 */
        .globl  __umoddi3
        .type   __umoddi3, @function
        .align  2
__umoddi3:
        beqz    a1, .Lumod64_zero
        remu    a0, a0, a1
        ret
.Lumod64_zero:
        li      a0, 0
        ret
        .size   __umoddi3, . - __umoddi3

/*
 * int64 __divdi3(int64 n, int64 d)
 * a0 = n, a1 = d. Returns 64-bit quotient in a0.
 */
        .globl  __divdi3
        .type   __divdi3, @function
        .align  2
__divdi3:
        beqz    a1, .Ldiv64_zero
        div     a0, a0, a1
        ret
.Ldiv64_zero:
        li      a0, 0
        ret
        .size   __divdi3, . - __divdi3

/*
 * int64 __moddi3(int64 n, int64 d)
 * a0 = n, a1 = d. Returns 64-bit remainder in a0.
 */
        .globl  __moddi3
        .type   __moddi3, @function
        .align  2
__moddi3:
        beqz    a1, .Lmod64_zero
        rem     a0, a0, a1
        ret
.Lmod64_zero:
        li      a0, 0
        ret
        .size   __moddi3, . - __moddi3
