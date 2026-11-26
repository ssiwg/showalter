#ifndef _SYS_FILE_H_
#define _SYS_FILE_H_

#include <sys/types.h>
#include <sys/param.h>

struct pipe;
struct vnode;
struct inode;

#ifndef CONSOLE
#define CONSOLE 1
#endif

enum fd_type {
	FD_NONE = 0,
	FD_PIPE,
	FD_INODE,
	FD_DEVICE
};

struct file {
	enum fd_type st_type;
	int ref;
	char readable;
	char writable;
	struct pipe *pipe;
	struct vnode *vp;
	struct inode *ip;
	uint off;
	short major;
};

struct devsw {
	int (*read)(int, uint64, int);
	int (*write)(int, uint64, int);
};

extern struct devsw devsw[NDEV];

#endif				/* _SYS_FILE_H_ */
