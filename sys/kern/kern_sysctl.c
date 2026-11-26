#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/spinlock.h>
#include <sys/proc.h>
#include <sys/time.h>
#include <sys/ktime.h>
#include <sys/sysctl.h>
#include <sys/defs.h>

#define CTL_MAXNAME 12

#ifndef MACHINE
#ifdef __riscv
#define MACHINE "riscv64"
#else
#define MACHINE "unknown"
#endif
#endif

#ifndef MACHINE_ARCH
#ifdef __riscv
#define MACHINE_ARCH "riscv64"
#else
#define MACHINE_ARCH MACHINE
#endif
#endif

extern const char ostype[];
extern const char osrelease[];
extern const char version[];
extern const char kernel_ident[];

extern uint ticks;
extern struct spinlock tickslock;

static int
sysctl_copy_bytes(const void *src, size_t src_len, uint64 oldp, uint64 oldlenp)
{
        struct proc *p = myproc();
        uint64 req_len = 0;
        uint64 copy_len;

        if (oldlenp == 0)
                return 0;

        if (copyin(p->pagetable, p->sz, (char *)&req_len, oldlenp,
            sizeof(req_len)) != 0)
                return -1;

        if (oldp == 0) {
                if (copyout(p->pagetable, p->sz, oldlenp, (char *)&src_len,
                    sizeof(src_len)) != 0)
                        return -1;
                return 0;
        }

        copy_len = (req_len < src_len) ? req_len : src_len;
        if (copy_len > 0) {
                if (either_copyout(1, oldp, (void *)src, copy_len) < 0)
                        return -1;
        }
        if (copyout(p->pagetable, p->sz, oldlenp, (char *)&src_len,
            sizeof(src_len)) != 0)
                return -1;

        if (req_len < src_len)
                return -1;

        return 0;
}

static int
sysctl_copy_int(int val, uint64 oldp, uint64 oldlenp)
{
        return sysctl_copy_bytes(&val, sizeof(val), oldp, oldlenp);
}

static int
sysctl_copy_u64(uint64 val, uint64 oldp, uint64 oldlenp)
{
        return sysctl_copy_bytes(&val, sizeof(val), oldp, oldlenp);
}

static int
sysctl_copy_str(const char *s, uint64 oldp, uint64 oldlenp)
{
        size_t len = strlen(s) + 1;

        return sysctl_copy_bytes(s, len, oldp, oldlenp);
}

uint64
sys_sysctl(void)
{
        struct proc *p = myproc();
        uint64 name_addr = 0, oldp = 0, oldlenp = 0, newp = 0;
        int namelen = 0;
        uint64 newlen = 0;
        int mib[CTL_MAXNAME];
        uint t;

        argaddr(0, &name_addr);
        argint(1, &namelen);
        argaddr(2, &oldp);
        argaddr(3, &oldlenp);
        argaddr(4, &newp);
        argaddr(5, &newlen);

        if (namelen < 2 || namelen > CTL_MAXNAME || name_addr == 0)
                return (uint64)-1;

        if (newp != 0 || newlen != 0)
                return (uint64)-1;

        if (copyin(p->pagetable, p->sz, (char *)mib, name_addr,
            (uint64)namelen * sizeof(int)) != 0)
                return (uint64)-1;

        switch (mib[0]) {
        case CTL_KERN:
                switch (mib[1]) {
                case KERN_OSTYPE:
                        return (uint64)sysctl_copy_str(ostype, oldp, oldlenp);
                case KERN_OSRELEASE:
                        return (uint64)sysctl_copy_str(osrelease, oldp, oldlenp);
                case KERN_VERSION:
                        return (uint64)sysctl_copy_str(version, oldp, oldlenp);
                case KERN_CLOCKRATE:
                        return (uint64)sysctl_copy_int(KTIME_HZ, oldp, oldlenp);
                case KERN_BOOTTIME: {
                        struct timeval tv;
                        ktime_get_timeval(&tv);
                        return (uint64)sysctl_copy_bytes(&tv, sizeof(tv),
                            oldp, oldlenp);
                }
                default:
                        return (uint64)-1;
                }

        case CTL_HW:
                switch (mib[1]) {
                case HW_MACHINE:
                        return (uint64)sysctl_copy_str(MACHINE, oldp,
                            oldlenp);
                case HW_MACHINE_ARCH:
                        return (uint64)sysctl_copy_str(MACHINE_ARCH, oldp,
                            oldlenp);
                case HW_NCPU:
                        return (uint64)sysctl_copy_int(NCPU, oldp, oldlenp);
                case HW_PAGESIZE:
                        return (uint64)sysctl_copy_int(PGSIZE, oldp, oldlenp);
                case HW_PHYSMEM:
                        return (uint64)sysctl_copy_u64((uint64)(PHYSTOP - KERNBASE),
                            oldp, oldlenp);
                default:
                        return (uint64)-1;
                }

        default:
                if (mib[0] == CTL_DEBUG && mib[1] == 1) {
                        acquire(&tickslock);
                        t = ticks;
                        release(&tickslock);
                        return (uint64)sysctl_copy_int((int)t, oldp, oldlenp);
                }
                return (uint64)-1;
        }
}
