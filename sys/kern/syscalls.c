/*
- System call dispatch and user-space argument helpers.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/spinlock.h>
#include <sys/proc.h>
#include <sys/syscall.h>
#include <sys/systm.h>
#include <sys/defs.h>

/*
- Fetch a 64-bit value from user address addr in the current process.
 */
int
fetchaddr(uint64 addr, uint64 *ip)
{
        struct proc *p;

        p = myproc();
        if (addr >= p->sz || addr + sizeof(*ip) > p->sz)
                return (-1);
        if (copyin(p->pagetable, p->sz, (char *)ip, addr, sizeof(*ip)) != 0)
                return (-1);
        return (0);
}

/*
- Fetch a NUL-terminated string from user address addr up to max bytes.
- Returns string length excluding NUL, or -1 on error.
 */
int
fetchstr(uint64 addr, char *buf, int max)
{
        struct proc *p;

        p = myproc();
        if (copyinstr(p->pagetable, p->sz, buf, addr, max) < 0)
                return (-1);
        return (strlen(buf));
}

static uint64
argraw(int n)
{
        struct proc *p;

        p = myproc();
        switch (n) {
        case 0:
                return (p->trapframe->a0);
        case 1:
                return (p->trapframe->a1);
        case 2:
                return (p->trapframe->a2);
        case 3:
                return (p->trapframe->a3);
        case 4:
                return (p->trapframe->a4);
        case 5:
                return (p->trapframe->a5);
        default:
                panic("argraw");
        }
}

/*
- Retrieve the nth 32-bit system call argument.
 */
void
argint(int n, int *ip)
{

        *ip = (int)argraw(n);
}

/*
- Retrieve the nth pointer-sized system call argument.
 */
void
argaddr(int n, uint64 *ip)
{

        *ip = argraw(n);
}

/*
- Retrieve the nth system call argument as a NUL-terminated string.
 */
int
argstr(int n, char *buf, int max)
{
        uint64 addr;

        argaddr(n, &addr);
        return (fetchstr(addr, buf, max));
}

extern uint64 sys_ps(void);
extern uint64 sys_fork(void);
extern uint64 sys_exit(void);
extern uint64 sys_wait(void);
extern uint64 sys_pipe(void);
extern uint64 sys_read(void);
extern uint64 sys_kill(void);
extern uint64 sys_exec(void);
extern uint64 sys_fstat(void);
extern uint64 sys_chdir(void);
extern uint64 sys_dup(void);
extern uint64 sys_getpid(void);
extern uint64 sys_sbrk(void);
extern uint64 sys_pause(void);
extern uint64 sys_uptime(void);
extern uint64 sys_open(void);
extern uint64 sys_write(void);
extern uint64 sys_mknod(void);
extern uint64 sys_unlink(void);
extern uint64 sys_sigreturn(void);
extern uint64 sys_link(void);
extern uint64 sys_lseek(void);
extern uint64 sys_geteuid(void);
extern uint64 sys_getegid(void);
extern uint64 sys_execve(void);
extern uint64 sys_umask(void);
extern uint64 sys_dup2(void);
extern uint64 sys_getpgrp(void);
extern uint64 sys_setpgid(void);
extern uint64 sys_setpriority(void);
extern uint64 sys_lstat(void);
extern uint64 sys_readlink(void);
extern uint64 sys_tcgetattr(void);
extern uint64 sys_tcgetpgrp(void);
extern uint64 sys_tcsetpgrp(void);
extern uint64 sys_sysctl(void);
extern uint64 sys_mkdir(void);
extern uint64 sys_close(void);
extern uint64 sys_sync(void);
extern uint64 sys_uname(void);
extern uint64 sys_getuid(void);
extern uint64 sys_getgid(void);
extern uint64 sys_setuid(void);
extern uint64 sys_setgid(void);
extern uint64 sys_rmdir(void);
extern uint64 sys_ioctl(void);
extern uint64 sys_wait4(void);
extern uint64 sys_sigaction(void);
extern uint64 sys_sigprocmask(void);
extern uint64 sys_sigsuspend(void);

static uint64 (*const syscalls[])(void) = {
        [SYS_fork]      = sys_fork,
        [SYS_exit]      = sys_exit,
        [SYS_wait]      = sys_wait,
        [SYS_pipe]      = sys_pipe,
        [SYS_read]      = sys_read,
        [SYS_kill]      = sys_kill,
        [SYS_exec]      = sys_exec,
        [SYS_fstat]     = sys_fstat,
        [SYS_chdir]     = sys_chdir,
        [SYS_dup]       = sys_dup,
        [SYS_getpid]    = sys_getpid,
        [SYS_sbrk]      = sys_sbrk,
        [SYS_pause]     = sys_pause,
        [SYS_uptime]    = sys_uptime,
        [SYS_open]      = sys_open,
        [SYS_write]     = sys_write,
        [SYS_mknod]     = sys_mknod,
        [SYS_unlink]    = sys_unlink,
        [SYS_link]      = sys_link,
        [SYS_mkdir]     = sys_mkdir,
        [SYS_close]     = sys_close,
        [SYS_sync]      = sys_sync,
        [SYS_uname]     = sys_uname,
        [SYS_getuid]    = sys_getuid,
        [SYS_getgid]    = sys_getgid,
        [SYS_setuid]    = sys_setuid,
        [SYS_setgid]    = sys_setgid,
        [SYS_rmdir]     = sys_rmdir,
        [SYS_ioctl]     = sys_ioctl,
	[SYS_lseek]       = sys_lseek,
        [SYS_geteuid]     = sys_geteuid,
        [SYS_getegid]     = sys_getegid,
        [SYS_execve]      = sys_execve,
        [SYS_umask]       = sys_umask,
        [SYS_dup2]        = sys_dup2,
        [SYS_getpgrp]     = sys_getpgrp,
        [SYS_setpgid]     = sys_setpgid,
        [SYS_setpriority] = sys_setpriority,
        [SYS_lstat]       = sys_lstat,
        [SYS_sigreturn]   = sys_sigreturn,
	[SYS_readlink]    = sys_readlink,
        [SYS_tcgetattr]   = sys_tcgetattr,
        [SYS_tcgetpgrp]   = sys_tcgetpgrp,
        [SYS_tcsetpgrp]   = sys_tcsetpgrp,
	[SYS_sysctl]      = sys_sysctl,
	[SYS_wait4]       = sys_wait4,
	[SYS_ps]          = sys_ps,
	[SYS_sigaction]   = sys_sigaction,
        [SYS_sigprocmask] = sys_sigprocmask,
        [SYS_sigsuspend]  = sys_sigsuspend,
};

/*
- Dispatch a system call from the current trapframe and store the return value.
 */
void
syscall(void)
{
        struct proc *p;
        const char *prog;
        int num;

        p = myproc();
        prog = (p->name[0] != '\0') ? p->name : "?";
        num = (int)p->trapframe->a7;
        if (num > 0 && num < (int)NELEM(syscalls) && syscalls[num] != NULL) {
                p->trapframe->a0 = syscalls[num]();
        } else {
		log("SYSCALL", "ENOSYS", "%s: Bad system call (%d)\n",
                    prog, num);
                p->trapframe->a0 = (uint64)-1;
        }
}
