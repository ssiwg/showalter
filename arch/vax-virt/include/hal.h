#ifndef _ARCH_VAX_HAL_H_
#define _ARCH_VAX_HAL_H_

#include <sys/types.h>

/* SIMH VAX IPL levels */
#define HAL_IPL_LOW		0x00U
#define HAL_IPL_CLOCK		0x18U
#define HAL_IPL_CONSOLE		0x14U
#define HAL_IPL_HIGH		0x1fU

/* Status / interrupt helper masks */
#define HAL_IE_TIMER		(1UL << 0)
#define HAL_IE_CONSOLE		(1UL << 1)

/* 100 Hz interval clock tick period in microseconds (10 ms) */
#define HAL_TICK_USEC		10000U

#ifndef __ASSEMBLER__
#ifndef _VAX_PTE_T_DEFINED_
#define _VAX_PTE_T_DEFINED_
typedef uint32 pte_t;
#endif

static inline uint64
hal_r_tp(void)
{
	uint32 x;

	asm volatile("movl %%r8, %0" : "=r"(x));
	return ((uint64)x);
}

static inline void
hal_w_tp(uint64 x)
{
	uint32 v = (uint32)x;

	asm volatile("movl %0, %%r8" : : "r"(v));
}

static inline void
hal_fence_rw(void)
{

	asm volatile("nop" : : : "memory");
}

static inline void
hal_wfi(void)
{

	asm volatile("nop" : : : "memory");
}

/* HAL lifecycle, MMU, SCB, timer, and SIMH console I/O */
uint64		hal_cpuid(void);
uint64		hal_clint_mtime(void);
void		hal_intr_on(void);
void		hal_intr_off(void);
int		hal_intr_get(void);
void		hal_scb_init(void (*)(void), void (*)(void),
		    void (*)(void), void (*)(void));
void		hal_timer_init(uint32);
void		hal_vm_init(uint32, uint32);

void		hal_vm_map_p0(pte_t *, uint32, uint32, uint32, uint32);
void		hal_vm_map_p1(pte_t *, uint32, uint32, uint32, uint32);
void		hal_vm_switch_proc(pte_t *, uint32, pte_t *, uint32);
void		hal_uart_init_hw(void);
void		hal_uart_putc(char);
int		hal_uart_getc(void);
void		hal_uart_write_thr(uint8);
int		hal_uart_read_rbr(void);
uint8		hal_uart_read_lsr(void);
uint8		hal_uart_read_isr(void);
void		hal_halt(void) __attribute__((noreturn));

void		elog(uint32 code);
void		arch_boot_init(uint64, uint64);
uint64		arch_boot_hartid(void);
uint64		arch_boot_dtb(void);
const char	*arch_boot_cmdline(void);
#endif /* !__ASSEMBLER__ */

#endif /* !_ARCH_VAX_HAL_H_ */
