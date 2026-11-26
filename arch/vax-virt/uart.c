/*
 * SIMH VAX console driver backed by VAX console IPRs (RXCS/RXDB/TXCS/TXDB).
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/proc.h>
#include <sys/defs.h>
#include <hal.h>

static struct spinlock tx_lock;
static int tx_busy;
static int tx_chan;

extern volatile int panicking;
extern volatile int panicked;

void
uartinit(void)
{
        hal_uart_init_hw();
        initlock(&tx_lock, "uart");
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
                hal_uart_write_thr((uint8)buf[i]);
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

        while ((hal_uart_read_lsr() & TXCS_RDY) == 0u)
                ;
        hal_uart_write_thr((uint8)c);

        if (panicking == 0)
                pop_off();
}

static int
uartgetc(void)
{
        return hal_uart_read_rbr();
}

void
uartintr(void)
{
        (void)hal_uart_read_isr();

        acquire(&tx_lock);
        if ((hal_uart_read_lsr() & TXCS_RDY) != 0u) {
                tx_busy = 0;
                wakeup(&tx_chan);
        }
        release(&tx_lock);

        while (1) {
                int c = uartgetc();
                if (c == -1)
                        break;
                consoleintr(c);
        }
}
