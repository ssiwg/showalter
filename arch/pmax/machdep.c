#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <dep_machdep.h>
#include <hal.h>
#include <pmax.h>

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
static void start_secondary_cpus(uint64);
static void timerinit(void);

static void
start_secondary_cpus(uint64 boot_cpu_id)
{
        unsigned long cpu;


        elog(0x0151U);
        ap_release = 1ULL;
        hal_fence_rw();

        for (cpu = 0UL; cpu < (unsigned long)PMAX_MAX_CPUS; cpu++) {
                if (cpu == boot_cpu_id)
                        continue;
                elog(0x0153U);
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
ap_start(uint64 cpuid)
{

        w_tp(cpuid);
        sfence_vma();
        hal_fence_rw();

        main();
}

void
start(uint64 cpuid, uint64 arg1)
{
        elog(0x0100U);

        arch_boot_init(cpuid, arg1);
        elog(0x0110U);

        hal_scb_init(kernelvec, timervec, console_rx_vec, console_tx_vec);
        elog(0x0115U);

        hal_vm_init(PHYSTOP, KERNBASE);
        elog(0x0120U);

        hal_uart_init_hw();
        elog(0x0135U);

        timerinit();
        elog(0x0150U);

        start_secondary_cpus(cpuid);
        elog(0x0158U);


        main();
        elog(0x0160U);
}
