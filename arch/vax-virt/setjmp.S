.text
	.align	2

	.globl	setjmp
	.type	setjmp, @function
	.globl	longjmp
	.type	longjmp, @function
	.globl	sigsetjmp
	.type	sigsetjmp, @function
	.globl	siglongjmp
	.type	siglongjmp, @function

setjmp:
	.word	0x0fff
	movl	4(%ap), %r0
	movl	%r0, 0(%r0)
	movl	8(%fp), 4(%r0)
	movl	12(%fp), 8(%r0)
	movl	16(%fp), 12(%r0)
	movl	%sp, 16(%r0)
	movl	%r1, 20(%r0)
	movl	%r2, 24(%r0)
	movl	%r3, 28(%r0)
	movl	%r4, 32(%r0)
	movl	%r5, 36(%r0)
	movl	%r6, 40(%r0)
	movl	%r7, 44(%r0)
	movl	%r8, 48(%r0)
	movl	%r9, 52(%r0)
	movl	%r10, 56(%r0)
	movl	%r11, 60(%r0)
	clrl	64(%r0)
	clrl	%r0
	ret

longjmp:
	.word	0x0000
	movl	4(%ap), %r0
	movl	4(%r0), 8(%fp)
	movl	8(%r0), 12(%fp)
	movl	12(%r0), 16(%fp)
	movl	16(%r0), %sp
	movl	24(%r0), %r2
	movl	28(%r0), %r3
	movl	32(%r0), %r4
	movl	36(%r0), %r5
	movl	40(%r0), %r6
	movl	44(%r0), %r7
	movl	48(%r0), %r8
	movl	52(%r0), %r9
	movl	56(%r0), %r10
	movl	60(%r0), %r11
	movl	8(%ap), %r0
	tstl	%r0
	bneq	1f
	movl	$1, %r0
1:
	ret

sigsetjmp:
	.word	0x0fff
	movl	4(%ap), %r0
	movl	8(%fp), 4(%r0)
	movl	12(%fp), 8(%r0)
	movl	16(%fp), 12(%r0)
	movl	%sp, 16(%r0)
	movl	%r1, 20(%r0)
	movl	%r2, 24(%r0)
	movl	%r3, 28(%r0)
	movl	%r4, 32(%r0)
	movl	%r5, 36(%r0)
	movl	%r6, 40(%r0)
	movl	%r7, 44(%r0)
	movl	%r8, 48(%r0)
	movl	%r9, 52(%r0)
	movl	%r10, 56(%r0)
	movl	%r11, 60(%r0)
	movl	8(%ap), 64(%r0)
	clrl	%r0
	ret

siglongjmp:
	.word	0x0000
	pushl	8(%ap)
	pushl	4(%ap)
	calls	$2, longjmp
	ret
