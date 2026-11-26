#ifndef _SYS_PROC_H_
#define _SYS_PROC_H_

#include <sys/types.h>
#include <sys/param.h>
#include <sys/spinlock.h>

#if defined(__has_include)
#if __has_include(<sys/riscv.h>)
#include <sys/riscv.h>
#elif __has_include(<riscv.h>)
#include <riscv.h>
#endif
#if __has_include(<sys/signal.h>)
#include <sys/signal.h>
#endif
#if __has_include(<sys/resource.h>)
#include <sys/resource.h>
#endif
#endif

#ifndef _PAGETABLE_T_DEFINED
#define _PAGETABLE_T_DEFINED
typedef uint64 *pagetable_t;
#endif

#if defined(__riscv)
#ifndef SATP_SV39
#define SATP_SV39 (8ULL << 60)
#endif
#ifndef MAKE_SATP
#define MAKE_SATP(pagetable) (SATP_SV39 | (((uint64)(pagetable)) >> 12))
#endif
#elif !defined(MAKE_SATP)
#define MAKE_SATP(pagetable) ((uint64)(uintptr_t)(pagetable))
#endif

#ifndef NSIG
#define NSIG 32
#endif

#ifndef SIG_DFL
typedef void (*sig_t)(int);
#define SIG_DFL ((sig_t)0)
#define SIG_IGN ((sig_t)1)
#endif

#ifndef SIGKILL
#define SIGKILL 9
#endif

#ifndef SIGCONT
#define SIGCONT 19
#endif

#if defined(__vax__)
struct context {
	uint32 r6;
	uint32 r7;
	uint32 r8;
	uint32 r9;
	uint32 r10;
	uint32 r11;
	uint32 fp;
	uint32 pc;
};
#else
struct context {
	uint64 ra;
	uint64 sp;

	// callee-saved
	uint64 s0;
	uint64 s1;
	uint64 s2;
	uint64 s3;
	uint64 s4;
	uint64 s5;
	uint64 s6;
	uint64 s7;
	uint64 s8;
	uint64 s9;
	uint64 s10;
	uint64 s11;
};
#endif

// Per-CPU state.
struct cpu {
	struct proc *proc;	// The process running on this cpu, or null.
	struct context context;	// swtch() here to enter scheduler().
	int noff;		// Depth of push_off() nesting.
	int intena;		// Were interrupts enabled before push_off()?
};

extern struct cpu cpus[NCPU];

// per-process data for the trap handling code in trampoline.S.
struct trapframe {
	/*   0 */ uint64 kernel_satp;
	// kernel page table
	/*   8 */ uint64 kernel_sp;
	// top of process's kernel stack
	/*  16 */ uint64 kernel_trap;
	// usertrap()
	/*  24 */ uint64 epc;
	// saved user program counter
	/*  32 */ uint64 kernel_cpuid;
	// saved kernel tp
	/*  40 */ uint64 ra;
	/*  48 */ uint64 sp;
	/*  56 */ uint64 gp;
	/*  64 */ uint64 tp;
	/*  72 */ uint64 t0;
	/*  80 */ uint64 t1;
	/*  88 */ uint64 t2;
	/*  96 */ uint64 s0;
	/* 104 */ uint64 s1;
	/* 112 */ uint64 a0;
	/* 120 */ uint64 a1;
	/* 128 */ uint64 a2;
	/* 136 */ uint64 a3;
	/* 144 */ uint64 a4;
	/* 152 */ uint64 a5;
	/* 160 */ uint64 a6;
	/* 168 */ uint64 a7;
	/* 176 */ uint64 s2;
	/* 184 */ uint64 s3;
	/* 192 */ uint64 s4;
	/* 200 */ uint64 s5;
	/* 208 */ uint64 s6;
	/* 216 */ uint64 s7;
	/* 224 */ uint64 s8;
	/* 232 */ uint64 s9;
	/* 240 */ uint64 s10;
	/* 248 */ uint64 s11;
	/* 256 */ uint64 t3;
	/* 264 */ uint64 t4;
	/* 272 */ uint64 t5;
	/* 280 */ uint64 t6;
};

enum procstate { UNUSED, USED, SLEEPING, RUNNABLE, RUNNING, ZOMBIE };

// Per-process state
struct proc {
	struct spinlock lock;

	// p->lock must be held when using these:
	enum procstate state;	// Process state
	void *chan;		// If non-zero, sleeping on chan
	int killed;		// If non-zero, have been killed
	int xstate;		// Exit status to be returned to parent's wait
	int pid;		// Process ID
	int pgid;		// Process group ID
	uint uid;		// User ID
	uint gid;		// Group ID
	uint64 sig_pending;	// Pending signals bitmask
	uint64 sig_blocked;	// Blocked signals bitmask
	int nice;		// Scheduling priority nice value
	uint umask;		// File creation mode mask
	sig_t sig_handlers[NSIG];
	struct rlimit rlim[RLIM_NLIMITS];

	// wait_lock must be held when using this:
	struct proc *parent;	// Parent process

	// these are private to the process, so p->lock need not be held.
	uint64 kstack;		// Virtual address of kernel stack
	uint64 sz;		// Size of process memory (bytes)
	pagetable_t pagetable;	// User page table
	struct trapframe *trapframe;	// data page for trampoline.S
	struct context context;	// swtch() here to run process
	struct file *ofile[NOFILE];	// Open files
	struct inode *cwd;	// Current directory
	char name[16];		// Process name (debugging)
};

#endif				/* _SYS_PROC_H_ */
