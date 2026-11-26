/*
 * Copyright (c) 2026
 * Machine-dependent startup for rv64gc-virt.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <dep_machdep.h>
#include <hal.h>

#define MAX_HARTS	4UL

extern void main(void);
extern void kernelvec(void);
extern void elog(uint32);
extern void _entry(void);
extern volatile uint64 ap_release;

void timervec(void);
void console_rx_vec(void);
void console_tx_vec(void);
void ap_start(uint64);
void start(uint64, uint64);
static void start_secondary_harts(uint64);
static void timerinit(void);

static void
start_secondary_harts(uint64 boot_hart)
{
	unsigned long hart;

	elog(0x0151U);
	ap_release = 1ULL;
	hal_fence_rw();

	for (hart = 0UL; hart < MAX_HARTS; hart++) {
		if (hart == boot_hart)
			continue;
		elog(0x0153U);
		/* Bypass sbi_hart_start while HSM ecall stalls in firmware. */
		elog(0x0154U);
	}
	elog(0x0152U);
}

void
timervec(void)
{
}

void
console_rx_vec(void)
{
}

void
console_tx_vec(void)
{
}

static void
timerinit(void)
{
	elog(0x0140U);
	hal_timer_init(HAL_TICK_USEC);
	elog(0x0141U);
}

void
ap_start(uint64 hartid)
{
	w_tp(hartid);
	w_stvec((uint64)(uintptr_t)kernelvec & ~0x3ULL);
	w_satp(r_satp());
	sfence_vma();
	hal_fence_rw();

	main();
}

void
start(uint64 hartid, uint64 dtb)
{
	elog(0x0100U);

	arch_boot_init(hartid, dtb);
	elog(0x0110U);

	hal_scb_init(kernelvec, timervec, console_rx_vec, console_tx_vec);
	elog(0x0115U);

	hal_vm_init(PHYSTOP, KERNBASE);
	elog(0x0120U);

	hal_uart_init_hw();
	elog(0x0135U);

	timerinit();
	elog(0x0150U);

	start_secondary_harts(hartid);
	elog(0x0158U);

	main();
	elog(0x0160U);
}
