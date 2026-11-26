/*
 * Copyright (c) project contributors. All rights reserved.
 */

#ifndef _SYS_BINFORMT_H_
#define	_SYS_BINFORMT_H_

#include <sys/types.h>
#include <sys/param.h>
#include <sys/queue.h>
#include <sys/elf.h>

struct vnode;
struct proc;

struct binformt_args {
	struct vnode *vp;
	struct proc *p;
	pagetable_t pagetable;
	uint64 sz;
	uint64 entry;
};

struct binformt {
	const char *bf_name;
	int (*bf_probe)(struct vnode *);
	int (*bf_load)(struct binformt_args *);
	 LIST_ENTRY(binformt) bf_entry;
};

void regbinformt(struct binformt *);
int binformt_flags2perm(int);
int binformt_load_exec(struct vnode *, struct proc *, pagetable_t,
		       uint64 *, uint64 *);

#endif				/* !_SYS_BINFORMT_H_ */
