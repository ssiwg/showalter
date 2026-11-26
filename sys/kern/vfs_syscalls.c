#include <sys/types.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/proc.h>
#include <sys/fs.h>
#include <sys/vfs.h>

static struct {
  struct spinlock lock;
  struct mount mounts[MAX_MOUNTS];
  struct vnode vnodes[MAX_VNODES];
  struct mount *root_mount;
} vfs_state;

void
vfs_init(void)
{
  initlock(&vfs_state.lock, "vfs");
  for (int i = 0; i < MAX_MOUNTS; i++) {
    vfs_state.mounts[i].mnt_used = 0;
  }
  for (int i = 0; i < MAX_VNODES; i++) {
    vfs_state.vnodes[i].v_usecount = 0;
    vfs_state.vnodes[i].v_mountedhere = 0;
    initsleeplock(&vfs_state.vnodes[i].v_lock, "vnode");
  }
  vfs_state.root_mount = 0;
}

struct vnode *
vget_node(struct mount *mp, uint dev, uint ino,
          const struct vnodeops *ops, void *fs_data)
{
  struct vnode *vp, *empty = 0;

  acquire(&vfs_state.lock);
  for (int i = 0; i < MAX_VNODES; i++) {
    vp = &vfs_state.vnodes[i];
    if (vp->v_usecount > 0 && vp->v_dev == dev && vp->v_ino == ino) {
      vp->v_usecount++;
      release(&vfs_state.lock);
      return vp;
    }
    if (!empty && vp->v_usecount == 0 && vp->v_mountedhere == 0)
      empty = vp;
  }
  if (!empty) {
    release(&vfs_state.lock);
    panic("vget_node: no vnodes");
  }

  empty->v_dev = dev;
  empty->v_ino = ino;
  empty->v_type = VNON;
  empty->v_major = 0;
  empty->v_minor = 0;
  empty->v_nlink = 0;
  empty->v_size = 0;
  empty->v_uid = 0;
  empty->v_gid = 0;
  empty->v_usecount = 1;
  empty->v_valid = 0;
  empty->v_mount = mp;
  empty->v_mountedhere = 0;
  empty->v_op = ops;
  empty->v_data = fs_data;
  release(&vfs_state.lock);
  return empty;
}

void
vref(struct vnode *vp)
{
  if (!vp)
    return;
  acquire(&vfs_state.lock);
  vp->v_usecount++;
  release(&vfs_state.lock);
}

void
vrele(struct vnode *vp)
{
  int inactive = 0;

  if (!vp)
    return;

  acquire(&vfs_state.lock);
  vp->v_usecount--;
  if (vp->v_usecount == 0 && vp->v_nlink == 0)
    inactive = 1;
  release(&vfs_state.lock);

  if (inactive && vp->v_op && vp->v_op->vop_inactive) {
    acquiresleep(&vp->v_lock);
    vp->v_op->vop_inactive(vp);
    releasesleep(&vp->v_lock);
  }
}

void
vput(struct vnode *vp)
{
  if (!vp)
    return;
  if (holdingsleep(&vp->v_lock))
    releasesleep(&vp->v_lock);
  vrele(vp);
}

int
vfs_mount_root(uint dev, const struct vfsops *vfsops)
{
  struct mount *mp = 0;

  acquire(&vfs_state.lock);
  for (int i = 0; i < MAX_MOUNTS; i++) {
    if (!vfs_state.mounts[i].mnt_used) {
      mp = &vfs_state.mounts[i];
      memset(mp, 0, sizeof(*mp));
      mp->mnt_used = 1;
      mp->mnt_dev = dev;
      mp->mnt_op = vfsops;
      vfs_state.root_mount = mp;
      break;
    }
  }
  release(&vfs_state.lock);

  if (!mp)
    return -1;
  if (mp->mnt_op->vfs_mount(mp, dev) < 0) {
    mp->mnt_used = 0;
    vfs_state.root_mount = 0;
    return -1;
  }
  return mp->mnt_op->vfs_root(mp, &mp->mnt_rootvnode);
}

int
vfs_mount_at(uint dev, const char *path, const struct vfsops *vfsops)
{
  struct vnode *cvp = 0;
  struct mount *mp = 0;

  if (vfs_lookup_path(path, 0, 0, &cvp) < 0 || !cvp)
    return -1;

  acquire(&vfs_state.lock);
  if (cvp->v_mountedhere != 0) {
    release(&vfs_state.lock);
    vrele(cvp);
    return -1;
  }
  for (int i = 0; i < MAX_MOUNTS; i++) {
    if (!vfs_state.mounts[i].mnt_used) {
      mp = &vfs_state.mounts[i];
      memset(mp, 0, sizeof(*mp));
      mp->mnt_used = 1;
      mp->mnt_dev = dev;
      mp->mnt_vnodecovered = cvp;
      mp->mnt_op = vfsops;
      cvp->v_mountedhere = mp;
      break;
    }
  }
  release(&vfs_state.lock);

  if (!mp) {
    vrele(cvp);
    return -1;
  }
  if (mp->mnt_op->vfs_mount(mp, dev) < 0 ||
      mp->mnt_op->vfs_root(mp, &mp->mnt_rootvnode) < 0) {
    cvp->v_mountedhere = 0;
    mp->mnt_used = 0;
    vrele(cvp);
    return -1;
  }
  return 0;
}

static const char *
vfs_skipelem(const char *path, char *name)
{
  int len = 0;

  while (*path == '/')
    path++;
  if (*path == '\0')
    return 0;

  const char *s = path;
  while (*path != '/' && *path != '\0')
    path++;
  len = (int)(path - s);
  if (len >= DIRSIZ)
    len = DIRSIZ - 1;
  memmove(name, s, len);
  name[len] = '\0';

  while (*path == '/')
    path++;
  return path;
}

static struct vnode *
vfs_cross_mount(struct vnode *vp)
{
  while (vp && vp->v_mountedhere != 0) {
    struct mount *mp = vp->v_mountedhere;
    struct vnode *root = 0;
    if (!mp->mnt_op || !mp->mnt_op->vfs_root || mp->mnt_op->vfs_root(mp, &root) < 0 || !root)
      break;
    vrele(vp);
    vp = root;
  }
  return vp;
}

int
vfs_lookup_path(const char *path, int nameiparent, char *name, struct vnode **vpp)
{
  struct vnode *vp = 0, *next = 0;
  char elem[DIRSIZ];
  const char *p = path;

  if (!path || *path == '\0' || !vpp)
    return -1;

  if (*p == '/') {
    if (!vfs_state.root_mount || !vfs_state.root_mount->mnt_rootvnode)
      return -1;
    vp = vfs_state.root_mount->mnt_rootvnode;
    vref(vp);
  } else {
    struct proc *pr = myproc();
    if (!pr || !pr->cwd)
      return -1;
    vp = (struct vnode *)pr->cwd;
    vref(vp);
  }

  vp = vfs_cross_mount(vp);

  while ((p = vfs_skipelem(p, elem)) != 0) {
    acquiresleep(&vp->v_lock);
    if (vp->v_type != VDIR || vp->v_nlink == 0) {
      vput(vp);
      return -1;
    }
    if (nameiparent && *p == '\0') {
      releasesleep(&vp->v_lock);
      if (name)
        memmove(name, elem, DIRSIZ);
      *vpp = vp;
      return 0;
    }
    if (VOP_LOOKUP(vp, elem, &next) < 0 || !next) {
      vput(vp);
      return -1;
    }
    vput(vp);
    vp = vfs_cross_mount(next);
  }

  if (nameiparent) {
    vrele(vp);
    return -1;
  }

  *vpp = vp;
  return 0;
}

int VOP_LOOKUP(struct vnode *dvp, const char *name, struct vnode **vpp) {
  return dvp->v_op->vop_lookup(dvp, name, vpp);
}
int VOP_CREATE(struct vnode *dvp, const char *name, short type,
               short major, short minor, struct vnode **vpp) {
  return dvp->v_op->vop_create(dvp, name, type, major, minor, vpp);
}
int VOP_READ(struct vnode *vp, int user_dst, uint64 dst, uint off, uint n) {
  return vp->v_op->vop_read(vp, user_dst, dst, off, n);
}
int VOP_WRITE(struct vnode *vp, int user_src, uint64 src, uint off, uint n) {
  return vp->v_op->vop_write(vp, user_src, src, off, n);
}
int VOP_GETATTR(struct vnode *vp, struct stat *st) {
  return vp->v_op->vop_getattr(vp, st);
}
int VOP_LINK(struct vnode *dvp, const char *name, struct vnode *vp) {
  return dvp->v_op->vop_link(dvp, name, vp);
}
int VOP_REMOVE(struct vnode *dvp, const char *name) {
  return dvp->v_op->vop_remove(dvp, name);
}
int VOP_TRUNC(struct vnode *vp, uint len) {
  return vp->v_op->vop_trunc(vp, len);
}
int VOP_INACTIVE(struct vnode *vp) {
  return vp->v_op->vop_inactive ? vp->v_op->vop_inactive(vp) : 0;
}
