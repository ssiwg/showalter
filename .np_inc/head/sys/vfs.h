#ifndef _SYS_VFS_H_
#define _SYS_VFS_H_

#include <sys/types.h>
#include <sys/sleeplock.h>

#ifndef MAX_MOUNTS
#define MAX_MOUNTS 8
#endif

#ifndef MAX_VNODES
#define MAX_VNODES 128
#endif

enum vtype {
	VNON = 0,
	VREG = 1,
	VDIR = 2,
	VBLK = 3,
	VCHR = 4,
	VLNK = 5,
	VSOCK = 6,
	VFIFO = 7
};

struct mount;
struct vnode;
struct stat;
struct statfs;

struct vfsops {
	int (*vfs_mount)(struct mount * mp, uint dev);
	int (*vfs_root)(struct mount * mp, struct vnode ** vpp);
	int (*vfs_unmount)(struct mount * mp);
	int (*vfs_statfs)(struct mount * mp, struct statfs * sbp);
	int (*vfs_sync)(struct mount * mp);
};

struct vnodeops {
	int (*vop_lookup)(struct vnode * dvp, const char *name,
			  struct vnode ** vpp);
	int (*vop_create)(struct vnode * dvp, const char *name, short type,
			  short major, short minor, struct vnode ** vpp);
	int (*vop_read)(struct vnode * vp, int user_dst, uint64 dst, uint off,
			uint n);
	int (*vop_write)(struct vnode * vp, int user_src, uint64 src, uint off,
			 uint n);
	int (*vop_getattr)(struct vnode * vp, struct stat * st);
	int (*vop_link)(struct vnode * dvp, const char *name,
			struct vnode * vp);
	int (*vop_remove)(struct vnode * dvp, const char *name);
	int (*vop_trunc)(struct vnode * vp, uint len);
	int (*vop_inactive)(struct vnode * vp);
	int (*vop_reclaim)(struct vnode * vp);
};

struct mount {
	int mnt_used;
	uint mnt_dev;
	struct vnode *mnt_vnodecovered;
	struct vnode *mnt_rootvnode;
	const struct vfsops *mnt_op;
	void *mnt_data;
};

struct vnode {
	struct sleeplock v_lock;
	uint v_dev;
	uint v_ino;
	enum vtype v_type;
	short v_major;
	short v_minor;
	short v_nlink;
	uint v_size;
	uint v_uid;
	uint v_gid;
	int v_usecount;
	int v_valid;
	struct mount *v_mount;
	struct mount *v_mountedhere;
	const struct vnodeops *v_op;
	void *v_data;
};

extern const struct vfsops ffs_vfsops;
extern const struct vnodeops ffs_vnodeops;

void vfs_init(void);
struct vnode *vget_node(struct mount *mp, uint dev, uint ino,
			const struct vnodeops *ops, void *fs_data);
void vref(struct vnode *vp);
void vrele(struct vnode *vp);
void vput(struct vnode *vp);
int vfs_mount_root(uint dev, const struct vfsops *vfsops);
int vfs_mount_at(uint dev, const char *path, const struct vfsops *vfsops);
int vfs_lookup_path(const char *path, int nameiparent, char *name,
		    struct vnode **vpp);

int VOP_LOOKUP(struct vnode *dvp, const char *name, struct vnode **vpp);
int VOP_CREATE(struct vnode *dvp, const char *name, short type,
	       short major, short minor, struct vnode **vpp);
int VOP_READ(struct vnode *vp, int user_dst, uint64 dst, uint off, uint n);
int VOP_WRITE(struct vnode *vp, int user_src, uint64 src, uint off, uint n);
int VOP_GETATTR(struct vnode *vp, struct stat *st);
int VOP_LINK(struct vnode *dvp, const char *name, struct vnode *vp);
int VOP_REMOVE(struct vnode *dvp, const char *name);
int VOP_TRUNC(struct vnode *vp, uint len);
int VOP_INACTIVE(struct vnode *vp);

#endif				/* _SYS_VFS_H_ */
