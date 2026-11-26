#ifndef _ARCH_VAX_MACHDEP_H_
#define _ARCH_VAX_MACHDEP_H_

#ifndef __ASSEMBLER__
#include <hal.h>

typedef uint32 pte_t;
typedef uint32 pde_t;

#ifndef _PAGETABLE_T_DEFINED
#define _PAGETABLE_T_DEFINED
typedef uint32 *pagetable_t;
#endif

/* VAX architectural Internal Processor Registers (IPRs) */
#define VAX_IPR_KSP     0x00
#define VAX_IPR_ESP     0x01
#define VAX_IPR_SSP     0x02
#define VAX_IPR_USP     0x03
#define VAX_IPR_ISP     0x04
#define VAX_IPR_P0BR    0x08
#define VAX_IPR_P0LR    0x09
#define VAX_IPR_P1BR    0x0a
#define VAX_IPR_P1LR    0x0b
#define VAX_IPR_SBR     0x0c
#define VAX_IPR_SLR     0x0d
#define VAX_IPR_PCBB    0x10
#define VAX_IPR_SCBB    0x11
#define VAX_IPR_IPL     0x12
#define VAX_IPR_ASTLVL  0x13
#define VAX_IPR_SIRR    0x14
#define VAX_IPR_SISR    0x15
#define VAX_IPR_ICCS    0x18
#define VAX_IPR_NICR    0x19
#define VAX_IPR_ICR     0x1a
#define VAX_IPR_TODR    0x1b
#define VAX_IPR_RXCS    0x20
#define VAX_IPR_RXDB    0x21
#define VAX_IPR_TXCS    0x22
#define VAX_IPR_TXDB    0x23
#define VAX_IPR_TBIS    0x25
#define VAX_IPR_MAPEN   0x38
#define VAX_IPR_TBIA    0x3b

/* Processor Status Longword (PSL) fields */
#define PSL_C           (1U << 0)
#define PSL_V           (1U << 1)
#define PSL_Z           (1U << 2)
#define PSL_N           (1U << 3)
#define PSL_T           (1U << 4)
#define PSL_IV          (1U << 5)
#define PSL_FU          (1U << 6)
#define PSL_DV          (1U << 7)
#define PSL_IPL_SHIFT   16
#define PSL_IPL_MASK    (0x1fU << PSL_IPL_SHIFT)
#define PSL_PRVMOD_SHIFT 22
#define PSL_PRVMOD_MASK (0x3U << PSL_PRVMOD_SHIFT)
#define PSL_CURMOD_SHIFT 24
#define PSL_CURMOD_MASK (0x3U << PSL_CURMOD_SHIFT)
#define PSL_MOD_K       0U
#define PSL_MOD_E       1U
#define PSL_MOD_S       2U
#define PSL_MOD_U       3U
#define PSL_IS          (1U << 26)
#define PSL_FPD         (1U << 27)
#define PSL_TP          (1U << 30)
#define PSL_CM          (1U << 31)

/* Interval Clock Control/Status (ICCS) bits */
#define ICCS_RUN        (1U << 0)
#define ICCS_XENC       (1U << 1)
#define ICCS_XF         (1U << 2)
#define ICCS_IE         (1U << 6)
#define ICCS_INT        (1U << 7)
#define ICCS_ERR        (1U << 30)

/* Console RXCS / TXCS bits */
#define RXCS_IE         (1U << 6)
#define RXCS_DONE       (1U << 7)
#define RXDB_DATA_MASK  0xffU
#define RXDB_ERR_MASK   0xf000U

#define TXCS_IE         (1U << 6)
#define TXCS_RDY        (1U << 7)

static inline uint32
mfpr_ksp(void)
{
        uint32 x;
        asm volatile("mfpr $0x00, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_ksp(uint32 x)
{
        asm volatile("mtpr %0, $0x00" : : "r"(x));
}

static inline uint32
mfpr_usp(void)
{
        uint32 x;
        asm volatile("mfpr $0x03, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_usp(uint32 x)
{
        asm volatile("mtpr %0, $0x03" : : "r"(x));
}

static inline uint32
mfpr_isp(void)
{
        uint32 x;
        asm volatile("mfpr $0x04, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_isp(uint32 x)
{
        asm volatile("mtpr %0, $0x04" : : "r"(x));
}

static inline uint32
mfpr_p0br(void)
{
        uint32 x;
        asm volatile("mfpr $0x08, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_p0br(uint32 x)
{
        asm volatile("mtpr %0, $0x08" : : "r"(x));
}

static inline uint32
mfpr_p0lr(void)
{
        uint32 x;
        asm volatile("mfpr $0x09, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_p0lr(uint32 x)
{
        asm volatile("mtpr %0, $0x09" : : "r"(x));
}

static inline uint32
mfpr_p1br(void)
{
        uint32 x;
        asm volatile("mfpr $0x0a, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_p1br(uint32 x)
{
        asm volatile("mtpr %0, $0x0a" : : "r"(x));
}

static inline uint32
mfpr_p1lr(void)
{
        uint32 x;
        asm volatile("mfpr $0x0b, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_p1lr(uint32 x)
{
        asm volatile("mtpr %0, $0x0b" : : "r"(x));
}

static inline uint32
mfpr_sbr(void)
{
        uint32 x;
        asm volatile("mfpr $0x0c, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_sbr(uint32 x)
{
        asm volatile("mtpr %0, $0x0c" : : "r"(x));
}

static inline uint32
mfpr_slr(void)
{
        uint32 x;
        asm volatile("mfpr $0x0d, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_slr(uint32 x)
{
        asm volatile("mtpr %0, $0x0d" : : "r"(x));
}

static inline uint32
mfpr_scbb(void)
{
        uint32 x;
        asm volatile("mfpr $0x11, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_scbb(uint32 x)
{
        asm volatile("mtpr %0, $0x11" : : "r"(x));
}

static inline uint32
mfpr_ipl(void)
{
        uint32 x;
        asm volatile("mfpr $0x12, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_ipl(uint32 x)
{
        asm volatile("mtpr %0, $0x12" : : "r"(x));
}

static inline void
mtpr_sirr(uint32 x)
{
        asm volatile("mtpr %0, $0x14" : : "r"(x));
}

static inline uint32
mfpr_iccs(void)
{
        uint32 x;
        asm volatile("mfpr $0x18, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_iccs(uint32 x)
{
        asm volatile("mtpr %0, $0x18" : : "r"(x));
}

static inline void
mtpr_nicr(uint32 x)
{
        asm volatile("mtpr %0, $0x19" : : "r"(x));
}

static inline uint32
mfpr_icr(void)
{
        uint32 x;
        asm volatile("mfpr $0x1a, %0" : "=r"(x));
        return x;
}

static inline uint32
mfpr_todr(void)
{
        uint32 x;
        asm volatile("mfpr $0x1b, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_todr(uint32 x)
{
        asm volatile("mtpr %0, $0x1b" : : "r"(x));
}

static inline uint32
mfpr_rxcs(void)
{
        uint32 x;
        asm volatile("mfpr $0x20, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_rxcs(uint32 x)
{
        asm volatile("mtpr %0, $0x20" : : "r"(x));
}

static inline uint32
mfpr_rxdb(void)
{
        uint32 x;
        asm volatile("mfpr $0x21, %0" : "=r"(x));
        return x;
}

static inline uint32
mfpr_txcs(void)
{
        uint32 x;
        asm volatile("mfpr $0x22, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_txcs(uint32 x)
{
        asm volatile("mtpr %0, $0x22" : : "r"(x));
}

static inline void
mtpr_txdb(uint32 x)
{
        asm volatile("mtpr %0, $0x23" : : "r"(x));
}

static inline void
mtpr_tbis(uint32 va)
{
        asm volatile("mtpr %0, $0x25" : : "r"(va));
}

static inline uint32
mfpr_mapen(void)
{
        uint32 x;
        asm volatile("mfpr $0x38, %0" : "=r"(x));
        return x;
}

static inline void
mtpr_mapen(uint32 x)
{
        asm volatile("mtpr %0, $0x38" : : "r"(x));
}

static inline void
mtpr_tbia(void)
{
        asm volatile("mtpr $0, $0x3b");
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

static inline uint32
r_sp(void)
{
        uint32 x;
        asm volatile("movl %%sp, %0" : "=r"(x));
        return x;
}

static inline uint32
r_fp(void)
{
        uint32 x;
        asm volatile("movl %%fp, %0" : "=r"(x));
        return x;
}

static inline uint32
r_psl(void)
{
        uint32 x;
        asm volatile("movpsl %0" : "=r"(x));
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
        mtpr_tbia();
}

static inline void
io_fence(void)
{
        hal_fence_rw();
}

static inline void
icache_fence(void)
{
        asm volatile("nop" : : : "memory");
}
#endif /* __ASSEMBLER__ */

/* VAX hardware page size: 512 bytes (1 << 9). */
#define PGSIZE  512
#define PGSHIFT 9

#define PGROUNDUP(sz)  (((sz) + PGSIZE - 1) & ~(PGSIZE - 1))
#define PGROUNDDOWN(a) (((a)) & ~(PGSIZE - 1))

/* VAX hardware PTE layout (32-bit longword):
 *   bits 30..0  : Page Frame Number (PFN, 21 bits in 29..9 on standard VAX)
 *   bits 30..27 : Protection code (UR=0xf, UW=0xe, KW=0x4, KR=0x2)
 *   bit  26     : Modify (M)
 *   bit  31     : Valid (V)
 */
#define PTE_M       (1U << 26)
#define PTE_PROT_KR (0x2U << 27)
#define PTE_PROT_KW (0x4U << 27)
#define PTE_PROT_UW (0xeU << 27)
#define PTE_PROT_UR (0xfU << 27)
#define PTE_V       (1U << 31)
#define PTE_PFN_SHIFT 9
#define PTE_PFN_MASK  0x001fffffU

#define PA2PTE(pa, prot) \
    (PTE_V | (prot) | (((((uint32)(pa)) >> PGSHIFT) & PTE_PFN_MASK) << PTE_PFN_SHIFT))
#define PTE2PA(pte) \
    (((((uint32)(pte)) >> PTE_PFN_SHIFT) & PTE_PFN_MASK) << PGSHIFT)
#define PTE_FLAGS(pte) \
    ((uint32)(pte) & ~(PTE_PFN_MASK << PTE_PFN_SHIFT))

/* Virtual address space regions on 32-bit VAX. */
#define VAX_P0_BASE 0x00000000U
#define VAX_P1_BASE 0x40000000U
#define VAX_S0_BASE 0x80000000U
#define MAXVA       0x80000000U

/* System Control Block (SCB) standard vector byte offsets */
#define SCB_OFF_MCHK    0x04
#define SCB_OFF_KSPNOT  0x08
#define SCB_OFF_ACV_TNV 0x10
#define SCB_OFF_RSV_OP  0x14
#define SCB_OFF_CHMK    0x40
#define SCB_OFF_CHME    0x44
#define SCB_OFF_CHMS    0x48
#define SCB_OFF_CHMU    0x4c
#define SCB_OFF_TIMER   0xc0
#define SCB_OFF_CSI     0xf0
#define SCB_OFF_CSI_VEC 0xf4
#define SCB_OFF_CSO     0xf8
#define SCB_OFF_CSO_VEC 0xfc
#define SCB_SIZE        0x200

#ifndef KPERM_RW
#define KPERM_RW ((int)PTE_PROT_KW)
#endif
#ifndef KPERM_RX
#define KPERM_RX ((int)PTE_PROT_KW)
#endif
#ifndef UPERM_W
#define UPERM_W  ((int)PTE_PROT_UW)
#endif
#ifndef UPERM_RX
#define UPERM_RX ((int)PTE_PROT_UR)
#endif

#endif /* _ARCH_VAX_MACHDEP_H_ */
