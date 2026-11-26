#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif
#include <sys/machdep.h>
#include <sys/memlayout.h>

/*
 * Context switch between kernel threads:
 *   swtch(struct context **old, struct context *new)
 *
 * Layout of struct context (8 longwords = 32 bytes):
 *   0: r6   4: r7   8: r8   12: r9
 *  16: r10 20: r11 24: fp   28: pc
 */
        .text
        .globl swtch
        .align 2

swtch:
        .word 0x0fc0            /* Save mask for R6..R11 (bits 6..11). */

        movl 4(%ap), %r0        /* &old_ctx */
        movl 8(%ap), %r1        /* new_ctx */

        movl (%r0), %r2         /* old_ctx = *old */
        tstl %r2
        beql restore_new

        movl %r6, 0(%r2)
        movl %r7, 4(%r2)
        movl %r8, 8(%r2)
        movl %r9, 12(%r2)
        movl %r10, 16(%r2)
        movl %r11, 20(%r2)
        movl %fp, 24(%r2)
        movl 16(%fp), 28(%r2)  /* Saved return PC in CALLS stack frame */

restore_new:
        tstl %r1
        beql done

        movl 0(%r1), %r6
        movl 4(%r1), %r7
        movl 8(%r1), %r8
        movl 12(%r1), %r9
        movl 16(%r1), %r10
        movl 20(%r1), %r11
        movl 24(%r1), %fp
        tstl %fp
        beql no_frame_pc
        movl 28(%r1), 16(%fp)  /* Restore return PC into CALLS stack frame */

no_frame_pc:
        movl %r1, (%r0)         /* *old = new_ctx */

done:
        ret
