#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <hal.h>
#include <stdint.h>

extern void main(void);
extern void kernelvec(void);
extern void timervec(void);
extern void console_rx_vec(void);
extern void console_tx_vec(void);

static void
timerinit(void)
{
        elog(0x0140);
        hal_timer_init(HAL_TICK_USEC);
        elog(0x0141);
}

void
start(uint64 hartid, uint64 dtb)
{
        elog(0x0100);

        arch_boot_init(hartid, dtb);
        elog(0x0110);

        hal_scb_init(kernelvec, timervec, console_rx_vec, console_tx_vec);
        elog(0x0115);

        hal_vm_init(PHYSTOP, VAX_S0_BASE);
        elog(0x0120);

        hal_uart_init_hw();
        elog(0x0135);

        timerinit();
        elog(0x0150);

        main();
        elog(0x0160);
}
