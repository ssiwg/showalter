#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/spinlock.h>
#include <sys/proc.h>
#include <sys/defs.h>
#include <sys/systm.h>

#define SCAUSE_INTR_BIT                 0x8000000000000000ULL
#define SCAUSE_INST_MISALIGNED          0ULL
#define SCAUSE_INST_ACCESS_FAULT        1ULL
#define SCAUSE_ILLEGAL_INSTRUCTION      2ULL
#define SCAUSE_BREAKPOINT               3ULL
#define SCAUSE_LOAD_MISALIGNED          4ULL
#define SCAUSE_LOAD_ACCESS_FAULT        5ULL
#define SCAUSE_STORE_MISALIGNED         6ULL
#define SCAUSE_STORE_ACCESS_FAULT       7ULL
#define SCAUSE_ECALL_FROM_U             8ULL
#define SCAUSE_LOAD_PAGE_FAULT          13ULL
#define SCAUSE_STORE_PAGE_FAULT         15ULL
#define SCAUSE_SUPERVISOR_SOFT_INTR     0x8000000000000001ULL
#define SCAUSE_SUPERVISOR_TIMER_INTR    0x8000000000000005ULL
#define SCAUSE_SUPERVISOR_EXT_INTR      0x8000000000000009ULL

extern char trampoline[], uservec[];
extern void kernelvec(void);
extern void clockintr(void);
extern void uartintr(void);
extern void virtio_disk_intr(void);
extern int plic_claim(void);
extern void plic_complete(int);
extern void usertrap(void);

static const char *
argv0_name(struct proc *p)
{
        if (p != NULL && p->name[0] != '\0')
                return (p->name);
        return ("kernel");
}

static const char *
scause_desc(uint64 scause)
{
        switch (scause) {
        case SCAUSE_INST_MISALIGNED:
                return ("instruction address misaligned");
        case SCAUSE_INST_ACCESS_FAULT:
                return ("instruction access fault");
        case SCAUSE_ILLEGAL_INSTRUCTION:
                return ("illegal instruction");
        case SCAUSE_BREAKPOINT:
                return ("breakpoint");
        case SCAUSE_LOAD_MISALIGNED:
                return ("load address misaligned");
        case SCAUSE_LOAD_ACCESS_FAULT:
                return ("load access fault");
        case SCAUSE_STORE_MISALIGNED:
                return ("store address misaligned");
        case SCAUSE_STORE_ACCESS_FAULT:
                return ("store access fault");
        case SCAUSE_ECALL_FROM_U:
                return ("environment call from U-mode");
        case SCAUSE_LOAD_PAGE_FAULT:
                return ("load page fault");
        case SCAUSE_STORE_PAGE_FAULT:
                return ("store page fault");
        case SCAUSE_SUPERVISOR_SOFT_INTR:
                return ("supervisor software interrupt");
        case SCAUSE_SUPERVISOR_TIMER_INTR:
                return ("supervisor timer interrupt");
        case SCAUSE_SUPERVISOR_EXT_INTR:
                return ("supervisor external interrupt");
        default:
                return ((scause & SCAUSE_INTR_BIT) ?
                    "supervisor interrupt" : "supervisor trap");
        }
}

static void
log_bsd_trap(const char *where, struct proc *p, uint64 scause, uint64 sepc,
    uint64 stval)
{
        const char *cmd = argv0_name(p);
        int pid = (p != NULL) ? p->pid : -1;

        if (scause == SCAUSE_ILLEGAL_INSTRUCTION) {
                printf("%s: Illegal instruction\n", cmd);
                printf("%s: pid=%d (%s) scause=0x%lx sepc=0x%lx stval=0x%lx\n",
                    where, pid, scause_desc(scause), scause, sepc, stval);
                return;
        }

        printf("%s: %s (pid=%d comm=%s)\n",
            where, scause_desc(scause), pid, cmd);
        printf("    scause=0x%lx sepc=0x%lx stval=0x%lx\n",
            scause, sepc, stval);
}

void
arch_trapinitcpu(void)
{
        w_stvec((uint64)kernelvec);
}

uint64
arch_usertrap(void)
{
        int which_dev = 0;

        if ((r_sstatus() & SSTATUS_SPP) != 0)
                panic("usertrap: not from user mode");

        w_stvec((uint64)kernelvec);

        struct proc *p = myproc();
        p->trapframe->epc = r_sepc();

        if (r_scause() == SCAUSE_ECALL_FROM_U) {
                if (killed(p))
                        kexit(-1);
                p->trapframe->epc += 4;
                intr_on();
                syscall();
        } else if ((which_dev = devintr()) != 0) {
                /* ok */
        } else if ((r_scause() == SCAUSE_STORE_PAGE_FAULT ||
            r_scause() == SCAUSE_LOAD_PAGE_FAULT) &&
            vmfault(p->pagetable, p->sz, r_stval(),
            (r_scause() == SCAUSE_LOAD_PAGE_FAULT) ? 1 : 0) != 0) {
                /* Page fault on lazily-allocated page */
        } else {
                uint64 scause = r_scause();
                log_bsd_trap("usertrap", p, scause, r_sepc(), r_stval());
                setkilled(p);
        }

        if (killed(p))
                kexit(-1);

        if (which_dev == 2)
                yield();

        return (MAKE_SATP(p->pagetable));
}

void
arch_prepare_return(void)
{
        struct proc *p = myproc();

        intr_off();
        uint64 trampoline_uservec = TRAMPOLINE + (uservec - trampoline);
        w_stvec(trampoline_uservec);

        p->trapframe->kernel_satp = r_satp();
        p->trapframe->kernel_sp = p->kstack + PGSIZE;
        p->trapframe->kernel_trap = (uint64)usertrap;
        p->trapframe->kernel_cpuid = r_tp();

        unsigned long x = r_sstatus();
        x &= ~SSTATUS_SPP;
        x |= SSTATUS_SPIE;
        w_sstatus(x);

        w_sepc(p->trapframe->epc);
}

void
arch_kerneltrap(void)
{
        int which_dev = 0;
        uint64 sepc = r_sepc();
        uint64 sstatus = r_sstatus();
        uint64 scause = r_scause();
        uint64 stval = r_stval();

        if ((sstatus & SSTATUS_SPP) == 0)
                panic("kerneltrap: not from supervisor mode");
        if (intr_get() != 0)
                panic("kerneltrap: interrupts enabled");

        if ((which_dev = devintr()) == 0) {
                log_bsd_trap("kerneltrap", myproc(), scause, sepc, stval);
                panic("kerneltrap");
        }

        if (which_dev == 2 && myproc() != 0)
                yield();

        w_sepc(sepc);
        w_sstatus(sstatus);
}

void
arch_clockintr(void)
{
        w_stimecmp(r_time() + 1000000);
}

int
devintr(void)
{
        uint64 scause = r_scause();

        if (scause == SCAUSE_SUPERVISOR_EXT_INTR) {
                int irq = plic_claim();
                if (irq == UART0_IRQ) {
                        uartintr();
                } else if (irq == VIRTIO0_IRQ) {
                        virtio_disk_intr();
                } else if (irq) {
                        printf("unexpected interrupt irq=%d\n", irq);
                }
                if (irq)
                        plic_complete(irq);
                return (1);
        } else if (scause == SCAUSE_SUPERVISOR_TIMER_INTR) {
                clockintr();
                return (2);
        } else {
                return (0);
        }
}
