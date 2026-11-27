#ifndef _ARCH_PMAX_MACHDEP_H_
#define _ARCH_PMAX_MACHDEP_H_


#ifndef __ASSEMBLER__
#include <sys/types.h>
#include <hal.h>

#include <pmax.h>

typedef uint64 pte_t;
typedef uint64 pde_t;
typedef uint64 *pagetable_t;


static inline uint64
r_mhartid(void)
{
        uint64 x;
        __asm__ volatile("mfc0 %0, $15, 1\n\tandi %0, %0, 0x03ff" : "=r"(x));
        return x;
}

static inline uint64
r_tp(void)
{
        return hal_r_tp();
}

static inline void
w_tp(uint64 x)

{
        hal_w_tp(x);

}

static inline uint64
r_sp(void)
{
        uint64 x;

        __asm__ volatile("move %0, $29" : "=r"(x));
        return x;
}

static inline uint64

r_ra(void)

{
        uint64 x;
        __asm__ volatile("move %0, $31" : "=r"(x));
        return x;
}

#define MSTATUS_MPP_MASK (3UL << 11)

#define MSTATUS_MPP_M    (3UL << 11)
#define MSTATUS_MPP_S    (1UL << 11)
#define MSTATUS_MPP_U    (0UL << 11)

static inline uint64
r_mstatus(void)

{
        return hal_r_sstatus();
}

static inline void

w_mstatus(uint64 x)
{
        hal_w_sstatus(x);
}

static inline void
w_mepc(uint64 x)
{
        hal_w_sepc(x);
}


#define SSTATUS_SPP  (1UL << 4)
#define SSTATUS_SPIE (1UL << 1)
#define SSTATUS_UPIE (1UL << 2)
#define SSTATUS_SIE  (1UL << 0)
#define SSTATUS_UIE  (1UL << 0)

#define SIE_SEIE (1UL << 10)
#define SIE_STIE (1UL << 15)

#define MIE_STIE (1UL << 15)

static inline uint64
r_sstatus(void)
{
        return hal_r_sstatus();

}


static inline void
w_sstatus(uint64 x)
{
        hal_w_sstatus(x);
}


static inline void

s_sstatus(uint64 x)
{
        hal_w_sstatus(hal_r_sstatus() | x);
}

static inline void
c_sstatus(uint64 x)
{

        hal_w_sstatus(hal_r_sstatus() & ~x);
}

static inline uint64

rc_sstatus(uint64 x)
{
        uint64 old = hal_r_sstatus();
        hal_w_sstatus(old & ~x);
        return old;
}

static inline uint64
r_sip(void)
{
        uint64 x;
        __asm__ volatile("dmfc0 %0, $13, 0" : "=r"(x));
        return x;
}


static inline void
w_sip(uint64 x)
{
        __asm__ volatile("dmtc0 %0, $13, 0\n\tehb" : : "r"(x));
}

static inline uint64

r_sie(void)
{
        return hal_r_sie();

}

static inline void
w_sie(uint64 x)
{
        hal_w_sie(x);
}


static inline uint64
r_mie(void)
{

        return hal_r_sie();
}

static inline void
w_mie(uint64 x)
{
        hal_w_sie(x);
}

static inline void
w_sepc(uint64 x)

{
        hal_w_sepc(x);
}

static inline uint64
r_sepc(void)
{

        return hal_r_sepc();
}


static inline uint64
r_medeleg(void)
{
        return 0ULL;
}

static inline void
w_medeleg(uint64 x)
{
        (void)x;
}

static inline uint64
r_mideleg(void)
{
        return 0ULL;
}

static inline void
w_mideleg(uint64 x)
{
        (void)x;
}

static inline void
w_stvec(uint64 x)
{
        (void)x;
}

static inline uint64
r_stvec(void)
{
        return 0ULL;

}

static inline uint64
r_stimecmp(void)
{
        uint32 x;
        __asm__ volatile("mfc0 %0, $11, 0" : "=r"(x));
        return (uint64)x;
}

static inline void
w_stimecmp(uint64 x)
{

        uint32 v = (uint32)x;
        __asm__ volatile("mtc0 %0, $11, 0\n\tehb" : : "r"(v));
}


#define MENVCFG_STCE (1ULL << 63)
#define MENVCFG_ADUE (1ULL << 61)

static inline uint64
r_menvcfg(void)
{
        return 0ULL;
}

static inline void
w_menvcfg(uint64 x)
{
        (void)x;
}

static inline void
w_pmpcfg0(uint64 x)
{
        (void)x;
}

static inline void
w_pmpaddr0(uint64 x)
{
        (void)x;
}

#define SATP_SV39 (8ULL << 60)
#define MAKE_SATP(pagetable) (SATP_SV39 | (((uint64)(pagetable)) >> 12))


static inline void
w_satp(uint64 x)
{

        hal_w_satp(x);
}

static inline uint64
r_satp(void)
{
        return 0ULL;
}

static inline uint64
r_scause(void)
{
        return hal_r_scause();
}

static inline uint64
r_stval(void)
{
        return hal_r_stval();
}

static inline void
w_mcounteren(uint64 x)
{
        (void)x;

}

static inline uint64
r_mcounteren(void)
{
        return 0ULL;
}

static inline uint64
r_time(void)
{
        uint32 x;

        __asm__ volatile("mfc0 %0, $9, 0" : "=r"(x));
        return (uint64)x;
}

static inline void
intr_on(void)
{
        hal_intr_on();
}

static inline void
intr_off(void)
{
        hal_intr_off();
}


static inline int
intr_get(void)
{

        return hal_intr_get();
}

static inline void
sfence_vma(void)
{
        __asm__ volatile("sync\n\tehb" : : : "memory");
}

static inline void
io_fence(void)
{
        hal_fence_rw();

}


static inline void
icache_fence(void)
{
        __asm__ volatile("sync\n\tehb" : : : "memory");
}
#endif /* !__ASSEMBLER__ */


#define PGSIZE  4096
#define PGSHIFT 12

#define PGROUNDUP(sz)  (((sz) + PGSIZE - 1) & ~(PGSIZE - 1))

#define PGROUNDDOWN(a) (((a)) & ~(PGSIZE - 1))

#define PTE_V (1UL << 0)
#define PTE_R (1UL << 1)

#define PTE_W (1UL << 2)
#define PTE_X (1UL << 3)
#define PTE_U (1UL << 4)

#define PA2PTE(pa)     ((((uint64)(pa)) >> 12) << 10)
#define PTE2PA(pte)    (((pte) >> 10) << 12)
#define PTE_FLAGS(pte) ((pte) & 0x3FF)

#define PXMASK         0x1FF
#define PXSHIFT(level) (PGSHIFT + (9 * (level)))
#define PX(level, va)  ((((uint64)(va)) >> PXSHIFT(level)) & PXMASK)

#define MAXVA (1ULL << (9 + 9 + 9 + 12 - 1))

#ifndef KPERM_RW
#define KPERM_RW (PTE_R | PTE_W)
#endif
#ifndef KPERM_RX
#define KPERM_RX (PTE_R | PTE_X)
#endif
#ifndef UPERM_W
#define UPERM_W  (PTE_R | PTE_W | PTE_U)
#endif
#ifndef UPERM_RX
#define UPERM_RX (PTE_R | PTE_X | PTE_U)
#endif

#endif /* !_ARCH_PMAX_MACHDEP_H_ */
