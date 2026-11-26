#ifndef _ARCH_RISCV64_HAL_H_
#define _ARCH_RISCV64_HAL_H_

#include <sys/types.h>

/* QEMU RISC-V virt machine base MMIO addresses */
#define HAL_UART0_BASE  0x10000000UL
#define HAL_CLINT_BASE  0x02000000UL
#define HAL_PLIC_BASE   0x0c000000UL

/* Supervisor status (sstatus) bits */
#define HAL_SSTATUS_SIE  (1UL << 1)
#define HAL_SSTATUS_SPIE (1UL << 5)
#define HAL_SSTATUS_SPP  (1UL << 8)

/* Supervisor interrupt enable / pending bits */
#define HAL_IE_SSIE    (1UL << 1)
#define HAL_IE_STIE    (1UL << 5)
#define HAL_IE_SEIE    (1UL << 9)
#define HAL_IE_CONSOLE HAL_IE_SEIE
#define HAL_IE_TIMER   HAL_IE_STIE

#ifndef HAL_TICK_USEC
#define HAL_TICK_USEC 100000U
#endif

#ifndef __ASSEMBLER__
static inline uint64
hal_r_tp(void)
{
        uint64 x;
        asm volatile("mv %0, tp" : "=r"(x));
        return x;
}

static inline void
hal_w_tp(uint64 x)
{
        asm volatile("mv tp, %0" : : "r"(x));
}

static inline uint64
hal_r_sstatus(void)
{
        uint64 x;
        asm volatile("csrr %0, sstatus" : "=r"(x));
        return x;
}

static inline void
hal_w_sstatus(uint64 x)
{
        asm volatile("csrw sstatus, %0" : : "r"(x));
}

static inline uint64
hal_r_sie(void)
{
        uint64 x;
        asm volatile("csrr %0, sie" : "=r"(x));
        return x;
}

static inline void
hal_w_sie(uint64 x)
{
        asm volatile("csrw sie, %0" : : "r"(x));
}

static inline uint64
hal_r_scause(void)
{
        uint64 x;
        asm volatile("csrr %0, scause" : "=r"(x));
        return x;
}

static inline uint64
hal_r_sepc(void)
{
        uint64 x;
        asm volatile("csrr %0, sepc" : "=r"(x));
        return x;
}

static inline void
hal_w_sepc(uint64 x)
{
        asm volatile("csrw sepc, %0" : : "r"(x));
}

static inline uint64
hal_r_stval(void)
{
        uint64 x;
        asm volatile("csrr %0, stval" : "=r"(x));
        return x;
}

static inline void
hal_w_satp(uint64 x)
{
        asm volatile("csrw satp, %0" : : "r"(x));
        asm volatile("sfence.vma zero, zero");
}

static inline void
hal_fence_rw(void)
{
        asm volatile("fence rw, rw" : : : "memory");
}

static inline void
hal_wfi(void)
{
        asm volatile("wfi");
}

/* HAL lifecycle & basic I/O */
uint64 hal_cpuid(void);
uint64 hal_clint_mtime(void);
void   hal_intr_on(void);
void   hal_intr_off(void);
int    hal_intr_get(void);
void   hal_uart_init_hw(void);
void   hal_uart_putc(char c);
void   hal_uart_write_thr(uint8 b);
int    hal_uart_read_rbr(void);
uint8  hal_uart_read_lsr(void);
uint8  hal_uart_read_isr(void);
void   hal_halt(void) __attribute__((noreturn));

void        arch_boot_init(uint64 hartid, uint64 dtb);
uint64      arch_boot_hartid(void);
uint64      arch_boot_dtb(void);
const char *arch_boot_cmdline(void);
#endif /* !__ASSEMBLER__ */

#endif
