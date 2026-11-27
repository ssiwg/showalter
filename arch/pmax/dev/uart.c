/*
 * Generic serial console driver for arch/pmax.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/proc.h>
#include <sys/defs.h>

#include <sys/systm.h>
#include <pmax.h>

#define CONS_RX_DATA    0U
#define CONS_TX_DATA    0U
#define CONS_IRQ_EN     1U
#define CONS_CTRL       2U
#define CONS_LINE_CFG   3U
#define CONS_STATUS     5U

#define CONS_IRQ_RX     (1U << 0)
#define CONS_IRQ_TX     (1U << 1)
#define CONS_CTRL_RST   0x07U

#define CONS_CFG_8N1    0x03U
#define CONS_ST_RX_RDY  (1U << 0)
#define CONS_ST_TX_RDY  (1U << 5)

static inline volatile uint8 *
cons_addr(uint32 off)
{
        uintptr_t base = (uintptr_t)PMAX_CONS_BASE;
        uintptr_t step = (uintptr_t)off * (uintptr_t)PMAX_CONS_STRIDE;

        return (volatile uint8 *)(base + step);
}

static inline uint8
cons_reg_read(uint32 off)
{

        return *cons_addr(off);
}

static inline void
cons_reg_write(uint32 off, uint8 val)
{
        *cons_addr(off) = val;
        hal_fence_rw();
}

static struct spinlock tx_lock;
static int tx_busy;
static int tx_chan;


extern volatile int panicking;
extern volatile int panicked;

void
uartinit(void)
{
        initlock(&tx_lock, "pmax_cons");


        cons_reg_write(CONS_IRQ_EN, 0x00U);
        cons_reg_write(CONS_CTRL, CONS_CTRL_RST);
        cons_reg_write(CONS_LINE_CFG, CONS_CFG_8N1);
        cons_reg_write(CONS_IRQ_EN, (uint8)(CONS_IRQ_RX | CONS_IRQ_TX));
}

void
uartwrite(char buf[], int n)
{
        acquire(&tx_lock);

        int i = 0;
        while (i < n) {
                while (tx_busy != 0) {

                        sleep_prepare(&tx_chan);

                        release(&tx_lock);
                        sleep();
                        acquire(&tx_lock);
                }
                cons_reg_write(CONS_TX_DATA, (uint8)(unsigned char)buf[i]);
                i += 1;
                tx_busy = 1;
        }

        release(&tx_lock);
}

void
uartputc_sync(int c)
{

        if (panicking == 0)

                push_off();

        if (panicked) {
                for (;;)
                        ;
        }

        while ((cons_reg_read(CONS_STATUS) & CONS_ST_TX_RDY) == 0)
                ;
        cons_reg_write(CONS_TX_DATA, (uint8)(unsigned char)c);

        if (panicking == 0)
                pop_off();
}

static int
cons_getc(void)
{
        if ((cons_reg_read(CONS_STATUS) & CONS_ST_RX_RDY) != 0)
                return (int)cons_reg_read(CONS_RX_DATA);
        return -1;
}

void
uartintr(void)
{
        acquire(&tx_lock);
        if ((cons_reg_read(CONS_STATUS) & CONS_ST_TX_RDY) != 0) {
                tx_busy = 0;
                wakeup(&tx_chan);
        }

        release(&tx_lock);

        for (;;) {
                int c = cons_getc();
                if (c < 0)
                        break;
                consoleintr(c);
        }

}
