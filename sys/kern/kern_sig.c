#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/proc.h>
#include <sys/defs.h>
#include <sys/vfs.h>
#include <sys/boothowto.h>
#include <sys/systm.h>
#include <hal.h>

#ifndef KPERM_RW
#define KPERM_RW (PTE_R | PTE_W)
#endif

#ifndef KPERM_RX
#define KPERM_RX (PTE_R | PTE_X)
#endif

#ifndef UPERM_W
#define UPERM_W (PTE_R | PTE_W | PTE_U)
#endif

struct cpu cpus[NCPU];

struct proc proc[NPROC];

struct proc *initproc;

int nextpid = 1;
struct spinlock pid_lock;

extern void forkret(void);
static void freeproc(struct proc *p);

extern char trampoline[]; /* trampoline.S */

/*
- Helps ensure that wakeups of wait()ing parents are not lost. Helps obey
- the memory model when using p->parent. Must be acquired before any
- p->lock.
 */
struct spinlock wait_lock;

static void
init_rlimits(struct rlimit *rlim)
{
        int i;

        for (i = 0; i < RLIM_NLIMITS; i++) {
                rlim[i].rlim_cur = RLIM_INFINITY;
                rlim[i].rlim_max = RLIM_INFINITY;
        }
        rlim[RLIMIT_NOFILE].rlim_cur = NOFILE;
        rlim[RLIMIT_NOFILE].rlim_max = NOFILE;
}

static void
init_signals(struct proc *p)
{
        int i;

        p->sig_pending = 0ULL;
        p->sig_blocked = 0ULL;
        for (i = 0; i < NSIG; i++)
                p->sig_handlers[i] = SIG_DFL;
}

/*
- Allocate a page for each process's kernel stack. Map it high in memory,
- followed by an invalid guard page.
 */
void
proc_mapstacks(pagetable_t kpgtbl)
{
        struct proc *p;

        for (p = proc; p < &proc[NPROC]; p++) {
                char *pa = kalloc();
                if (pa == 0)
                        panic("kalloc");
                uint64 va = KSTACK((int)(p - proc));
                kvmmap(kpgtbl, va, (uint64)(uintptr_t)pa, PGSIZE, KPERM_RW);
        }
}

/* Initialize the proc table. */
void
procinit(void)
{
        struct proc *p;

        initlock(&pid_lock, "nextpid");
        initlock(&wait_lock, "wait_lock");
        for (p = proc; p < &proc[NPROC]; p++) {
                initlock(&p->lock, "proc");
                p->state = UNUSED;
                p->kstack = KSTACK((int)(p - proc));
        }
}

/*
- Must be called with interrupts disabled, to prevent race with process being
- moved to a different CPU.
 */
int
cpuid(void)
{
        int id = r_tp();
        return (id);
}

/* Return this CPU's cpu struct. Interrupts must be disabled. */
struct cpu *
mycpu(void)
{
        int id = cpuid();
        struct cpu *c = &cpus[id];
        return (c);
}

/* Return the current struct proc *, or zero if none. */
struct proc *
myproc(void)
{
        push_off();
        struct cpu *c = mycpu();
        struct proc *p = c->proc;
        pop_off();
        return (p);
}

int
allocpid(void)
{
        int pid;

        acquire(&pid_lock);
        pid = nextpid;
        nextpid = nextpid + 1;
        release(&pid_lock);

        return (pid);
}

/*
- Look in the process table for an UNUSED proc. If found, initialize state
- required to run in the kernel, and return with p->lock held. If there are
- no free procs, or a memory allocation fails, return 0.
 */
static struct proc *
allocproc(void)
{
        struct proc *p;

        for (p = proc; p < &proc[NPROC]; p++) {
                acquire(&p->lock);
                if (p->state == UNUSED) {
                        goto found;
                } else {
                        release(&p->lock);
                }
        }
        return (0);

found:
        p->pid = allocpid();
        p->pgid = p->pid;
        p->state = USED;
        p->uid = 0;
        p->nice = 0;
        p->gid = 0;
        p->umask = 022;

        init_rlimits(p->rlim);
        init_signals(p);

        /* Allocate a trapframe page. */
        if ((p->trapframe = (struct trapframe *)kalloc()) == 0) {
                freeproc(p);
                release(&p->lock);
                return (0);
        }

        /* An empty user page table. */
        p->pagetable = proc_pagetable(p);
        if (p->pagetable == 0) {
                freeproc(p);
                release(&p->lock);
                return (0);
        }

        /*
- Set up new context to start executing at forkret, which returns to
- user space.
         */
        memset(&p->context, 0, sizeof(p->context));
#if defined(__vax__)
        {
                uint32 kstack_top = (uint32)p->kstack + PGSIZE;
                if (kstack_top < VAX_S0_BASE)
                        kstack_top += VAX_S0_BASE;

                uint32 *frame = (uint32 *)(uintptr_t)(kstack_top - 32U);
                uint32 *dummy_fp = (uint32 *)(uintptr_t)(kstack_top - 12U);
                dummy_fp[0] = 0U;
                dummy_fp[1] = 0U;

                frame[0] = 0U;
                frame[1] = (uint32)(uintptr_t)dummy_fp;
                frame[2] = (uint32)(uintptr_t)dummy_fp;
                frame[3] = 0U;
                frame[4] = (uint32)(uintptr_t)forkret;

                p->context.fp = (uint32)(uintptr_t)frame;
                p->context.pc = (uint32)(uintptr_t)forkret;
        }
#else
        p->context.ra = (uint64)(uintptr_t)forkret;
        p->context.sp = p->kstack + PGSIZE;
#endif

        return (p);
}

/*
- Free a proc structure and the data hanging from it, including user pages.
- p->lock must be held.
 */
static void
freeproc(struct proc *p)
{
        if (p->trapframe)
                kfree((void *)p->trapframe);
        p->trapframe = 0;
        if (p->pagetable)
                proc_freepagetable(p->pagetable, p->sz);
        p->pagetable = 0;
        p->sz = 0;
        p->pid = 0;
        p->pgid = 0;
        p->uid = 0;
        p->gid = 0;
        p->nice = 0;
        p->umask = 022;
        p->sig_pending = 0ULL;
        p->sig_blocked = 0ULL;
        for (int i = 0; i < NSIG; i++)
                p->sig_handlers[i] = SIG_DFL;
        p->name[0] = 0;
        p->chan = 0;
        p->killed = 0;
        p->xstate = 0;
        p->state = UNUSED;
}

/*
- Create a user page table for a given process, with no user memory, but
- with trampoline and trapframe pages.
 */
pagetable_t
proc_pagetable(struct proc *p)
{
        pagetable_t pagetable;

        /* An empty page table. */
        pagetable = uvmcreate();
        if (pagetable == 0)
                return (0);

        /*
- Map the trampoline code (for system call return) at the highest
- user virtual address. Only the supervisor uses it, on the way to/from
- user space, so not PTE_U.
         */
        if (mappages(pagetable, TRAMPOLINE, PGSIZE,
            (uint64)(uintptr_t)trampoline, KPERM_RX) < 0) {
                uvmfree(pagetable, 0);
                return (0);
        }

        /*
- Map the trapframe page just below the trampoline page, for
- trampoline.S.
         */
        if (mappages(pagetable, TRAPFRAME, PGSIZE,
            (uint64)(uintptr_t)(p->trapframe), KPERM_RW) < 0) {
                uvmunmap(pagetable, TRAMPOLINE, 1, 0);
                uvmfree(pagetable, 0);
                return (0);
        }

        return (pagetable);
}

/* Free a process's page table, and free the physical memory it refers to. */
void
proc_freepagetable(pagetable_t pagetable, uint64 sz)
{
        uvmunmap(pagetable, TRAMPOLINE, 1, 0);
        uvmunmap(pagetable, TRAPFRAME, 1, 0);
        uvmfree(pagetable, sz);
}

/* Set up first user process. */
void
userinit(void)
{
        struct proc *p;

        p = allocproc();
        initproc = p;

        p->uid = 0;
        p->gid = 0;
        p->cwd = 0;

        p->state = RUNNABLE;

        release(&p->lock);
}

/* Grow or shrink user memory by n bytes. Return 0 on success, -1 on failure. */
int
growproc(int n)
{
        uint64 sz;
        struct proc *p = myproc();

        sz = p->sz;
        if (n > 0) {
                if (sz + (uint64)n > TRAPFRAME) {
                        return (-1);
                }
                if ((sz = uvmalloc(p->pagetable, sz, sz + (uint64)n,
                    UPERM_W)) == 0) {
                        return (-1);
                }
        } else if (n < 0) {
                sz = uvmdealloc(p->pagetable, sz, (uint64)((int64)sz + n));
        }
        p->sz = sz;
        return (0);
}

/*
- Create a new process, copying the parent. Sets up child kernel stack to
- return as if from fork() system call.
 */
int
kfork(void)
{
        int i, pid;
        struct proc *np;
        struct proc *p = myproc();

        /* Allocate process. */
        if ((np = allocproc()) == 0) {
                return (-1);
        }

        /* Copy user memory from parent to child. */
        if (uvmcopy(p->pagetable, np->pagetable, p->sz) < 0) {
                freeproc(np);
                release(&np->lock);
                return (-1);
        }
        np->sz = p->sz;

        acquire(&p->lock);
        np->pgid = p->pgid;
        np->uid = p->uid;
        np->gid = p->gid;
        np->nice = p->nice;
        np->umask = p->umask;
        np->sig_blocked = p->sig_blocked;
        for (i = 0; i < NSIG; i++)
                np->sig_handlers[i] = p->sig_handlers[i];
        memmove(np->rlim, p->rlim, sizeof(np->rlim));
        release(&p->lock);

        /* Copy saved user registers. */
        *(np->trapframe) = *(p->trapframe);

        /* Cause fork to return 0 in the child. */
        np->trapframe->a0 = 0;

        /* Increment reference counts on open file descriptors. */
        for (i = 0; i < NOFILE; i++)
                if (p->ofile[i])
                        np->ofile[i] = filedup(p->ofile[i]);
        if (p->cwd) {
                vref((struct vnode *)p->cwd);
                np->cwd = p->cwd;
        }

        safestrcpy(np->name, p->name, sizeof(p->name));

        pid = np->pid;

        release(&np->lock);

        acquire(&wait_lock);
        np->parent = p;
        release(&wait_lock);

        acquire(&np->lock);
        np->state = RUNNABLE;
        release(&np->lock);

        return (pid);
}

/* Pass p's abandoned children to init. Caller must hold wait_lock. */
void
reparent(struct proc *p)
{
        struct proc *pp;

        for (pp = proc; pp < &proc[NPROC]; pp++) {
                if (pp->parent == p) {
                        pp->parent = initproc;
                        wakeup(initproc);
                }
        }
}

/*
- Exit the current process. Does not return. An exited process remains in
- the zombie state until its parent calls wait().
 */
void
kexit(int status)
{
        struct proc *p = myproc();

        if (p == initproc)
                panic("init exiting");

        /* Close all open files. */
        for (int fd = 0; fd < NOFILE; fd++) {
                if (p->ofile[fd]) {
                        struct file *f = p->ofile[fd];
                        fileclose(f);
                        p->ofile[fd] = 0;
                }
        }

        if (p->cwd) {
                vrele((struct vnode *)p->cwd);
                p->cwd = 0;
        }

        acquire(&wait_lock);

        /* Give any children to init. */
        reparent(p);

        /* Parent might be sleeping in wait(). */
        int ppid = p->parent ? p->parent->pid : 0;
        wakeup(p->parent);

        release(&wait_lock);

        acquire(&p->lock);
        p->xstate = status;
        p->state = ZOMBIE;
        release(&p->lock);

        if (ppid > 0)
                psignal(ppid, SIGCHLD);

        acquire(&p->lock);
        /* Jump into the scheduler with p->lock held, never to return. */
        sched();
        panic("zombie exit");
}

/*
- Per-CPU process scheduler. Each CPU calls scheduler() after setting itself
- up. Scheduler never returns. It loops, doing:
-  - choose a process to run.
-  - swtch to start running that process.
-  - eventually that process transfers control via swtch back to the
-    scheduler.
 */
void
scheduler(void)
{
        struct proc *p;
        struct cpu *c = mycpu();

        c->proc = 0;
        for (;;) {
                /*
- The most recent process to run may have had interrupts
- turned off; enable them to avoid a deadlock if all
- processes are waiting. Then turn them back off to avoid a
- possible race between an interrupt and wfi.
                 */
                intr_on();
                intr_off();

                int found = 0;
                for (p = proc; p < &proc[NPROC]; p++) {
                        acquire(&p->lock);
                        if (p->state == RUNNABLE) {
                                printf("sched: cpu=%d switching to pid=%d ra=0x%llx sp=0x%llx\n",
                                    cpuid(), p->pid,
                                    (unsigned long long)p->context.ra,
                                    (unsigned long long)p->context.sp);
                                /*
- Switch to chosen process. It is the
- process's job to release its lock and then
- reacquire it before jumping back to us.
                                 */
                                p->state = RUNNING;
                                c->proc = p;
                                swtch(&c->context, &p->context);

                                /* Don't re-enable interrupts on release. */
                                mycpu()->intena = 0;

                                /*
- Process is done running for now. It should
- have changed its p->state before coming
- back.
                                 */
                                c->proc = 0;
                                found = 1;
                        }
                        release(&p->lock);
                }
                if (found == 0) {
                        /*
- Nothing to run; stop running on this core until an
- interrupt.
                         */
                        hal_wfi();
                }
        }
}

/*
- Switch to scheduler. Must hold only p->lock and have changed proc->state.
- Saves and restores intena because intena is a property of this kernel
- thread, not this CPU. It should be proc->intena and proc->noff, but that
- would break in the few places where a lock is held but there's no process.
 */
void
sched(void)
{
        int intena;
        struct proc *p = myproc();

        if (!holding(&p->lock))
                panic("sched p->lock");
        if (mycpu()->noff != 1)
                panic("sched locks");
        if (p->state == RUNNING)
                panic("sched RUNNING");
        if (intr_get())
                panic("sched interruptible");

        intena = mycpu()->intena;
        swtch(&p->context, &mycpu()->context);
        mycpu()->intena = intena;
}

/* Give up the CPU for one scheduling round. */
void
yield(void)
{
        struct proc *p = myproc();
        acquire(&p->lock);
        p->state = RUNNABLE;
        sched();
        release(&p->lock);
}

/* A fork child's very first scheduling by scheduler() will swtch to forkret. */
void
forkret(void)
{
        extern char userret[];
        static int first = 1;
        struct proc *p = myproc();

        /* Still holding p->lock from scheduler. */
        release(&p->lock);

        printf("forkret: enter pid=%d on cpu=%d\n", p->pid, cpuid());

        if (first) {
                first = 0;

                /*
- File system initialization must be run in the context of a
- regular process (e.g., because it calls sleep), and thus
- cannot be run from main().
                 */
                printf("forkret: fsinit\n");
                fsinit(ROOTDEV);
                printf("forkret: vfs_init + mount_root\n");
                vfs_init();
                if (vfs_mount_root(ROOTDEV, &ffs_vfsops) < 0)
                        panic("vfs_mount_root");
                if (!p->cwd) {
                        struct vnode *rvp = 0;
                        if (vfs_lookup_path("/", 0, 0, &rvp) < 0 || !rvp)
                                panic("vfs_lookup_path /");
                        p->cwd = (struct inode *)rvp;
                }

                /*
- We can invoke kexec() now that file system is initialized.
- Put the return value (argc) of kexec into a0.
                 */
                const char *override_prog = boothowto_init_prog();
                const char *init_prog = "/bin/init";
                char *init_argv[4];
                int argc = 0;

                if (override_prog && override_prog[0] != '\0')
                        init_prog = override_prog;

                init_argv[argc++] = (char *)init_prog;
                if (boothowto & RB_SINGLE)
                        init_argv[argc++] = "-s";
                if (boothowto & RB_ASKNAME)
                        init_argv[argc++] = "-a";
                init_argv[argc] = 0;

                if (boothowto & RB_VERBOSE)
                        printf("init: exec %s\n", init_prog);

                printf("forkret: kexec %s\n", init_prog);
                p->trapframe->a0 = kexec((char *)init_prog, init_argv);
                if (p->trapframe->a0 == -1 &&
                    init_prog != (const char *)"/bin/init") {
                        if (boothowto & RB_VERBOSE)
                                printf("init: fallback to /bin/init\n");
                        p->trapframe->a0 = kexec("/bin/init",
                            (char *[]){"/bin/init", 0});
                }
                if (p->trapframe->a0 == -1) {
                        panic("exec");
                }
        }

        printf("forkret: returning to user space\n");

        /* Return to user space, mimicking usertrap()'s return. */
#if defined(__riscv)
        prepare_return();
        uint64 satp = MAKE_SATP(p->pagetable);
        uint64 trampoline_userret = TRAMPOLINE + (userret - trampoline);
        ((void (*)(uint64))trampoline_userret)(satp);
#elif defined(__vax__)
        {
                uint32 epc = (uint32)p->trapframe->epc;
                uint32 usp = (uint32)p->trapframe->sp;
                uint32 upsl = 0x03c00000U;

                if (p->pagetable != 0) {
                        hal_vm_switch_proc((pte_t *)(uintptr_t)p->pagetable, 0,
                            (pte_t *)(uintptr_t)p->pagetable, 0);
                }

                asm volatile(
                        "movl %[sp], %%sp\n\t"
                        "pushl %[psl]\n\t"
                        "pushl %[pc]\n\t"
                        "rei\n\t"
                        :
                        : [sp] "r" (usp), [pc] "r" (epc), [psl] "r" (upsl)
                        : "memory"
                );
        }
#endif
}

/* Register current process as waiting for wakeups on chan. */
void
sleep_prepare(void *chan)
{
        struct proc *p = myproc();

        acquire(&p->lock);
        if (chan == 0)
                panic("sleep_prepare: zero chan");
        p->chan = chan;
        release(&p->lock);
}

/*
- Put the thread to sleep. Assumes sleep_prepare() was called before. If the
- channel registered by sleep_prepare() has been woken up in the meantime, do
- not go to sleep, and instead return immediately.
 */
void
sleep(void)
{
        struct proc *p = myproc();

        acquire(&p->lock);
        if (p->chan != 0) {
                p->state = SLEEPING;
                sched();
        }
        release(&p->lock);
}

/* Wake up all processes sleeping on channel chan. */
void
wakeup(void *chan)
{
        struct proc *p;

        for (p = proc; p < &proc[NPROC]; p++) {
                acquire(&p->lock);
                if (p->chan == chan) {
                        /*
- If the process is waiting for wakeups on this
- channel, signal that the wakeup happened by clearing
- p->chan.
                         */
                        p->chan = 0;

                        /*
- If this waiting process has gotten so far as to
- actually go to sleep, also set it back to RUNNING.
                         */
                        if (p->state == SLEEPING) {
                                p->state = RUNNABLE;
                        }
                }
                release(&p->lock);
        }
}

/* Send signal signo to process pid. */
int
psignal(int pid, int signo)
{
        struct proc *p;

        if (signo <= 0 || signo >= NSIG)
                return (-1);

        for (p = proc; p < &proc[NPROC]; p++) {
                acquire(&p->lock);
                if (p->state != UNUSED && p->pid == pid) {
                        if (signo == SIGKILL) {
                                p->killed = 1;
                                if (p->state == SLEEPING) {
                                        p->chan = 0;
                                        p->state = RUNNABLE;
                                }
                        } else if (p->sig_handlers[signo] != SIG_IGN) {
                                p->sig_pending |= (1ULL << (signo - 1));
                                if (p->state == SLEEPING && signo != SIGCONT) {
                                        p->chan = 0;
                                        p->state = RUNNABLE;
                                }
                        }
                        release(&p->lock);
                        return (0);
                }
                release(&p->lock);
        }
        return (-1);
}

/* Deliver signo to active non-init user processes. */
void
sig_broadcast_user(int signo)
{
        struct proc *p;

        if (signo <= 0 || signo >= NSIG)
                return;

        for (p = proc; p < &proc[NPROC]; p++) {
                acquire(&p->lock);
                if (p->state != UNUSED && p->state != ZOMBIE && p->pid > 1) {
                        int pid = p->pid;
                        release(&p->lock);
                        psignal(pid, signo);
                } else {
                        release(&p->lock);
                }
        }
}

/* Print classic BSD ^T status line across active processes. */
void
siginfo_status(void)
{
        struct proc *p;
        int runnable = 0, total = 0;
        struct proc *sample = 0;

        for (p = proc; p < &proc[NPROC]; p++) {
                if (p->state == UNUSED)
                        continue;
                total++;
                if (p->state == RUNNABLE || p->state == RUNNING)
                        runnable++;
                if (p->state == RUNNING || (!sample && p->pid > 1))
                        sample = p;
        }

        if (sample) {
                printf("\nload: %d/%d  cmd: %s [%d]\n",
                    runnable, total, sample->name[0] ? sample->name : "?",
                    sample->pid);
        } else {
                printf("\nload: %d/%d  cmd: (idle)\n", runnable, total);
        }
}

/*
- Kill the process with the given pid. The victim won't exit until it tries
- to return to user space (see usertrap() in trap.c).
 */
int
kkill(int pid)
{
        struct proc *p;

        if (pid == 0)
                return (-1);

        for (p = proc; p < &proc[NPROC]; p++) {
                acquire(&p->lock);
                if (p->pid == pid) {
                        p->killed = 1;
                        if (p->state == SLEEPING) {
                                /* Wake process from sleep(). */
                                p->chan = 0;
                                p->state = RUNNABLE;
                        }
                        release(&p->lock);
                        return (0);
                }
                release(&p->lock);
        }
        return (-1);
}

void
setkilled(struct proc *p)
{
        acquire(&p->lock);
        p->killed = 1;
        release(&p->lock);
}

int
killed(struct proc *p)
{
        int k;

        acquire(&p->lock);
        k = p->killed;
        release(&p->lock);
        return (k);
}

/*
- Copy to either a user address, or kernel address, depending on usr_dst.
- Returns 0 on success, -1 on error.
 */
int
either_copyout(int user_dst, uint64 dst, void *src, uint64 len)
{
        struct proc *p = myproc();
        if (user_dst) {
                return (copyout(p->pagetable, p->sz, dst, src, len));
        } else {
                memmove((char *)dst, src, len);
                return (0);
        }
}

/*
- Copy from either a user address, or kernel address, depending on usr_src.
- Returns 0 on success, -1 on error.
 */
int
either_copyin(void *dst, int user_src, uint64 src, uint64 len)
{
        struct proc *p = myproc();
        if (user_src) {
                return (copyin(p->pagetable, p->sz, dst, src, len));
        } else {
                memmove(dst, (char *)src, len);
                return (0);
        }
}

/*
- Print a process listing to console. For debugging. Runs when user types ^P
- on console. No lock to avoid wedging a stuck machine further.
 */
void
procdump(void)
{
        static const char *states[] = {
                [UNUSED]    = "?",
                [USED]      = "I",
                [SLEEPING]  = "S",
                [RUNNABLE]  = "R",
                [RUNNING]   = "R",
                [ZOMBIE]    = "Z"
        };
        struct proc *p;
        const char *st;
        int ppid;

        printf("\n  PID  PPID  PGID STAT NICE CMD\n");
        for (p = proc; p < &proc[NPROC]; p++) {
                if (p->state == UNUSED)
                        continue;
                if (p->state >= 0 && p->state < NELEM(states) && states[p->state])
                        st = states[p->state];
                else
                        st = "?";
                ppid = p->parent ? p->parent->pid : 0;
                printf("%5d %5d %5d %-4s %4d %s\n",
                    p->pid, ppid, p->pgid, st, p->nice,
                    p->name[0] ? p->name : "(anon)");
        }
}

/*
- Wait for a child process to exit and return its pid. Return -1 if this
- process has no children.
 */
int
kwait(uint64 addr)
{
        struct proc *pp;
        int havekids, pid;
        struct proc *p = myproc();

        acquire(&wait_lock);

        for (;;) {
                /* Scan through table looking for exited children. */
                havekids = 0;
                for (pp = proc; pp < &proc[NPROC]; pp++) {
                        if (pp->parent == p) {
                                /*
- Make sure the child isn't still in exit()
- or swtch().
                                 */
                                acquire(&pp->lock);

                                havekids = 1;
                                if (pp->state == ZOMBIE) {
                                        /* Found one. */
                                        pid = pp->pid;
                                        if (addr != 0 &&
                                            copyout(p->pagetable, p->sz, addr,
                                            (char *)&pp->xstate,
                                            sizeof(pp->xstate)) < 0) {
                                                release(&pp->lock);
                                                release(&wait_lock);
                                                return (-1);
                                        }
                                        pp->parent = 0;
                                        freeproc(pp);
                                        release(&pp->lock);
                                        release(&wait_lock);
                                        return (pid);
                                }
                                release(&pp->lock);
                        }
                }

                /* No point waiting if we don't have any children. */
                if (!havekids || killed(p)) {
                        release(&wait_lock);
                        return (-1);
                }

                /* Wait for a child to exit. */
                sleep_prepare(p); /* DOC: wait-sleep */
                release(&wait_lock);
                sleep();
                acquire(&wait_lock);
        }
}

int
kwait4(int pid, uint64 status_addr, int options, uint64 rusage_addr)
{
        int havekids, match;
        struct proc *p;
        struct proc *curproc = myproc();

        if (options & ~(WNOHANG | WUNTRACED | WCONTINUED))
                return (-1);

        acquire(&wait_lock);

        for (;;) {
                havekids = 0;
                for (p = proc; p < &proc[NPROC]; p++) {
                        acquire(&p->lock);
                        if (p->parent != curproc) {
                                release(&p->lock);
                                continue;
                        }

                        if (pid > 0)
                                match = (p->pid == pid);
                        else if (pid == 0 || pid < -1)
                                match = (p->pid > 0);
                        else
                                match = 1;

                        if (!match) {
                                release(&p->lock);
                                continue;
                        }

                        if (p->state != UNUSED)
                                havekids = 1;

                        if (p->state == ZOMBIE) {
                                int found_pid = p->pid;
                                int wstatus = (p->xstate & 0xff) << 8;
                                struct rusage ru;

                                if (status_addr != 0 &&
                                    copyout(curproc->pagetable, curproc->sz,
                                    status_addr, (char *)&wstatus,
                                    sizeof(wstatus)) < 0) {
                                        release(&p->lock);
                                        release(&wait_lock);
                                        return (-1);
                                }

                                if (rusage_addr != 0) {
                                        memset(&ru, 0, sizeof(ru));
                                        if (copyout(curproc->pagetable,
                                            curproc->sz, rusage_addr,
                                            (char *)&ru, sizeof(ru)) < 0) {
                                                release(&p->lock);
                                                release(&wait_lock);
                                                return (-1);
                                        }
                                }

                                p->parent = 0;
                                freeproc(p);
                                release(&p->lock);
                                release(&wait_lock);
                                return (found_pid);
                        }
                        release(&p->lock);
                }

                if (!havekids || killed(curproc)) {
                        release(&wait_lock);
                        return (-1);
                }

                if (options & WNOHANG) {
                        release(&wait_lock);
                        return (0);
                }

                sleep_prepare(curproc);
                release(&wait_lock);
                sleep();
                acquire(&wait_lock);
        }
}
