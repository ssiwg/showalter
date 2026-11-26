#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/spinlock.h>
#include <sys/proc.h>
#include <sys/defs.h>
#include <sys/systm.h>
#include <hal.h>

struct spinlock tickslock;
uint ticks;

extern char trampoline[], uservec[], sigreturn_trampoline[];

/* in kernelvec.S, calls kerneltrap(). */
void kernelvec(void);

extern int devintr(void);
extern uint64 arch_usertrap(void);
extern void arch_prepare_return(void);
extern void arch_kerneltrap(void);
extern void arch_clockintr(void);
extern void arch_trapinitcpu(void);

void
trapinit(void)
{
        initlock(&tickslock, "time");
}

/* Set up to take exceptions and traps while in the kernel. */
void
trapinitcpu(void)
{
        arch_trapinitcpu();
}

/*
- Handle an interrupt, exception, or system call from user space.
- Called from, and returns to, architecture trap return code.
 */
uint64
usertrap(void)
{
        struct proc *p = myproc();
        uint64 ret = arch_usertrap();

        if (p == 0 || p->trapframe == 0)
                return (ret);

        if (killed(p))
                kexit(-1);

        /* Deliver an unblocked user signal handler if pending. */
        acquire(&p->lock);
        uint64 deliverable = p->sig_pending & ~p->sig_blocked;
        int signo = 0;
        sig_t handler = SIG_DFL;

        for (int s = 1; s < NSIG; s++) {
                if (deliverable & (1ULL << (s - 1))) {
                        sig_t h = p->sig_handlers[s];
                        if (h != SIG_DFL && h != SIG_IGN) {
                                p->sig_pending &= ~(1ULL << (s - 1));
                                signo = s;
                                handler = h;
                        }
                        break;
                }
        }
        release(&p->lock);

        if (signo > 0) {
                uint64 sp = p->trapframe->sp - 24;
                uint64 saved[3];

                saved[0] = p->trapframe->epc;
                saved[1] = p->trapframe->a0;
                saved[2] = p->trapframe->ra;
                if (copyout(p->pagetable, p->sz, sp, (char *)saved,
                    sizeof(saved)) == 0) {
                        p->trapframe->sp = sp;
                        p->trapframe->a0 = (uint64)signo;
                        p->trapframe->ra = TRAMPOLINE +
                            (sigreturn_trampoline - trampoline);
                        p->trapframe->epc = (uint64)(uintptr_t)handler;
                }
        }

        prepare_return();
        return (ret);
}

/*
- Set up trapframe and control registers for a return to user space.
 */
void
prepare_return(void)
{
        arch_prepare_return();
}

/*
- Interrupts and exceptions from kernel code go here via kernelvec,
- on whatever the current kernel stack is.
 */
void
kerneltrap(void)
{
        arch_kerneltrap();
}

void
clockintr(void)
{
        if (cpuid() == 0) {
                acquire(&tickslock);
                ticks++;
                wakeup(&ticks);
                release(&tickslock);
        }

        arch_clockintr();
}
