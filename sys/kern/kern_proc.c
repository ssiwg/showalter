#include <sys/types.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/spinlock.h>
#include <sys/proc.h>
#include <sys/vm.h>
#include <sys/utsname.h>
#include <sys/ver.h>
#include <string.h>

extern uint ticks;
extern struct spinlock tickslock;
extern struct proc proc[NPROC];
extern struct spinlock wait_lock;

extern const char ostype[];
extern const char osrelease[];
extern const char version[];
extern const char kernel_ident[];

#define KPS_COMM_LEN	32
#define KPS_TTY_LEN	16

struct kps_entry {
	int	pid;
	int	ppid;
	int	uid;
	int	state;
	uint64	vsz_kb;
	uint64	rss_kb;
	uint64	ticks;
	char	tty[KPS_TTY_LEN];
	char	comm[KPS_COMM_LEN];
};

uint64
sys_exit(void)
{
	int n;

	argint(0, &n);
	kexit(n);
	return (0);
}

uint64
sys_getpid(void)
{

	return (myproc()->pid);
}

uint64
sys_getuid(void)
{
	struct proc *p = myproc();
	uint uid;

	acquire(&p->lock);
	uid = p->uid;
	release(&p->lock);
	return (uid);
}

uint64
sys_getgid(void)
{
	struct proc *p = myproc();
	uint gid;

	acquire(&p->lock);
	gid = p->gid;
	release(&p->lock);
	return (gid);
}

uint64
sys_setuid(void)
{
	int uid;
	struct proc *p = myproc();

	argint(0, &uid);
	if (uid < 0)
		return (-1);

	acquire(&p->lock);
	if (p->uid != 0 && (uint)uid != p->uid) {
		release(&p->lock);
		return (-1);
	}
	p->uid = (uint)uid;
	release(&p->lock);
	return (0);
}

uint64
sys_setgid(void)
{
	int gid;
	struct proc *p = myproc();

	argint(0, &gid);
	if (gid < 0)
		return (-1);

	acquire(&p->lock);
	if (p->uid != 0 && (uint)gid != p->gid) {
		release(&p->lock);
		return (-1);
	}
	p->gid = (uint)gid;
	release(&p->lock);
	return (0);
}

uint64
sys_fork(void)
{

	return (kfork());
}

uint64
sys_wait(void)
{
	uint64 p;

	argaddr(0, &p);
	return (kwait(p));
}

uint64
sys_sbrk(void)
{
	uint64 addr;
	int t;
	int n;

	argint(0, &n);
	argint(1, &t);
	addr = myproc()->sz;

	if (t == SBRK_EAGER || n < 0) {
		if (growproc(n) < 0)
			return (-1);
	} else {
		/*
		 * Lazily allocate memory for this process: increase its va
		 * but don't allocate physical memory until it is actually
		 * used.
		 */
		if (addr + (uint64)n < addr)
			return (-1);
		if (addr + (uint64)n > TRAPFRAME)
			return (-1);
		myproc()->sz += (uint64)n;
	}
	return (addr);
}

uint64
sys_sleep(void)
{
	int n;
	uint ticks0;

	argint(0, &n);
	if (n < 0)
		n = 0;
	acquire(&tickslock);
	ticks0 = ticks;
	while (ticks - ticks0 < (uint)n) {
		if (killed(myproc())) {
			release(&tickslock);
			return (-1);
		}
		sleep_prepare(&ticks);
		release(&tickslock);
		sleep();
		acquire(&tickslock);
	}
	release(&tickslock);
	return (0);
}

uint64
sys_kill(void)
{
	int pid;

	argint(0, &pid);
	return (kkill(pid));
}

/* Return how many clock tick interrupts have occurred since start. */
uint64
sys_uptime(void)
{
	uint xticks;

	acquire(&tickslock);
	xticks = ticks;
	release(&tickslock);
	return (xticks);
}

uint64
sys_uname(void)
{
	uint64 addr;
	struct utsname u;
	struct proc *p = myproc();

	argaddr(0, &addr);
	memset(&u, 0, sizeof(u));
	strlcpy(u.sysname, ostype, sizeof(u.sysname));
	strlcpy(u.nodename, kernel_ident, sizeof(u.nodename));
	strlcpy(u.release, osrelease, sizeof(u.release));
	strlcpy(u.version, version, sizeof(u.version));
#ifdef MACHINE
	strlcpy(u.machine, MACHINE, sizeof(u.machine));
#else
	strlcpy(u.machine, "Katz", sizeof(u.machine));
#endif

	if (copyout(p->pagetable, p->sz, addr, (char *)&u, sizeof(u)) < 0)
		return ((uint64)-1);

	return (0);
}

uint64
sys_wait4(void)
{
	int pid;
	uint64 status_addr;
	int options;
	uint64 rusage_addr;

	argint(0, &pid);
	argaddr(1, &status_addr);
	argint(2, &options);
	argaddr(3, &rusage_addr);
	return (kwait4(pid, status_addr, options, rusage_addr));
}

uint64
sys_pause(void)
{
	int n;
	uint ticks0;

	argint(0, &n);
	if (n < 0)
		n = 0;
	acquire(&tickslock);
	ticks0 = ticks;
	while (ticks - ticks0 < (uint)n) {
		if (killed(myproc())) {
			release(&tickslock);
			return (-1);
		}
		sleep_prepare(&ticks);
		release(&tickslock);
		sleep();
		acquire(&tickslock);
	}
	release(&tickslock);
	return (0);
}

uint64
sys_getpgrp(void)
{
	struct proc *p = myproc();
	int pgid;

	acquire(&p->lock);
	pgid = p->pgid ? p->pgid : p->pid;
	release(&p->lock);
	return ((uint64)pgid);
}

uint64
sys_setpgid(void)
{
	int pid, pgid;
	struct proc *cur = myproc();
	struct proc *tp = 0;
	int found = 0;

	argint(0, &pid);
	argint(1, &pgid);

	if (pgid < 0)
		return ((uint64)-1);

	if (pid == 0) {
		tp = cur;
		found = 1;
	} else {
		for (struct proc *pp = proc; pp < &proc[NPROC]; pp++) {
			acquire(&pp->lock);
			if (pp->state != UNUSED && pp->pid == pid) {
				tp = pp;
				found = 1;
				release(&pp->lock);
				break;
			}
			release(&pp->lock);
		}
	}

	if (!found || tp == 0)
		return ((uint64)-1);

	acquire(&tp->lock);
	tp->pgid = (pgid == 0) ? tp->pid : pgid;
	release(&tp->lock);
	return (0);
}

uint64
sys_umask(void)
{
	int mask;
	struct proc *p = myproc();
	uint prev;

	argint(0, &mask);
	acquire(&p->lock);
	prev = p->umask;
	p->umask = (uint)(mask & 0777);
	release(&p->lock);
	return ((uint64)prev);
}

uint64
sys_geteuid(void)
{
	struct proc *p = myproc();
	uint euid;

	acquire(&p->lock);
	euid = p->uid;
	release(&p->lock);
	return ((uint64)euid);
}

uint64
sys_getegid(void)
{
	struct proc *p = myproc();
	uint egid;

	acquire(&p->lock);
	egid = p->gid;
	release(&p->lock);
	return ((uint64)egid);
}

uint64
sys_setpriority(void)
{
	int which, who, prio;
	int matched = 0;
	struct proc *cur = myproc();
	int cur_pgid;

	argint(0, &which);
	argint(1, &who);
	argint(2, &prio);

	if (prio < -20)
		prio = -20;
	if (prio > 19)
		prio = 19;

	acquire(&cur->lock);
	cur_pgid = cur->pgid ? cur->pgid : cur->pid;
	release(&cur->lock);

	for (struct proc *pp = proc; pp < &proc[NPROC]; pp++) {
		acquire(&pp->lock);
		if (pp->state != UNUSED) {
			int match = 0;

			if (which == 0)		/* PRIO_PROCESS */
				match = (who == 0 && pp == cur) || (pp->pid == who);
			else if (which == 1)	/* PRIO_PGRP */
				match = ((who == 0 ? cur_pgid : who) == pp->pgid);
			else if (which == 2)	/* PRIO_USER */
				match = ((int)pp->uid == who);

			if (match) {
				pp->nice = prio;
				matched = 1;
			}
		}
		release(&pp->lock);
	}
	return (matched ? 0 : (uint64)-1);
}

uint64
sys_ps(void)
{
	uint64 ubuf;
	int max;
	struct proc *p;
	struct proc *cur = myproc();
	struct kps_entry entry;
	int count = 0;

	argaddr(0, &ubuf);
	argint(1, &max);

	if (max < 0)
		return ((uint64)-1);
	if (max == 0)
		return (0);
	if (ubuf == 0 || ubuf >= cur->sz ||
	    (uint64)max > (cur->sz - ubuf) / sizeof(entry))
		return ((uint64)-1);

	for (p = proc; p < &proc[NPROC] && count < max; p++) {
		int ppid = 0;

		acquire(&wait_lock);
		acquire(&p->lock);
		if (p->state == UNUSED) {
			release(&p->lock);
			release(&wait_lock);
			continue;
		}

		ppid = (p->parent != 0) ? p->parent->pid : 0;

		memset(&entry, 0, sizeof(entry));
		entry.pid = p->pid;
		entry.ppid = ppid;
		entry.uid = (int)p->uid;
		entry.state = (int)p->state;
		entry.vsz_kb = p->sz / 1024;
		entry.rss_kb = p->sz / 1024;
		entry.ticks = 0;
		safestrcpy(entry.tty, "con", sizeof(entry.tty));
		safestrcpy(entry.comm,
		    (p->name[0] != '\0') ? p->name : "?", sizeof(entry.comm));

		release(&p->lock);
		release(&wait_lock);

		if (copyout(cur->pagetable, cur->sz,
		    ubuf + (uint64)count * sizeof(entry),
		    (char *)&entry, sizeof(entry)) < 0)
			return ((uint64)-1);

		count++;
	}

	return ((uint64)count);
}

uint64
sys_sigaction(void)
{
	int signo;
	uint64 act_addr, oact_addr;
	struct proc *p = myproc();
	struct sigaction act, oact;

	argint(0, &signo);
	argaddr(1, &act_addr);
	argaddr(2, &oact_addr);

	if (signo <= 0 || signo >= NSIG)
		return ((uint64)-1);

	acquire(&p->lock);
	if (oact_addr != 0) {
		memset(&oact, 0, sizeof(oact));
		oact.sa_handler = p->sig_handlers[signo];
		oact.sa_mask = p->sig_blocked;
		oact.sa_flags = 0;
		release(&p->lock);
		if (copyout(p->pagetable, p->sz, oact_addr, (char *)&oact,
		    sizeof(oact)) < 0)
			return ((uint64)-1);
		acquire(&p->lock);
	}

	if (act_addr != 0) {
		release(&p->lock);
		if (copyin(p->pagetable, p->sz, (char *)&act, act_addr,
		    sizeof(act)) < 0)
			return ((uint64)-1);
		acquire(&p->lock);
		if (act.sa_handler == SIG_ERR ||
		    ((signo == SIGKILL || signo == SIGSTOP) &&
		     act.sa_handler != SIG_DFL)) {
			release(&p->lock);
			return ((uint64)-1);
		}
		p->sig_handlers[signo] = act.sa_handler;
		if (signo == SIGKILL)
			p->sig_pending &= ~_SIGBIT(SIGKILL);
	}
	release(&p->lock);
	return (0);
}

uint64
sys_sigprocmask(void)
{
	int how;
	uint64 set_addr, oset_addr;
	struct proc *p = myproc();
	sigset_t set, oset;

	argint(0, &how);
	argaddr(1, &set_addr);
	argaddr(2, &oset_addr);

	acquire(&p->lock);
	oset = p->sig_blocked;
	release(&p->lock);

	if (oset_addr != 0) {
		if (copyout(p->pagetable, p->sz, oset_addr, (char *)&oset,
		    sizeof(oset)) < 0)
			return ((uint64)-1);
	}

	if (set_addr != 0) {
		if (copyin(p->pagetable, p->sz, (char *)&set, set_addr,
		    sizeof(set)) < 0)
			return ((uint64)-1);

		acquire(&p->lock);
		if (how == SIG_BLOCK)
			p->sig_blocked |= set;
		else if (how == SIG_UNBLOCK)
			p->sig_blocked &= ~set;
		else if (how == SIG_SETMASK)
			p->sig_blocked = set;
		else {
			release(&p->lock);
			return ((uint64)-1);
		}
		p->sig_blocked &= ~(_SIGBIT(SIGKILL) | _SIGBIT(SIGSTOP));
		release(&p->lock);
	}

	return (0);
}

uint64
sys_sigsuspend(void)
{
	uint64 mask_addr;
	struct proc *p = myproc();
	sigset_t mask, saved;

	argaddr(0, &mask_addr);
	if (mask_addr != 0 &&
	    copyin(p->pagetable, p->sz, (char *)&mask, mask_addr,
	    sizeof(mask)) < 0)
		return ((uint64)-1);

	acquire(&p->lock);
	saved = p->sig_blocked;
	if (mask_addr != 0)
		p->sig_blocked = mask & ~(_SIGBIT(SIGKILL) | _SIGBIT(SIGSTOP));

	while (!p->killed && ((p->sig_pending & ~p->sig_blocked) == 0)) {
		p->chan = p;
		release(&p->lock);
		sleep();
		acquire(&p->lock);
	}

	p->sig_blocked = saved;
	release(&p->lock);
	return ((uint64)-1);
}

uint64
sys_sigreturn(void)
{
	struct proc *p = myproc();
	uint64 sp = p->trapframe->sp;
	uint64 saved[3];

	if (copyin(p->pagetable, p->sz, (char *)saved, sp, sizeof(saved)) < 0)
		return ((uint64)-1);

	p->trapframe->epc = saved[0];
	p->trapframe->a0 = saved[1];
	p->trapframe->ra = saved[2];
	p->trapframe->sp = sp + sizeof(saved);
	return (saved[1]);
}
