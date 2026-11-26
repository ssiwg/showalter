#include <sys/param.h>
#include <sys/types.h>
#include <sys/memlayout.h>
#include <sys/elf.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <sys/spinlock.h>
#include <sys/proc.h>
#include <sys/fs.h>
#include <sys/binformt.h>
#include <hal.h>

pagetable_t kernel_pagetable;

extern char etext[];
extern char trampoline[];

static uint32
vax_perm_to_prot(int perm)
{
        /* Convert binformt / caller permission bits into VAX PTE protection fields. */
        if ((perm & (PTE_PROT_UW | PTE_PROT_UR)) != 0U) {
                if ((perm & PTE_PROT_UW) != 0U)
                        return PTE_PROT_UW;
                return PTE_PROT_UR;
        }
        return PTE_PROT_KW;
}

pagetable_t
kvmmake(void)
{
        pagetable_t kpgtbl = (pagetable_t)kalloc();
        if (kpgtbl == 0)
                panic("kvmmake: kalloc");
        memset(kpgtbl, 0, PGSIZE);

        kvmmap(kpgtbl, KERNBASE, KERNBASE, (uint64)etext - KERNBASE, PTE_PROT_KW);
        kvmmap(kpgtbl, (uint64)etext, (uint64)etext, PHYSTOP - (uint64)etext, PTE_PROT_KW);
        kvmmap(kpgtbl, TRAMPOLINE, (uint64)trampoline, PGSIZE, PTE_PROT_KW);

        return kpgtbl;
}

void
kvmmap(pagetable_t kpgtbl, uint64 va, uint64 pa, uint64 sz, int perm)
{
        if (mappages(kpgtbl, va, sz, pa, perm) != 0)
                panic("kvmmap");
}

void
kvminit(void)
{
        kernel_pagetable = kvmmake();
}

void
kvminitcpu(void)
{
        sfence_vma();
}

pte_t *
walk(pagetable_t pagetable, uint64 va, int alloc)
{
        uint32 vpn;

        if (pagetable == 0 || va >= MAXVA)
                return 0;

        vpn = (uint32)PGROUNDDOWN((uint32)va) >> PGSHIFT;
        if (vpn >= (PGSIZE / sizeof(pte_t)))
                return 0;

        if (alloc && pagetable[vpn] == 0)
                pagetable[vpn] = PA2PTE(0, PTE_PROT_KW) & ~PTE_V;

        return &pagetable[vpn];
}

uint64
walkaddr(pagetable_t pagetable, uint64 va)
{
        pte_t *pte;
        uint32 off;

        if (pagetable == 0 || va >= MAXVA)
                return 0;

        off = (uint32)va & (PGSIZE - 1U);
        pte = walk(pagetable, va, 0);
        if (pte == 0 || (*pte & PTE_V) == 0)
                return (uint64)PGROUNDDOWN((uint32)va) + off;

        return (uint64)PTE2PA(*pte) + off;
}

int
mappages(pagetable_t pagetable, uint64 va, uint64 size, uint64 pa, int perm)
{
        uint64 a, last;
        uint32 prot = vax_perm_to_prot(perm);
        pte_t *pte;

        if ((va % PGSIZE) != 0)
                panic("mappages: va not aligned");

        if ((size % PGSIZE) != 0)
                panic("mappages: size not aligned");

        if (size == 0)
                panic("mappages: size");

        a = va;
        last = va + size - PGSIZE;
        for (;;) {
                pte = walk(pagetable, a, 1);
                if (pte == 0)
                        return -1;
                if (*pte & PTE_V)
                        panic("mappages: remap");
                *pte = PA2PTE((uint32)pa, prot);
                if (a == last)
                        break;
                a += PGSIZE;
                pa += PGSIZE;
        }
        return 0;
}

pagetable_t
uvmcreate(void)
{
        pagetable_t pagetable = (pagetable_t)kalloc();
        if (pagetable == 0)
                return 0;
        memset(pagetable, 0, PGSIZE);
        return pagetable;
}

void
uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int do_free)
{
        uint64 a;
        pte_t *pte;

        if ((va % PGSIZE) != 0)
                panic("uvmunmap: not aligned");

        for (a = va; a < va + npages * PGSIZE; a += PGSIZE) {
                pte = walk(pagetable, a, 0);
                if (pte == 0 || (*pte & PTE_V) == 0)
                        continue;
                if (do_free) {
                        uint32 pa = PTE2PA(*pte);
                        if (pa != 0U)
                                kfree((void *)(uintptr_t)pa);
                }
                *pte = 0;
        }
}

uint64
uvmalloc(pagetable_t pagetable, uint64 oldsz, uint64 newsz, int xperm)
{
        char *mem;
        uint64 a;
        int prot = vax_perm_to_prot(xperm | (int)PTE_PROT_UR);

        if (newsz < oldsz)
                return oldsz;

        oldsz = PGROUNDUP(oldsz);
        for (a = oldsz; a < newsz; a += PGSIZE) {
                mem = kalloc();
                if (mem == 0) {
                        uvmdealloc(pagetable, a, oldsz);
                        return 0;
                }
                memset(mem, 0, PGSIZE);
                if (mappages(pagetable, a, PGSIZE, (uint64)(uintptr_t)mem, prot) != 0) {
                        kfree(mem);
                        uvmdealloc(pagetable, a, oldsz);
                        return 0;
                }
        }
        return newsz;
}

uint64
uvmdealloc(pagetable_t pagetable, uint64 oldsz, uint64 newsz)
{
        if (newsz >= oldsz)
                return oldsz;

        if (PGROUNDUP(newsz) < PGROUNDUP(oldsz)) {
                int npages = (PGROUNDUP(oldsz) - PGROUNDUP(newsz)) / PGSIZE;
                uvmunmap(pagetable, PGROUNDUP(newsz), npages, 1);
        }

        return newsz;
}

void
freewalk(pagetable_t pagetable)
{
        if (pagetable == 0)
                return;

        for (uint32 i = 0; i < (PGSIZE / sizeof(pte_t)); i++) {
                pte_t pte = pagetable[i];
                if ((pte & PTE_V) != 0U) {
                        uint32 pa = PTE2PA(pte);
                        if (pa != 0U)
                                kfree((void *)(uintptr_t)pa);
                        pagetable[i] = 0;
                }
        }
        kfree((void *)pagetable);
}

void
uvmfree(pagetable_t pagetable, uint64 sz)
{
        if (sz > 0)
                uvmunmap(pagetable, 0, PGROUNDUP(sz) / PGSIZE, 1);
        freewalk(pagetable);
}

int
uvmcopy(pagetable_t old, pagetable_t new, uint64 sz)
{
        pte_t *pte;
        uint32 pa, flags;
        uint64 i;
        char *mem;

        for (i = 0; i < sz; i += PGSIZE) {
                pte = walk(old, i, 0);
                if (pte == 0 || (*pte & PTE_V) == 0)
                        continue;
                pa = PTE2PA(*pte);
                flags = PTE_FLAGS(*pte);
                mem = kalloc();
                if (mem == 0)
                        goto err;
                memmove(mem, (const void *)(uintptr_t)pa, PGSIZE);
                if (mappages(new, i, PGSIZE, (uint64)(uintptr_t)mem, (int)flags) != 0) {
                        kfree(mem);
                        goto err;
                }
        }
        return 0;

err:
        uvmunmap(new, 0, i / PGSIZE, 1);
        return -1;
}

void
uvmclear(pagetable_t pagetable, uint64 va)
{
        pte_t *pte = walk(pagetable, va, 0);
        if (pte == 0)
                panic("uvmclear");
        *pte &= ~PTE_V;
}

int
copyout(pagetable_t pagetable, uint64 psz, uint64 dstva, char *src, uint64 len)
{
        uint64 n, va0, pa0;

        (void)pagetable;
        (void)psz;

        while (len > 0) {
                va0 = PGROUNDDOWN(dstva);
                if (va0 >= MAXVA)
                        return -1;

                pa0 = walkaddr(pagetable, va0);
                if (pa0 == 0)
                        return -1;

                n = PGSIZE - (dstva - va0);
                if (n > len)
                        n = len;
                memmove((void *)(uintptr_t)(pa0 + (dstva - va0)), src, n);

                len -= n;
                src += n;
                dstva = va0 + PGSIZE;
        }
        return 0;
}

int
copyin(pagetable_t pagetable, uint64 psz, char *dst, uint64 srcva, uint64 len)
{
        uint64 n, va0, pa0;

        (void)pagetable;
        (void)psz;

        while (len > 0) {
                va0 = PGROUNDDOWN(srcva);
                if (va0 >= MAXVA)
                        return -1;

                pa0 = walkaddr(pagetable, va0);
                if (pa0 == 0)
                        return -1;

                n = PGSIZE - (srcva - va0);
                if (n > len)
                        n = len;
                memmove(dst, (const void *)(uintptr_t)(pa0 + (srcva - va0)), n);

                len -= n;
                dst += n;
                srcva = va0 + PGSIZE;
        }
        return 0;
}

int
copyinstr(pagetable_t pagetable, uint64 psz, char *dst, uint64 srcva, uint64 max)
{
        uint64 n, va0, pa0;
        int got_null = 0;

        (void)pagetable;
        (void)psz;

        while (got_null == 0 && max > 0) {
                va0 = PGROUNDDOWN(srcva);
                if (va0 >= MAXVA)
                        return -1;

                pa0 = walkaddr(pagetable, va0);
                if (pa0 == 0)
                        return -1;

                n = PGSIZE - (srcva - va0);
                if (n > max)
                        n = max;

                const char *p = (const char *)(uintptr_t)(pa0 + (srcva - va0));
                while (n > 0) {
                        if (*p == '\0') {
                                *dst = '\0';
                                got_null = 1;
                                break;
                        }
                        *dst = *p;
                        --n;
                        --max;
                        p++;
                        dst++;
                }

                srcva = va0 + PGSIZE;
        }
        return got_null ? 0 : -1;
}

uint64
vmfault(pagetable_t pagetable, uint64 psz, uint64 va, int read)
{
        char *mem;

        (void)read;

        if (va >= psz)
                return 0;
        va = PGROUNDDOWN(va);
        if (ismapped(pagetable, va))
                return 0;

        mem = kalloc();
        if (mem == 0)
                return 0;
        memset(mem, 0, PGSIZE);

        if (mappages(pagetable, va, PGSIZE, (uint64)(uintptr_t)mem, PTE_PROT_UW) != 0) {
                kfree(mem);
                return 0;
        }
        return (uint64)(uintptr_t)mem;
}

int
ismapped(pagetable_t pagetable, uint64 va)
{
        pte_t *pte = walk(pagetable, va, 0);
        if (pte == 0)
                return 0;
        return (*pte & PTE_V) != 0U ? 1 : 0;
}
