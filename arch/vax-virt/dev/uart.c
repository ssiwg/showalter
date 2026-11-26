#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/proc.h>
#include <sys/defs.h>
#include <sys/systm.h>
#include <hal.h>

static struct spinlock tx_lock;

extern volatile int panicking;
extern volatile int panicked;
extern void consoleintr(int);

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
        for (int i = 0; i < n; i++) {
                hal_uart_putc(buf[i]);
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

        hal_uart_putc((char)c);

        if (panicking == 0)
                pop_off();
}

static int
uartgetc(void)
{
        return hal_uart_getc();
}

void
uartintr(void)
{
        for (;;) {
                int c = uartgetc();
                if (c < 0)
                        break;
                consoleintr(c);
        }
}
