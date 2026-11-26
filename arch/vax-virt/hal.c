#include <stdint.h>
#include <sys/types.h>
#include <sys/memlayout.h>
#include <dep_machdep.h>
#include <hal.h>

/*
- Static System Page Table (SPT), Interrupt Stack (ISP), and System Control Block
- (SCB) for SIMH VAX.
- Max S0 pages mapped: up to 16 MB of physical memory (32768 * 512B = 16 MB;
- 32768 * 4B = 128 KB SPT). Adjust MAX_S0_PAGES for larger RAM sizes.
 */
#define MAX_S0_PAGES 32768U
#define ISTACK_SIZE  4096U

static pte_t spt[MAX_S0_PAGES] __attribute__((aligned(PGSIZE)));
static uint32 scb_table[SCB_SIZE / sizeof(uint32)] __attribute__((aligned(PGSIZE)));
static uint8 istack[ISTACK_SIZE] __attribute__((aligned(PGSIZE)));

volatile int hal_uart_ready = 0;

static inline uint32
kva_to_pa(const void *va)
{
        uint32 a = (uint32)(uintptr_t)va;
        return (a >= VAX_S0_BASE) ? (a - VAX_S0_BASE) : a;
}

static inline uint32
pa_to_s0_va(uint32 pa)
{
        return (pa < VAX_S0_BASE) ? (pa + VAX_S0_BASE) : pa;
}

static inline void
scb_set_vec(uint32 byte_offset, void (*handler)(void), uint32 stack_sel)
{
        /* Bit 0..1 = stack selector (0 = kernel stack, 2 = interrupt stack). */
        scb_table[byte_offset / sizeof(uint32)] =
            ((uint32)(uintptr_t)handler & ~0x3U) | (stack_sel & 0x3U);
}

uint64
hal_cpuid(void)
{
        return hal_r_tp();
}

void
hal_intr_on(void)
{
        mtpr_ipl(HAL_IPL_LOW);
}

void
hal_intr_off(void)
{
        mtpr_ipl(HAL_IPL_HIGH);
}

int
hal_intr_get(void)
{
        return (mfpr_ipl() < HAL_IPL_HIGH) ? 1 : 0;
}

void
elog(uint32 code)
{
        static const char hex[] = "0123456789abcdef";

        hal_uart_putc('0');
        hal_uart_putc('x');
        for (int shift = 12; shift >= 0; shift -= 4)
                hal_uart_putc(hex[(code >> shift) & 0xfU]);
        hal_uart_putc(' ');
}

void
hal_scb_init(void (*trap_handler)(void), void (*timer_handler)(void),
             void (*console_rx_handler)(void), void (*console_tx_handler)(void))
{
        uint32 i;
        uint32 istack_top_s0 = pa_to_s0_va(kva_to_pa(istack) + ISTACK_SIZE);

        elog(0x0200);

        /* Ensure ISP points to a valid S0 interrupt stack before any SCB dispatch. */
        mtpr_isp(istack_top_s0);
        elog(0x0201);

        for (i = 0; i < (SCB_SIZE / sizeof(uint32)); i++)
                scb_table[i] = ((uint32)(uintptr_t)trap_handler & ~0x3U);

        scb_set_vec(SCB_OFF_MCHK, trap_handler, 2U);
        scb_set_vec(SCB_OFF_KSPNOT, trap_handler, 2U);
        scb_set_vec(SCB_OFF_ACV_TNV, trap_handler, 0U);
        scb_set_vec(SCB_OFF_RSV_OP, trap_handler, 0U);
        scb_set_vec(SCB_OFF_CHMK, trap_handler, 0U);
        scb_set_vec(SCB_OFF_CHME, trap_handler, 0U);
        scb_set_vec(SCB_OFF_CHMS, trap_handler, 0U);
        scb_set_vec(SCB_OFF_CHMU, trap_handler, 0U);
        scb_set_vec(SCB_OFF_TIMER, timer_handler, 2U);
        scb_set_vec(SCB_OFF_CSI_VEC, console_rx_handler, 2U);
        scb_set_vec(SCB_OFF_CSO_VEC, console_tx_handler, 2U);
        elog(0x0202);

        mtpr_scbb(kva_to_pa(scb_table));
        hal_fence_rw();
        elog(0x020f);
}

void
hal_timer_init(uint32 period_usec)
{
        /* VAX interval timer ticks every 1 microsecond; NICR holds negative interval. */
        uint32 interval = (period_usec == 0U) ? HAL_TICK_USEC : period_usec;
        uint32 neg_interval = (uint32)(-(int32)interval);

        elog(0x0300);
        mtpr_iccs(0U);
        mtpr_nicr(neg_interval);
        mtpr_iccs(ICCS_RUN | ICCS_IE | ICCS_INT);
        hal_fence_rw();
        elog(0x030f);
}

void
hal_vm_init(uint32 phys_end_pa, uint32 kernel_s0_base)
{
        uint32 phys_bytes = (phys_end_pa >= VAX_S0_BASE) ?
            (phys_end_pa - VAX_S0_BASE) : phys_end_pa;
        uint32 npages = PGROUNDUP(phys_bytes) >> PGSHIFT;
        uint32 vpn;

        elog(0x0400);
        (void)kernel_s0_base;
        if (npages > MAX_S0_PAGES)
                npages = MAX_S0_PAGES;

        /* Map physical pages [0, npages * PGSIZE) into S0 (0x80000000 + PA). */
        for (vpn = 0; vpn < npages; vpn++) {
                uint32 pa = vpn << PGSHIFT;
                spt[vpn] = PA2PTE(pa, PTE_PROT_KW);
        }
        elog(0x0401);

        /* SBR takes physical address of SPT; SLR is number of PTEs in S0. */
        mtpr_sbr(kva_to_pa(spt));
        mtpr_slr(npages);
        mtpr_tbia();
        elog(0x0402);

        mtpr_mapen(1U);
        mtpr_tbia();

        /* Relocate sp/fp/ap and PC into S0 (0x80000000 + PA) before any S0/stack access. */
        asm volatile(
            "bisl2 $0x80000000, %%sp\n\t"
            "bisl2 $0x80000000, %%fp\n\t"
            "bisl2 $0x80000000, %%ap\n\t"
            "movab 1f, %%r2\n\t"
            "bisl2 $0x80000000, %%r2\n\t"
            "jmp (%%r2)\n\t"
            "1:\n\t"
            : : : "r2", "cc");

        elog(0x0403);
        hal_fence_rw();
        elog(0x040f);
}

void
hal_vm_map_p0(pte_t *p0_pt, uint32 va, uint32 pa, uint32 len, uint32 prot)
{
        uint32 start_vpn = va >> PGSHIFT;
        uint32 end_vpn = PGROUNDUP(va + len) >> PGSHIFT;
        uint32 vpn;

        for (vpn = start_vpn; vpn < end_vpn; vpn++) {
                uint32 off = (vpn - start_vpn) << PGSHIFT;
                p0_pt[vpn] = PA2PTE(pa + off, prot);
                mtpr_tbis(VAX_P0_BASE + (vpn << PGSHIFT));
        }
        hal_fence_rw();
}

void
hal_vm_map_p1(pte_t *p1_pt, uint32 va, uint32 pa, uint32 len, uint32 prot)
{
        /* P1 (0x40000000..0x7fffffff) indexes PTEs relative to P1BR + P1LR*4. */
        uint32 p1_idx = (va - VAX_P1_BASE) >> PGSHIFT;
        uint32 npages = PGROUNDUP(len) >> PGSHIFT;
        uint32 i;

        for (i = 0; i < npages; i++) {
                p1_pt[p1_idx + i] = PA2PTE(pa + (i << PGSHIFT), prot);
                mtpr_tbis(va + (i << PGSHIFT));
        }
        hal_fence_rw();
}

void
hal_vm_switch_proc(pte_t *p0_pt, uint32 p0_len, pte_t *p1_pt, uint32 p1_len)
{
        uint32 p0_va = (uint32)(uintptr_t)p0_pt;
        uint32 p1_va = (uint32)(uintptr_t)p1_pt;

        if (p0_va != 0U && p0_va < VAX_S0_BASE)
                p0_va += VAX_S0_BASE;
        if (p1_va != 0U && p1_va < VAX_S0_BASE)
                p1_va += VAX_S0_BASE;

        mtpr_p0br(p0_va);
        mtpr_p0lr(p0_len);
        mtpr_p1br(p1_va);
        mtpr_p1lr(p1_len);
        mtpr_tbia();
        hal_fence_rw();
}

void
hal_uart_init_hw(void)
{
        elog(0x0500);
        mtpr_rxcs(RXCS_IE);
        mtpr_txcs(TXCS_IE);
        hal_fence_rw();
        hal_uart_ready = 1;
        hal_fence_rw();
        elog(0x050f);
}

void
hal_uart_putc(char c)
{
        while ((mfpr_txcs() & TXCS_RDY) == 0U) {
        }
        mtpr_txdb((uint32)(uint8)c);
}

int
hal_uart_getc(void)
{
        uint32 rxcs = mfpr_rxcs();
        if ((rxcs & RXCS_DONE) != 0U) {
                uint32 rxdb = mfpr_rxdb();
                if ((rxdb & RXDB_ERR_MASK) != 0U)
                        return -1;
                return (int)(rxdb & RXDB_DATA_MASK);
        }
        return -1;
}

void
hal_uart_write_thr(uint8 b)
{
        mtpr_txdb((uint32)b);
        hal_fence_rw();
}

int
hal_uart_read_rbr(void)
{
        return hal_uart_getc();
}

uint8
hal_uart_read_lsr(void)
{
        return (uint8)(mfpr_txcs() & 0xffU);
}

uint8
hal_uart_read_isr(void)
{
        uint8 status = 0U;
        if ((mfpr_rxcs() & RXCS_DONE) != 0U)
                status |= (uint8)HAL_IE_CONSOLE;
        if ((mfpr_txcs() & TXCS_RDY) != 0U)
                status |= (uint8)HAL_IE_TIMER;
        return status;
}

void
hal_halt(void)
{
        hal_intr_off();
        for (;;)
                asm volatile("halt");
}

void
start_dump_hex(uint64 x)
{
        static const char hex[] = "0123456789abcdef";
        uint32 v = (uint32)x;

        hal_uart_putc('0');
        hal_uart_putc('x');
        for (int i = 28; i >= 0; i -= 4)
                hal_uart_putc(hex[(v >> i) & 0xfU]);
        hal_uart_putc('\n');
}

uint64
hal_clint_mtime(void)
{
        return (uint64)mfpr_todr();
}
