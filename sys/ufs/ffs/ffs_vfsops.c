#include <sys/types.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/proc.h>
#include <sys/fs.h>
#include <sys/buf.h>
#include <sys/file.h>
#include <sys/vfs.h>

extern struct inode *iget(uint dev, uint inum);
extern struct inode *ialloc(uint dev, short type);
extern void          iupdate(struct inode *ip);
extern void          ilock(struct inode *ip);
extern void          iunlock(struct inode *ip);
extern void          iput(struct inode *ip);
extern void          itrunc(struct inode *ip);
extern void          stati(struct inode *ip, struct stat *st);
extern int           readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n);
extern int           writei(struct inode *ip, int user_src, uint64 src, uint off, uint n);
extern struct inode *dirlookup(struct inode *dp, char *name, uint *poff);
extern int           dirlink(struct inode *dp, char *name, uint inum);
extern void          fsinit(int dev);

struct ffs_dir_rec {
  uint   d_ino;
  ushort d_reclen;
  uchar  d_type;
  uchar  d_namlen;
  char   d_name[];
};

#define FFS_REC_HDR 8U

static short
ffs_type_to_vtype(short ftype)
{
  switch (ftype) {
    case T_DIR:    return VDIR;
    case T_FILE:   return VREG;
    case T_DEVICE: return VCHR;
    default:       return VNON;
  }
}

static short
vtype_to_ffs_type(short vtype)
{
  switch (vtype) {
    case VDIR: return T_DIR;
    case VREG: return T_FILE;
    case VCHR: return T_DEVICE;
    default:   return 0;
  }
}

static int
ffs_name_is_dot_or_dotdot(const char *name)
{
  if (strncmp(name, ".", DIRSIZ) == 0)
    return 1;
  if (strncmp(name, "..", DIRSIZ) == 0)
    return 1;
  return 0;
}

static int
ffs_rec_is_dot_or_dotdot(const struct ffs_dir_rec *rec)
{
  if (rec->d_namlen == 1 && rec->d_name[0] == '.')
    return 1;
  if (rec->d_namlen == 2 && rec->d_name[0] == '.' && rec->d_name[1] == '.')
    return 1;
  return 0;
}

static int
ffs_dir_isempty(struct inode *dp)
{
  char blk[BSIZE];
  uint blk_off;

  for (blk_off = 0; blk_off < dp->size; blk_off += BSIZE) {
    uint pos = 0;
    int nread = readi(dp, 0, (uint64)blk, blk_off, BSIZE);
    if (nread <= 0)
      break;

    while (pos < (uint)nread) {
      struct ffs_dir_rec *rec = (struct ffs_dir_rec *)(blk + pos);
      if (rec->d_reclen < FFS_REC_HDR + 4 || pos + rec->d_reclen > (uint)nread)
        return 0;
      if (rec->d_ino != 0 && !ffs_rec_is_dot_or_dotdot(rec))
        return 0;
      pos += rec->d_reclen;
    }
  }
  return 1;
}

static void
ffs_sync_vnode_meta(struct vnode *vp, struct inode *ip)
{
  vp->v_type = ffs_type_to_vtype(ip->type);
  vp->v_major = ip->major;
  vp->v_minor = ip->minor;
  vp->v_nlink = ip->nlink;
  vp->v_size = ip->size;
  vp->v_uid = ip->uid;
  vp->v_gid = ip->gid;
  vp->v_valid = 1;
}

static struct vnode *
ffs_wrap_inode(struct mount *mp, struct inode *ip)
{
  struct vnode *vp;

  if (!mp || !ip)
    return 0;

  ilock(ip);
  vp = vget_node(mp, ip->dev, ip->inum, &ffs_vnodeops, ip);
  if (!vp) {
    iunlock(ip);
    iput(ip);
    return 0;
  }

  /* If vget_node returned an existing cached vnode, drop the extra inode ref. */
  if (vp->v_data && vp->v_data != (void *)ip) {
    iunlock(ip);
    iput(ip);
    ip = (struct inode *)vp->v_data;
    ilock(ip);
  }

  ffs_sync_vnode_meta(vp, ip);
  iunlock(ip);
  return vp;
}

static int
ffs_vfs_mount(struct mount *mp, uint dev)
{
  if (!mp)
    return -1;
  fsinit((int)dev);
  mp->mnt_dev = dev;
  return 0;
}

static int
ffs_vfs_unmount(struct mount *mp)
{
  (void)mp;
  return -1;
}

static int
ffs_vfs_root(struct mount *mp, struct vnode **vpp)
{
  struct inode *ip;

  if (!mp || !vpp)
    return -1;
  ip = iget(mp->mnt_dev, ROOTINO);
  if (!ip)
    return -1;
  *vpp = ffs_wrap_inode(mp, ip);
  return *vpp ? 0 : -1;
}

static int
ffs_vfs_sync(struct mount *mp)
{
  (void)mp;
  return 0;
}

static int
ffs_vop_lookup(struct vnode *dvp, const char *name, struct vnode **vpp)
{
  struct inode *dp;
  struct inode *ip;
  char tmp[DIRSIZ + 1];

  if (!dvp || !name || !vpp || !dvp->v_data)
    return -1;

  dp = (struct inode *)dvp->v_data;
  safestrcpy(tmp, name, sizeof(tmp));

  ilock(dp);
  if (dp->type != T_DIR || dp->nlink == 0) {
    iunlock(dp);
    return -1;
  }
  ip = dirlookup(dp, tmp, 0);
  iunlock(dp);
  if (!ip)
    return -1;

  *vpp = ffs_wrap_inode(dvp->v_mount, ip);
  return *vpp ? 0 : -1;
}

static int
ffs_vop_create(struct vnode *dvp, const char *name, short type,
               short major, short minor, struct vnode **vpp)
{
  struct inode *dp;
  struct inode *ip;
  short ftype;
  char tmp[DIRSIZ + 1];

  if (!dvp || !name || !vpp || !dvp->v_data)
    return -1;

  ftype = vtype_to_ffs_type(type);
  if (ftype == 0)
    return -1;

  safestrcpy(tmp, name, sizeof(tmp));
  if (tmp[0] == '\0' || ffs_name_is_dot_or_dotdot(tmp))
    return -1;

  dp = (struct inode *)dvp->v_data;
  ilock(dp);
  if (dp->type != T_DIR || dp->nlink == 0) {
    iunlock(dp);
    return -1;
  }
  if (dirlookup(dp, tmp, 0) != 0) {
    iunlock(dp);
    return -1;
  }
  iunlock(dp);

  ip = ialloc(dp->dev, ftype);
  if (!ip)
    return -1;

  ilock(ip);
  ip->major = major;
  ip->minor = minor;
  ip->nlink = 1;
  iupdate(ip);
  iunlock(ip);

  ilock(dp);
  if (ftype == T_DIR) {
    if (dirlink(ip, ".", ip->inum) < 0 || dirlink(ip, "..", dp->inum) < 0) {
      iunlock(dp);
      ilock(ip);
      ip->nlink = 0;
      iupdate(ip);
      iunlock(ip);
      iput(ip);
      return -1;
    }
    dp->nlink++;
    iupdate(dp);
  }
  if (dirlink(dp, tmp, ip->inum) < 0) {
    if (ftype == T_DIR) {
      dp->nlink--;
      iupdate(dp);
    }
    iunlock(dp);
    ilock(ip);
    ip->nlink = 0;
    iupdate(ip);
    iunlock(ip);
    iput(ip);
    return -1;
  }
  ffs_sync_vnode_meta(dvp, dp);
  iunlock(dp);

  *vpp = ffs_wrap_inode(dvp->v_mount, ip);
  return *vpp ? 0 : -1;
}

static int
ffs_vop_read(struct vnode *vp, int user_dst, uint64 dst, uint off, uint n)
{
  struct inode *ip;
  int r;

  if (!vp || !vp->v_data)
    return -1;

  ip = (struct inode *)vp->v_data;
  ilock(ip);
  r = readi(ip, user_dst, dst, off, n);
  vp->v_size = ip->size;
  iunlock(ip);
  return r;
}

static int
ffs_vop_write(struct vnode *vp, int user_src, uint64 src, uint off, uint n)
{
  struct inode *ip;
  int w;

  if (!vp || !vp->v_data)
    return -1;

  ip = (struct inode *)vp->v_data;
  ilock(ip);
  w = writei(ip, user_src, src, off, n);
  vp->v_size = ip->size;
  iunlock(ip);
  return w;
}

static int
ffs_vop_getattr(struct vnode *vp, struct stat *st)
{
  struct inode *ip;

  if (!vp || !st || !vp->v_data)
    return -1;

  ip = (struct inode *)vp->v_data;
  ilock(ip);
  stati(ip, st);
  iunlock(ip);
  return 0;
}

static int
ffs_vop_link(struct vnode *dvp, const char *name, struct vnode *vp)
{
  struct inode *dp;
  struct inode *ip;
  char tmp[DIRSIZ + 1];
  int r = -1;

  if (!dvp || !vp || !name || !dvp->v_data || !vp->v_data)
    return -1;

  safestrcpy(tmp, name, sizeof(tmp));
  if (tmp[0] == '\0' || ffs_name_is_dot_or_dotdot(tmp))
    return -1;

  dp = (struct inode *)dvp->v_data;
  ip = (struct inode *)vp->v_data;

  ilock(ip);
  if (ip->type == T_DIR || ip->nlink == 0 || ip->nlink >= NLINK_MAX) {
    iunlock(ip);
    return -1;
  }
  ip->nlink++;
  iupdate(ip);
  vp->v_nlink = ip->nlink;
  iunlock(ip);

  ilock(dp);
  if (dp->type != T_DIR || dp->nlink == 0) {
    iunlock(dp);
    goto rollback;
  }
  r = dirlink(dp, tmp, ip->inum);
  ffs_sync_vnode_meta(dvp, dp);
  iunlock(dp);

  if (r < 0)
    goto rollback;

  return 0;

rollback:
  ilock(ip);
  if (ip->nlink > 0) {
    ip->nlink--;
    iupdate(ip);
    vp->v_nlink = ip->nlink;
  }
  iunlock(ip);
  return -1;
}

static int
ffs_vop_remove(struct vnode *dvp, const char *name)
{
  struct inode *dp;
  struct inode *ip;
  uint off = 0;
  char tmp[DIRSIZ + 1];

  if (!dvp || !name || !dvp->v_data)
    return -1;

  safestrcpy(tmp, name, sizeof(tmp));
  if (tmp[0] == '\0' || ffs_name_is_dot_or_dotdot(tmp))
    return -1;

  dp = (struct inode *)dvp->v_data;
  ilock(dp);
  if (dp->type != T_DIR || dp->nlink == 0) {
    iunlock(dp);
    return -1;
  }

  ip = dirlookup(dp, tmp, &off);
  if (!ip) {
    iunlock(dp);
    return -1;
  }

  /* Never allow removing the root directory or self. */
  if (ip == dp || (ip->dev == ROOTDEV && ip->inum == ROOTINO)) {
    iunlock(dp);
    iput(ip);
    return -1;
  }

  ilock(ip);
  if (ip->nlink < 1) {
    iunlock(ip);
    iunlock(dp);
    iput(ip);
    return -1;
  }

  if (ip->type == T_DIR) {
    if (!ffs_dir_isempty(ip)) {
      iunlock(ip);
      iunlock(dp);
      iput(ip);
      return -1;
    }
    ip->nlink = 0;
    iupdate(ip);
    if (dp->nlink > 1) {
      dp->nlink--;
      iupdate(dp);
    }
  } else {
    ip->nlink--;
    iupdate(ip);
  }

  {
    uint blk_off = (off / BSIZE) * BSIZE;
    uint in_blk = off % BSIZE;
    char blk[BSIZE];
    int nread = readi(dp, 0, (uint64)blk, blk_off, BSIZE);

    if (nread < (int)(in_blk + FFS_REC_HDR)) {
      iunlock(ip);
      iunlock(dp);
      iput(ip);
      return -1;
    }

    struct ffs_dir_rec *rec = (struct ffs_dir_rec *)(blk + in_blk);
    rec->d_ino = 0;
    if (writei(dp, 0, (uint64)blk, blk_off, (uint)nread) != nread) {
      iunlock(ip);
      iunlock(dp);
      iput(ip);
      return -1;
    }
  }

  ffs_sync_vnode_meta(dvp, dp);
  iunlock(ip);
  iunlock(dp);
  iput(ip);
  return 0;
}

static int
ffs_vop_trunc(struct vnode *vp, uint len)
{
  struct inode *ip;

  if (!vp || !vp->v_data)
    return -1;

  ip = (struct inode *)vp->v_data;
  ilock(ip);
  if (len == 0) {
    itrunc(ip);
    vp->v_size = ip->size;
  }
  iunlock(ip);
  return 0;
}

static int
ffs_vop_inactive(struct vnode *vp)
{
  struct inode *ip;

  if (!vp)
    return 0;

  ip = (struct inode *)vp->v_data;
  if (ip) {
    ilock(ip);
    if (ip->nlink == 0)
      itrunc(ip);
    iunlock(ip);
    iput(ip);
    vp->v_data = 0;
    vp->v_valid = 0;
  }
  return 0;
}

const struct vfsops ffs_vfsops = {
  .vfs_mount = ffs_vfs_mount,
  .vfs_unmount = ffs_vfs_unmount,
  .vfs_root = ffs_vfs_root,
  .vfs_statfs = 0,
  .vfs_sync = ffs_vfs_sync,
};

const struct vnodeops ffs_vnodeops = {
  .vop_lookup = ffs_vop_lookup,
  .vop_create = ffs_vop_create,
  .vop_read = ffs_vop_read,
  .vop_write = ffs_vop_write,
  .vop_getattr = ffs_vop_getattr,
  .vop_link = ffs_vop_link,
  .vop_remove = ffs_vop_remove,
  .vop_trunc = ffs_vop_trunc,
  .vop_inactive = ffs_vop_inactive,
  .vop_reclaim = 0,
};
