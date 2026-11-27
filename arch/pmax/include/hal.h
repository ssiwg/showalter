#ifndef _ARCH_PMAX_HAL_H_
#define _ARCH_PMAX_HAL_H_

#include <sys/types.h>
#include <pmax.h>

#define HAL_UART0_BASE  PMAX_UART_BASE
#define HAL_CLINT_BASE  0x02000000UL
#define HAL_PLIC_BASE   0x0c000000UL

#define HAL_SSTATUS_SIE  (1UL << 0)
#define HAL_SSTATUS_SPIE (1UL << 1)
#define HAL_SSTATUS_SPP  (1UL << 4)

#define HAL_IE_SSIE    (1UL << 8)
#define HAL_IE_STIE    (1UL << 15)
#define HAL_IE_SEIE    (1UL << 10)
#define HAL_IE_CONSOLE HAL_IE_SEIE

#define HAL_IE_TIMER   HAL_IE_STIE


#ifndef HAL_TICK_USEC
#define HAL_TICK_USEC (1000000U / (uint32)PMAX_TICK_HZ)
#endif

#ifndef __ASSEMBLER__
static inline uint64
hal_r_tp(void)
{
        uint64 x;
        __asm__ volatile("move %0, $28" : "=r"(x));
        return x;

}


static inline void
hal_w_tp(uint64 x)
{
        __asm__ volatile("move $28, %0" : : "r"(x));
}

static inline uint64
hal_r_sstatus(void)
{

        uint64 x;
        __asm__ volatile("dmfc0 %0, $12, 0" : "=r"(x));
        return x;
}

static inline void
hal_w_sstatus(uint64 x)
{
        __asm__ volatile("dmtc0 %0, $12, 0\n\tehb" : : "r"(x));
}

static inline uint64
hal_r_sie(void)

{
        return hal_r_sstatus() & 0xff00ULL;
}


static inline void

hal_w_sie(uint64 x)
{
        uint64 cur = hal_r_sstatus() & ~0xff00ULL;
        hal_w_sstatus(cur | (x & 0xff00ULL));

}


static inline uint64
hal_r_scause(void)

{
        uint64 x;
        __asm__ volatile("dmfc0 %0, $13, 0" : "=r"(x));
        return x;
}

static inline uint64
hal_r_sepc(void)
{
        uint64 x;
        __asm__ volatile("dmfc0 %0, $14, 0" : "=r"(x));
        return x;
}

static inline void
hal_w_sepc(uint64 x)
{
        __asm__ volatile("dmtc0 %0, $14, 0\n\tehb" : : "r"(x));
}

static inline uint64

hal_r_stval(void)

{
        uint64 x;
        __asm__ volatile("dmfc0 %0, $8, 0" : "=r"(x));
        return x;
}

static inline void
hal_w_satp(uint64 x)
{
        (void)x;
        __asm__ volatile("sync\n\tehb" : : : "memory");
}

static inline void
hal_fence_rw(void)
{
        __asm__ volatile("sync\n\tehb" : : : "memory");

}


static inline void
hal_wfi(void)

{
        __asm__ volatile("wait");
}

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

void        arch_boot_init(uint64 cpuid, uint64 arg1);
uint64      arch_boot_hartid(void);
uint64      arch_boot_dtb(void);
const char *arch_boot_cmdline(void);
#endif /* !__ASSEMBLER__ */


#endif /* !_ARCH_PMAX_HAL_H_ */
