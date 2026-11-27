#include <stdint.h>
#include <sys/types.h>
#include <sys/memlayout.h>
#include <dep_machdep.h>
#include <hal.h>
#include <pmax.h>

#define CONS_TX_DATA    0U

#define CONS_RX_DATA    0U
#define CONS_IRQ_EN     1U
#define CONS_CTRL       2U
#define CONS_LINE_CFG   3U
#define CONS_STATUS     5U

#define CONS_ST_RX_RDY  0x01U
#define CONS_ST_TX_RDY  0x20U

extern char etext[];


volatile int hal_uart_ready = 0;

static uint8
uart_reg_read(uint32 off)
{
        volatile uint8 *addr;


        addr = (volatile uint8 *)(uintptr_t)(PMAX_CONS_BASE +
            ((uint64)off * (uint64)PMAX_CONS_STRIDE));
        return *addr;
}


static void
uart_reg_write(uint32 off, uint8 val)
{
        volatile uint8 *addr;

        addr = (volatile uint8 *)(uintptr_t)(PMAX_CONS_BASE +
            ((uint64)off * (uint64)PMAX_CONS_STRIDE));
        *addr = val;
}

uint64
hal_cpuid(void)
{

        return r_tp();
}

void
hal_intr_on(void)
{

        w_sstatus(r_sstatus() | 0x0001ULL);

}


void
hal_intr_off(void)
{
        w_sstatus(r_sstatus() & ~0x0001ULL);
}

int
hal_intr_get(void)
{
        return ((r_sstatus() & 0x0001ULL) != 0ULL) ? 1 : 0;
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
        (void)trap_handler;

        (void)timer_handler;
        (void)console_rx_handler;
        (void)console_tx_handler;

        elog(0x0200U);
        elog(0x0201U);
        hal_fence_rw();
        elog(0x020fU);
}

void
hal_timer_init(uint32 period_usec)

{
        uint64 delta;
        uint64 now;

        if (period_usec == 0U)
                delta = PMAX_TIMER_HZ / PMAX_TICK_HZ;
        else
                delta = ((uint64)period_usec * PMAX_TIMER_HZ) / 1000000ULL;

        elog(0x0300U);
        now = hal_clint_mtime();
        elog(0x0301U);
        w_stimecmp((uint32)(now + delta));
        elog(0x0302U);
        hal_fence_rw();

        elog(0x030fU);
}

void
hal_vm_init(uint32 phys_end_pa, uint32 kernel_s0_base)
{
        (void)phys_end_pa;
        (void)kernel_s0_base;

        elog(0x0400U);
        elog(0x0401U);
        elog(0x0402U);
        sfence_vma();

        elog(0x0403U);
        hal_fence_rw();
        elog(0x040fU);
}

void
hal_uart_init_hw(void)
{

        elog(0x0500U);
        uart_reg_write(CONS_IRQ_EN, 0x00U);
        uart_reg_write(CONS_CTRL, 0x07U);
        uart_reg_write(CONS_LINE_CFG, 0x03U);
        hal_fence_rw();
        hal_uart_ready = 1;
        hal_fence_rw();
        elog(0x050fU);
}

void
hal_uart_putc(char c)
{
        while ((uart_reg_read(CONS_STATUS) & CONS_ST_TX_RDY) == 0U) {
        }
        uart_reg_write(CONS_TX_DATA, (uint8)c);
}


int
hal_uart_getc(void)
{

        if ((uart_reg_read(CONS_STATUS) & CONS_ST_RX_RDY) != 0U)
                return (int)uart_reg_read(CONS_RX_DATA);
        return -1;
}

void

hal_uart_write_thr(uint8 b)
{
        uart_reg_write(CONS_TX_DATA, b);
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
        return uart_reg_read(CONS_STATUS);
}

uint8
hal_uart_read_isr(void)

{
        uint8 status;


        status = 0U;

        if ((uart_reg_read(CONS_STATUS) & CONS_ST_RX_RDY) != 0U)
                status |= (uint8)HAL_IE_CONSOLE;
        return status;
}

void
hal_halt(void)
{
        hal_intr_off();
        for (;;)
                __asm__ volatile("wait");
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
        return (uint64)r_time();
}
