/* Physical memory allocator for VAX 512-byte hardware pages. */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/spinlock.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <hal.h>

void freerange(void *pa_start, void *pa_end);

extern char end[];

struct run {
        struct run *next;
};

struct {
        struct spinlock lock;
        struct run *freelist;
} kmem;

void
kinit(void)
{
        initlock(&kmem.lock, "kmem");
        freerange(end, (void *)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
        char *p = (char *)PGROUNDUP((uint32)(uintptr_t)pa_start);
        for (; p + PGSIZE <= (char *)(uintptr_t)pa_end; p += PGSIZE)
                kfree(p);
}

void
kfree(void *pa)
{
        struct run *r;
        uint32 addr = (uint32)(uintptr_t)pa;

        if ((addr % PGSIZE) != 0U || pa == 0 ||
            (char *)pa < end || addr >= (uint32)PHYSTOP)
                panic("kfree");

        memset(pa, 1, PGSIZE);

        r = (struct run *)pa;

        acquire(&kmem.lock);
        r->next = kmem.freelist;
        kmem.freelist = r;
        release(&kmem.lock);
}

void *
kalloc(void)
{
        struct run *r;

        acquire(&kmem.lock);
        r = kmem.freelist;
        if (r)
                kmem.freelist = r->next;
        release(&kmem.lock);

        if (r)
                memset((char *)r, 5, PGSIZE);
        return (void *)r;
}
