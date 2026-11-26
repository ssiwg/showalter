#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <sys/fcntl.h>
#include <sys/stat.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/fs.h>
#include <sys/file.h>
#include <sys/utsname.h>
#include <sys/boothowto.h>
#include <sys/systm.h>
#include <string.h>

extern const char ostype[];
extern const char osrelease[];
extern const char version[];
extern const char kernel_ident[];

static volatile int started = 0;
static volatile unsigned int ap_launched = 0;
extern volatile int hal_uart_ready;

static void
init_utsname(struct utsname *u)
{
        memset(u, 0, sizeof(*u));
        strlcpy(u->sysname, ostype, sizeof(u->sysname));
        strlcpy(u->nodename, kernel_ident, sizeof(u->nodename));
        strlcpy(u->release, osrelease, sizeof(u->release));
        strlcpy(u->version, version, sizeof(u->version));
#ifdef MACHINE
        strlcpy(u->machine, MACHINE, sizeof(u->machine));
#elif defined(__riscv)
        strlcpy(u->machine, "riscv64", sizeof(u->machine));
#endif
}

static void
print_boot_banner(const struct utsname *u)
{
        printf("\n---<<BOOT>>---\n");
        printf("%s", version);
}

/* start() jumps here in supervisor mode on all CPUs. */
void
main(void)
{
        struct utsname uts;

        if (cpuid() == 0) {
                unsigned long spins;

                init_utsname(&uts);
                consoleinit();
                prfinit();
                print_boot_banner(&uts);
                boothowto_init(arch_boot_cmdline());
                if (boothowto & RB_VERBOSE) {
                        const char *args = arch_boot_cmdline();
                        printf("bootargs: %s\n",
                            (args && *args) ? args : "(none)");
                        if (boothowto_init_prog() != NULL)
                                printf("init override: %s\n",
                                    boothowto_init_prog());
                }

                kinit();            /* physical page allocator */
                kvminit();          /* create kernel page table */
                kvminitcpu();       /* turn on paging */
                procinit();         /* process table */
                trapinit();         /* trap vectors */
                trapinitcpu();      /* install kernel trap vector */
                plicinit();         /* set up interrupt controller */
                plicinitcpu();      /* ask PLIC for device interrupts */
                binit();            /* buffer cache */
                iinit();            /* inode table */
                fileinit();         /* file table */
                virtio_disk_init(); /* emulated hard disk */
                userinit();         /* first user process */

                log("SMP", "AP", "Launching APs...\n");
                __atomic_store_n(&started, 1, __ATOMIC_RELEASE);

                for (spins = 0; spins < 50000000UL; spins++) {
                        if (__atomic_load_n(&ap_launched, __ATOMIC_ACQUIRE) > 0)
                                break;
                        __asm__ volatile("nop");
                }

                if (__atomic_load_n(&ap_launched, __ATOMIC_ACQUIRE) == 0) {
                        log("SMP", "AP",
                            "No APs responded; continuing on CPU #0\n");
                }

                log("SMP", "SCHED", "Entering scheduler on CPU #0\n");
        } else {
                uint64 id;

                id = cpuid();
                while (__atomic_load_n(&started, __ATOMIC_ACQUIRE) == 0)
                        ;

                __atomic_fetch_add(&ap_launched, 1, __ATOMIC_RELEASE);
                log("SMP", "AP", "AP CPU #%llu (0x%llx) Launched!\n",
                    (unsigned long long)id, (unsigned long long)id);

                kvminitcpu();  /* turn on paging */
                trapinitcpu(); /* install kernel trap vector */
                plicinitcpu(); /* ask PLIC for device interrupts */
                log("SMP", "SCHED", "Entering scheduler on CPU #%llu\n",
                    (unsigned long long)id);
        }

        scheduler();
}
