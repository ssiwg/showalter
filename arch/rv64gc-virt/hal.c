#include <stdint.h>
#include <sys/types.h>
#include <sys/memlayout.h>
#include <dep_machdep.h>
#include <hal.h>

#ifndef UART0
#define UART0	0x10000000UL
#endif

#ifndef UART_THR
#define UART_THR	0U
#endif

#ifndef UART_RBR
#define UART_RBR	0U
#endif

#ifndef UART_IER
#define UART_IER	1U
#endif

#ifndef UART_FCR
#define UART_FCR	2U
#endif

#ifndef UART_LCR
#define UART_LCR	3U
#endif

#ifndef UART_LSR
#define UART_LSR	5U
#endif

#ifndef UART_LSR_RX_READY
#define UART_LSR_RX_READY	0x01U
#endif

#ifndef UART_LSR_TX_IDLE
#define UART_LSR_TX_IDLE	0x20U
#endif

extern char etext[];

static pte_t kernel_pagetable[512] __attribute__((aligned(PGSIZE)));
static pte_t kpg_l1_kern[512] __attribute__((aligned(PGSIZE)));
static pte_t kpg_l0_kern[512] __attribute__((aligned(PGSIZE)));
static pte_t kpg_l1_mmio[512] __attribute__((aligned(PGSIZE)));
static pte_t kpg_l0_uart[512] __attribute__((aligned(PGSIZE)));

volatile int hal_uart_ready = 0;

static uint8 uart_reg_read(uint32);
static void uart_reg_write(uint32, uint8);
static void map_4k_in_pt(pagetable_t, uint64, uint64, uint64);

static uint8
uart_reg_read(uint32 off)
{
	volatile uint8 *addr;

	addr = (volatile uint8 *)(uintptr_t)(UART0 + off);
	return *addr;
}

static void
uart_reg_write(uint32 off, uint8 val)
{
	volatile uint8 *addr;

	addr = (volatile uint8 *)(uintptr_t)(UART0 + off);
	*addr = val;
}

static void
map_4k_in_pt(pagetable_t root, uint64 va, uint64 pa, uint64 perm)
{
	uint64 i2;
	uint64 i1;
	uint64 i0;
	pagetable_t l1;
	pagetable_t l0;

	i2 = PX(2, va);
	i1 = PX(1, va);
	i0 = PX(0, va);
	l1 = 0;
	l0 = 0;

	if (i2 == 2ULL) {
		l1 = kpg_l1_kern;
		root[i2] = PA2PTE((uint64)(uintptr_t)l1) | PTE_V;
	} else if (i2 == 0ULL) {
		l1 = kpg_l1_mmio;
		root[i2] = PA2PTE((uint64)(uintptr_t)l1) | PTE_V;
	} else {
		return;
	}

	if (i2 == 2ULL && i1 == 0ULL) {
		l0 = kpg_l0_kern;
		l1[i1] = PA2PTE((uint64)(uintptr_t)l0) | PTE_V;
	} else if (i2 == 0ULL && i1 == 0x80ULL) {
		l0 = kpg_l0_uart;
		l1[i1] = PA2PTE((uint64)(uintptr_t)l0) | PTE_V;
	} else {
		return;
	}

	l0[i0] = PA2PTE(pa) | perm | PTE_V;
}

uint64
hal_cpuid(void)
{
	return r_tp();
}

void
hal_intr_on(void)
{
	w_sstatus(r_sstatus() | SSTATUS_SIE);
}

void
hal_intr_off(void)
{
	w_sstatus(r_sstatus() & ~SSTATUS_SIE);
}

int
hal_intr_get(void)
{
	return ((r_sstatus() & SSTATUS_SIE) != 0ULL) ? 1 : 0;
}

void
elog(uint32 code)
{
	static const char hex[] = "0123456789abcdef";
	int shift;

	hal_uart_putc('0');
	hal_uart_putc('x');
	for (shift = 28; shift >= 0; shift -= 4)
		hal_uart_putc(hex[(code >> shift) & 0x0fU]);
	hal_uart_putc(' ');
}

void
hal_scb_init(void (*trap_handler)(void), void (*timer_handler)(void),
    void (*console_rx_handler)(void), void (*console_tx_handler)(void))
{
	(void)timer_handler;
	(void)console_rx_handler;
	(void)console_tx_handler;

	elog(0x0200U);
	w_stvec((uint64)(uintptr_t)trap_handler & ~0x3ULL);
	elog(0x0201U);
	hal_fence_rw();
	elog(0x020fU);
}

void
hal_timer_init(uint32 period_usec)
{
	uint64 interval;
	uint64 now;

	interval = (period_usec == 0U) ?
	    10000000ULL : (uint64)period_usec * 10ULL;
	(void)interval;

	elog(0x0300U);
	now = hal_clint_mtime();
	elog(0x0301U);
	elog(0x0302U);
	hal_fence_rw();
	elog(0x030fU);
}

void
hal_vm_init(uint32 phys_end_pa, uint32 kernel_s0_base)
{
	uint64 base;
	uint64 end_addr;
	uint64 pa;
	uint64 i;
	uint64 perm;

	base = (kernel_s0_base != 0U) ? (uint64)kernel_s0_base : KERNBASE;
	end_addr = (uint64)phys_end_pa;

	elog(0x0400U);
	if (end_addr <= base)
		end_addr = base + (128ULL * 1024ULL * 1024ULL);

	for (i = 0ULL; i < 512ULL; i++) {
		kernel_pagetable[i] = 0ULL;
		kpg_l1_kern[i] = 0ULL;
		kpg_l0_kern[i] = 0ULL;
		kpg_l1_mmio[i] = 0ULL;
		kpg_l0_uart[i] = 0ULL;
	}

	/* Map UART0 MMIO (1 page) and kernel RAM [KERNBASE, end_addr). */
	map_4k_in_pt(kernel_pagetable, UART0, UART0, PTE_R | PTE_W);
	elog(0x0401U);

	for (pa = base; pa < end_addr; pa += PGSIZE) {
		perm = ((pa < (uint64)(uintptr_t)etext) && (pa >= base)) ?
		    (PTE_R | PTE_X) : (PTE_R | PTE_W);
		map_4k_in_pt(kernel_pagetable, pa, pa, perm);
	}
	elog(0x0402U);

	w_satp(MAKE_SATP(kernel_pagetable));
	sfence_vma();
	elog(0x0403U);
	hal_fence_rw();
	elog(0x040fU);
}

void
hal_uart_init_hw(void)
{
	elog(0x0500U);
	/* Disable interrupts, enable FIFOs, set 8N1 via LCR. */
	uart_reg_write(UART_IER, 0x00U);
	uart_reg_write(UART_FCR, 0x07U);
	uart_reg_write(UART_LCR, 0x03U);
	hal_fence_rw();
	hal_uart_ready = 1;
	hal_fence_rw();
	elog(0x050fU);
}

void
hal_uart_putc(char c)
{
	while ((uart_reg_read(UART_LSR) & UART_LSR_TX_IDLE) == 0U) {
	}
	uart_reg_write(UART_THR, (uint8)c);
}

int
hal_uart_getc(void)
{
	if ((uart_reg_read(UART_LSR) & UART_LSR_RX_READY) != 0U)
		return (int)uart_reg_read(UART_RBR);
	return -1;
}

void
hal_uart_write_thr(uint8 b)
{
	uart_reg_write(UART_THR, b);
	hal_fence_rw();
}

int
hal_uart_read_rbr(void)
{
	return hal_uart_getc();
}

uint8
hal_uart_read_lsr(void)
{
	return uart_reg_read(UART_LSR);
}

uint8
hal_uart_read_isr(void)
{
	uint8 status;

	status = 0U;
	if ((uart_reg_read(UART_LSR) & UART_LSR_RX_READY) != 0U)
		status |= (uint8)HAL_IE_CONSOLE;
	return status;
}

void
hal_halt(void)
{
	hal_intr_off();
	for (;;)
		__asm__ volatile("wfi");
}

void
start_dump_hex(uint64 x)
{
	static const char hex[] = "0123456789abcdef";
	int i;

	hal_uart_putc('0');
	hal_uart_putc('x');
	for (i = 60; i >= 0; i -= 4)
		hal_uart_putc(hex[(x >> i) & 0x0fULL]);
	hal_uart_putc('\n');
}

uint64
hal_clint_mtime(void)
{
	unsigned long val;

	__asm__ volatile("rdtime %0" : "=r"(val));
	return (uint64)val;
}
