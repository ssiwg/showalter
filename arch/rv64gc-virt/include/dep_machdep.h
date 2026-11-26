#ifndef _ARCH_RISCV64_MACHDEP_H_
#define _ARCH_RISCV64_MACHDEP_H_

#ifndef __ASSEMBLER__
#include <sys/types.h>
#include <hal.h>

typedef uint64 pte_t;
typedef uint64 pde_t;
typedef uint64 *pagetable_t;

static inline uint64
r_mhartid(void)
{
        uint64 x;
        asm volatile("csrr %0, mhartid" : "=r"(x));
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
        asm volatile("mv %0, sp" : "=r"(x));
        return x;
}

static inline uint64
r_ra(void)
{
        uint64 x;
        asm volatile("mv %0, ra" : "=r"(x));
        return x;
}

#define MSTATUS_MPP_MASK (3L << 11)
#define MSTATUS_MPP_M    (3L << 11)
#define MSTATUS_MPP_S    (1L << 11)
#define MSTATUS_MPP_U    (0L << 11)

static inline uint64
r_mstatus(void)
{
        uint64 x;
        asm volatile("csrr %0, mstatus" : "=r"(x));
        return x;
}

static inline void
w_mstatus(uint64 x)
{
        asm volatile("csrw mstatus, %0" : : "r"(x));
}

static inline void
w_mepc(uint64 x)
{
        asm volatile("csrw mepc, %0" : : "r"(x));
}

#define SSTATUS_SPP  (1L << 8)
#define SSTATUS_SPIE (1L << 5)
#define SSTATUS_UPIE (1L << 4)
#define SSTATUS_SIE  (1L << 1)
#define SSTATUS_UIE  (1L << 0)

#define SIE_SEIE (1L << 9)
#define SIE_STIE (1L << 5)
#define MIE_STIE (1L << 5)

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
        asm volatile("csrr %0, sip" : "=r"(x));
        return x;
}

static inline void
w_sip(uint64 x)
{
        asm volatile("csrw sip, %0" : : "r"(x));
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
        uint64 x;
        asm volatile("csrr %0, mie" : "=r"(x));
        return x;
}

static inline void
w_mie(uint64 x)
{
        asm volatile("csrw mie, %0" : : "r"(x));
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
        uint64 x;
        asm volatile("csrr %0, medeleg" : "=r"(x));
        return x;
}

static inline void
w_medeleg(uint64 x)
{
        asm volatile("csrw medeleg, %0" : : "r"(x));
}

static inline uint64
r_mideleg(void)
{
        uint64 x;
        asm volatile("csrr %0, mideleg" : "=r"(x));
        return x;
}

static inline void
w_mideleg(uint64 x)
{
        asm volatile("csrw mideleg, %0" : : "r"(x));
}

static inline void
w_stvec(uint64 x)
{
        asm volatile("csrw stvec, %0" : : "r"(x));
}

static inline uint64
r_stvec(void)
{
        uint64 x;
        asm volatile("csrr %0, stvec" : "=r"(x));
        return x;
}

static inline uint64
r_stimecmp(void)
{
        uint64 x;
        asm volatile("csrr %0, 0x14d" : "=r"(x));
        return x;
}

static inline void
w_stimecmp(uint64 x)
{
        asm volatile("csrw 0x14d, %0" : : "r"(x));
}

#define MENVCFG_STCE (1L << 63)
#define MENVCFG_ADUE (1L << 61)

static inline uint64
r_menvcfg(void)
{
        uint64 x;
        asm volatile("csrr %0, 0x30a" : "=r"(x));
        return x;
}

static inline void
w_menvcfg(uint64 x)
{
        asm volatile("csrw 0x30a, %0" : : "r"(x));
}

static inline void
w_pmpcfg0(uint64 x)
{
        asm volatile("csrw pmpcfg0, %0" : : "r"(x));
}

static inline void
w_pmpaddr0(uint64 x)
{
        asm volatile("csrw pmpaddr0, %0" : : "r"(x));
}

#define SATP_SV39 (8L << 60)
#define MAKE_SATP(pagetable) (SATP_SV39 | (((uint64)(pagetable)) >> 12))

static inline void
w_satp(uint64 x)
{
        hal_w_satp(x);
}

static inline uint64
r_satp(void)
{
        uint64 x;
        asm volatile("csrr %0, satp" : "=r"(x));
        return x;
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
        asm volatile("csrw mcounteren, %0" : : "r"(x));
}

static inline uint64
r_mcounteren(void)
{
        uint64 x;
        asm volatile("csrr %0, mcounteren" : "=r"(x));
        return x;
}

static inline uint64
r_time(void)
{
        uint64 x;
        asm volatile("csrr %0, time" : "=r"(x));
        return x;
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
        asm volatile("sfence.vma zero, zero" : : : "memory");
}

static inline void
io_fence(void)
{
        hal_fence_rw();
}

static inline void
icache_fence(void)
{
        asm volatile("fence.i" : : : "memory");
}

typedef uint64 pte_t;
typedef uint64 *pagetable_t;
#endif /* __ASSEMBLER__ */

#define PGSIZE  4096
#define PGSHIFT 12

#define PGROUNDUP(sz)  (((sz) + PGSIZE - 1) & ~(PGSIZE - 1))
#define PGROUNDDOWN(a) (((a)) & ~(PGSIZE - 1))

#define PTE_V (1L << 0)
#define PTE_R (1L << 1)
#define PTE_W (1L << 2)
#define PTE_X (1L << 3)
#define PTE_U (1L << 4)

#define PA2PTE(pa)     ((((uint64)(pa)) >> 12) << 10)
#define PTE2PA(pte)    (((pte) >> 10) << 12)
#define PTE_FLAGS(pte) ((pte) & 0x3FF)

#define PXMASK         0x1FF
#define PXSHIFT(level) (PGSHIFT + (9 * (level)))
#define PX(level, va)  ((((uint64)(va)) >> PXSHIFT(level)) & PXMASK)

#define MAXVA (1L << (9 + 9 + 9 + 12 - 1))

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

#endif
