#ifndef _SYS_MEMLAYOUT_H_
#define _SYS_MEMLAYOUT_H_

#include <sys/types.h>
#include <hal.h>
#include <dep_machdep.h>

/*
 * Default page size and virtual address ceiling when not defined by the
 * target architecture or machine-dependent headers.
 */
#ifndef PGSIZE
#define PGSIZE		4096U
#endif

#ifndef MAXVA
#define MAXVA		(1UL << (9 + 9 + 9 + 12 - 1))
#endif

/*
 * Default MMIO and interrupt controller base addresses. Architectures with
 * different hardware maps should define HAL_*_BASE or override these macros.
 */
#ifndef HAL_UART0_BASE
#define HAL_UART0_BASE	0x10000000UL
#endif

#ifndef HAL_CLINT_BASE
#define HAL_CLINT_BASE	0x02000000UL
#endif

#ifndef HAL_PLIC_BASE
#define HAL_PLIC_BASE	0x0c000000UL
#endif

#ifndef UART0
#define UART0		HAL_UART0_BASE
#endif

#ifndef UART0_IRQ
#define UART0_IRQ	10
#endif

#ifndef VIRTIO0
#define VIRTIO0		0x10001000UL
#endif

#ifndef VIRTIO0_IRQ
#define VIRTIO0_IRQ	1
#endif

#ifndef CLINT_BASE
#define CLINT_BASE	HAL_CLINT_BASE
#endif

#ifndef CLINT
#define CLINT(hart)	(CLINT_BASE + ((hart) * 4))
#endif

#ifndef PLIC
#define PLIC		HAL_PLIC_BASE
#endif

#ifndef PLIC_PRIORITY
#define PLIC_PRIORITY		(PLIC + 0x0)
#endif

#ifndef PLIC_PENDING
#define PLIC_PENDING		(PLIC + 0x1000)
#endif

#ifndef PLIC_SENABLE
#define PLIC_SENABLE(hart)	(PLIC + 0x2080 + ((hart) * 0x100))
#endif

#ifndef PLIC_SPRIORITY
#define PLIC_SPRIORITY(hart)	(PLIC + 0x201000 + ((hart) * 0x2000))
#endif

#ifndef PLIC_SCLAIM
#define PLIC_SCLAIM(hart)	(PLIC + 0x201004 + ((hart) * 0x2000))
#endif

/*
 * Default physical and virtual address space layout when not supplied by
 * the architecture or machine configuration.
 */
#ifndef KERNBASE
#define KERNBASE	0x80000000UL
#endif

#ifndef PHYSTOP
#define PHYSTOP		(KERNBASE + (128UL * 1024U * 1024U))
#endif

#ifndef TRAMPOLINE
#define TRAMPOLINE	(MAXVA - PGSIZE)
#endif

#ifndef KSTACK
#define KSTACK(p)	(TRAMPOLINE - ((((p) + 1) * 2) * PGSIZE))
#endif

#ifndef TRAPFRAME
#define TRAPFRAME	(TRAMPOLINE - PGSIZE)
#endif

#endif				/* !_SYS_MEMLAYOUT_H_ */
