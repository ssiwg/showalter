/*- copyrights; */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/queue.h>
#include <sys/machdep.h>
#include <sys/memlayout.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/proc.h>
#include <sys/defs.h>
#include <sys/elf.h>
#include <sys/vfs.h>
#include <sys/binformt.h>

#ifndef UPERM_W
#define UPERM_W		0
#endif

#ifndef UPERM_RX
#define UPERM_RX	0
#endif

LIST_HEAD(binformt_head, binformt);

static struct binformt_head	binformt_list = LIST_HEAD_INITIALIZER(binformt_list);
static int			binformt_inited;

static int	loadseg(pde_t *, uint64, struct vnode *, uint, uint);
static int	elf_probe(struct vnode *);
static int	elf_load(struct binformt_args *);

static struct binformt elf_binformt = {
	.bf_name = "elf",
	.bf_probe = elf_probe,
	.bf_load = elf_load,
};

void
regbinformt(struct binformt *bf)
{
	struct binformt *cur;

	if (bf == NULL || bf->bf_load == NULL)
		return;

	LIST_FOREACH(cur, &binformt_list, bf_entry) {
		if (cur == bf)
			return;
	}

	LIST_INSERT_HEAD(&binformt_list, bf, bf_entry);
}

int
binformt_flags2perm(int flags)
{
	int perm;

	perm = 0;
	if (flags & 0x1)
		perm |= UPERM_RX;
	if (flags & 0x2)
		perm |= UPERM_W;
	return (perm);
}

static int
elf_probe(struct vnode *vp)
{
	struct elfhdr elf;

	if (VOP_READ(vp, 0, (uint64)&elf, 0, sizeof(elf)) != (int)sizeof(elf))
		return (-1);
	if (elf.magic != ELF_MAGIC)
		return (-1);
	return (0);
}

static int
elf_load(struct binformt_args *args)
{
	struct elfhdr elf;
	struct proghdr ph;
	uint64 sz, sz1;
	int i, off;

	if (VOP_READ(args->vp, 0, (uint64)&elf, 0, sizeof(elf)) !=
	    (int)sizeof(elf))
		return (-1);
	if (elf.magic != ELF_MAGIC)
		return (-1);

	sz = args->sz;
	for (i = 0, off = elf.phoff; i < elf.phnum; i++, off += sizeof(ph)) {
		if (VOP_READ(args->vp, 0, (uint64)&ph, off, sizeof(ph)) !=
		    (int)sizeof(ph))
			return (-1);
		if (ph.type != ELF_PROG_LOAD)
			continue;
		if (ph.memsz < ph.filesz)
			return (-1);
		if (ph.vaddr + ph.memsz < ph.vaddr)
			return (-1);
		if (ph.vaddr % PGSIZE != 0)
			return (-1);

		sz1 = uvmalloc(args->pagetable, sz, ph.vaddr + ph.memsz,
		    binformt_flags2perm(ph.flags));
		if (sz1 == 0)
			return (-1);
		sz = sz1;

		if (loadseg(args->pagetable, ph.vaddr, args->vp, ph.off,
		    ph.filesz) < 0)
			return (-1);
	}

	args->sz = sz;
	args->entry = elf.entry;
	return (0);
}

int
binformt_load_exec(struct vnode *vp, struct proc *p, pagetable_t pagetable,
    uint64 *sz_out, uint64 *entry_out)
{
	struct binformt_args args;
	struct binformt *bf;

	if (!binformt_inited) {
		binformt_inited = 1;
		regbinformt(&elf_binformt);
	}

	LIST_FOREACH(bf, &binformt_list, bf_entry) {
		if (bf->bf_probe != NULL && bf->bf_probe(vp) != 0)
			continue;

		args.vp = vp;
		args.p = p;
		args.pagetable = pagetable;
		args.sz = 0;
		args.entry = 0;

		if (bf->bf_load(&args) < 0)
			return (-1);

		*sz_out = args.sz;
		*entry_out = args.entry;
		return (0);
	}

	return (-1);
}

static int
loadseg(pagetable_t pagetable, uint64 va, struct vnode *vp, uint offset,
    uint sz)
{
	uint64 pa;
	uint i, n;

	for (i = 0; i < sz; i += PGSIZE) {
		pa = walkaddr(pagetable, va + i);
		if (pa == 0)
			panic("loadseg: address should exist");
		if (sz - i < PGSIZE)
			n = sz - i;
		else
			n = PGSIZE;
		if (VOP_READ(vp, 0, pa, offset + i, n) != (int)n)
			return (-1);
	}

	return (0);
}
