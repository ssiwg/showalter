#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/spinlock.h>
#include <sys/proc.h>
#include <sys/defs.h>
#include <sys/systm.h>
#include <hal.h>

extern void clockintr(void);
extern void uartintr(void);

void
arch_trapinitcpu(void)
{
        /* SCB initialized in start() via hal_scb_init(). */
}

uint64
arch_usertrap(void)
{
        struct proc *p = myproc();

        if (p == 0 || p->trapframe == 0)
                return (0ULL);

        if (killed(p))
                kexit(-1);

        if (p->trapframe->a7 != 0) {
                p->trapframe->epc += 4;
                syscall();
        } else {
                printf("usertrap(): unexpected trap pid=%d epc=0x%llx\n",
                    p->pid, (unsigned long long)p->trapframe->epc);
                setkilled(p);
        }

        if (killed(p))
                kexit(-1);

        return ((uint64)(uintptr_t)p->pagetable);
}

void
arch_prepare_return(void)
{
        struct proc *p = myproc();
        if (p != 0)
                hal_vm_switch_proc(p->pagetable, (uint32)(p->sz / PGSIZE), 0, 0U);
}

void
arch_kerneltrap(void)
{
        int which_dev = devintr();

        if (which_dev == 0)
                panic("kerneltrap");

        if (which_dev == 2 && myproc() != 0)
                yield();
}

void
arch_clockintr(void)
{
        hal_timer_init(HAL_TICK_USEC);
}

int
devintr(void)
{
        return (0);
}

void
trap_handler(void)
{
        if (myproc() != 0 && myproc()->state == RUNNING)
                usertrap();
        else
                kerneltrap();
}

void
timer_handler(void)
{
        clockintr();
}

void
console_rx_handler(void)
{
        uartintr();
}

void
console_tx_handler(void)
{
        uartintr();
}

void
timerintr(void)
{

	clockintr();
}
