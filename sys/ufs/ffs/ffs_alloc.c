// File system implementation.  Five layers:
//   + Blocks: allocator for raw disk blocks.
//   + Log: crash recovery for multi-step updates.
//   + Files: inode allocator, reading, writing, metadata.
//   + Directories: inode with special contents (list of other inodes!)
//   + Names: paths like /usr/rtm/xv6/fs.c for convenient naming.
//
// This file contains the low-level file system manipulation
// routines.  The (higher-level) system call implementations
// are in sysfile.c.

#include <sys/types.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/spinlock.h>
#include <sys/proc.h>
#include <sys/sleeplock.h>
#include <sys/fs.h>
#include <sys/buf.h>
#include <sys/file.h>
#include <sys/systm.h>

#define min(a, b) ((a) < (b) ? (a) : (b))
#define ADDR_SLOTS (UFS_NDADDR + UFS_NIADDR)
#define MAX_EXTRA_SLABS 32
#define INODES_PER_PAGE (PGSIZE / sizeof(struct inode))

struct ufs_dir_rec {
  uint   d_ino;
  ushort d_reclen;
  uchar  d_type;
  uchar  d_namlen;
  char   d_name[];
};

#define UFS_REC_HDR 8U
#define UFS_REC_ALIGN 4U

static ushort
ufs_calc_reclen(uint namlen)
{
  uint raw = UFS_REC_HDR + namlen + 1;
  return (ushort)((raw + (UFS_REC_ALIGN - 1)) & ~(UFS_REC_ALIGN - 1));
}

static uint
fs_now_sec(void)
{
  struct timeval tv;
  ktime_get_timeval(&tv);
  return (tv.tv_sec > 0) ? (uint)tv.tv_sec : 0;
}

struct superblock sb;

static void
readsb(int dev, struct superblock *sb)
{
  struct buf *bp;

  bp = bread(dev, 1);
  memmove(sb, bp->data, sizeof(*sb));
  brelse(bp);
}

void
fsinit(int dev)
{
  readsb(dev, &sb);
  if (sb.magic != FSMAGIC)
    panic("invalid file system");
  initlog(dev, &sb);
  ireclaim(dev);
}

static void
bzero(int dev, int bno)
{
  struct buf *bp;

  bp = bread(dev, bno);
  memset(bp->data, 0, BSIZE);
  log_write(bp);
  brelse(bp);
}

static uint
balloc(uint dev)
{
  int b, bi, m;
  struct buf *bp;

  bp = 0;
  for (b = 0; b < sb.st_size; b += BPB) {
    bp = bread(dev, BBLOCK(b, sb));
    for (bi = 0; bi < BPB && b + bi < sb.st_size; bi++) {
      m = 1 << (bi % 8);
      if ((bp->data[bi / 8] & m) == 0) {
        bp->data[bi / 8] |= m;
        log_write(bp);
        brelse(bp);
        bzero(dev, b + bi);
        return b + bi;
      }
    }
    brelse(bp);
  }
  printf("balloc: out of blocks\n");
  return 0;
}

static void
bfree(int dev, uint b)
{
  struct buf *bp;
  int bi, m;

  bp = bread(dev, BBLOCK(b, sb));
  bi = b % BPB;
  m = 1 << (bi % 8);
  if ((bp->data[bi / 8] & m) == 0)
    panic("freeing free block");
  bp->data[bi / 8] &= ~m;
  log_write(bp);
  brelse(bp);
}

struct {
  struct spinlock lock;
  struct inode inode[NINODE];
  struct inode *extra_slabs[MAX_EXTRA_SLABS];
  int nextra;
} itable;

static struct inode *
itable_slot(int idx)
{
  if (idx < NINODE)
    return &itable.inode[idx];

  idx -= NINODE;
  int slab = idx / INODES_PER_PAGE;
  int off = idx % INODES_PER_PAGE;
  if (slab >= itable.nextra || itable.extra_slabs[slab] == 0)
    return 0;
  return &itable.extra_slabs[slab][off];
}

static int
itable_capacity(void)
{
  return NINODE + itable.nextra * INODES_PER_PAGE;
}

void
iinit()
{
  int i = 0;

  initlock(&itable.lock, "itable");
  itable.nextra = 0;
  for (i = 0; i < NINODE; i++) {
    initsleeplock(&itable.inode[i].lock, "inode");
  }
}

struct inode *iget(uint dev, uint inum);

struct inode *
ialloc(uint dev, short type)
{
  int inum;
  struct buf *bp;
  struct dinode *dip;

  for (inum = 1; inum < sb.ninodes; inum++) {
    bp = bread(dev, IBLOCK(inum, sb));
    dip = (struct dinode *)bp->data + inum % IPB;
    if (dip->st_mode == 0) {
      uint now = fs_now_sec();
      memset(dip, 0, sizeof(*dip));
      dip->st_mode = type;
      dip->st_atime = now;
      dip->st_mtime = now;
      dip->st_ctime = now;
      log_write(bp);
      brelse(bp);
      struct inode *ip = iget(dev, inum);
      if (ip) {
        ip->atime = now;
        ip->mtime = now;
        ip->ctime = now;
      }
      return ip;
    }
    brelse(bp);
  }
  printf("ialloc: no inodes\n");
  return 0;
}

void
iupdate(struct inode *ip)
{
  struct buf *bp;
  struct dinode *dip;

  bp = bread(ip->dev, IBLOCK(ip->inum, sb));
  dip = (struct dinode *)bp->data + ip->inum % IPB;
  dip->st_mode = ip->type;
  dip->major = ip->major;
  dip->minor = ip->minor;
  dip->st_nlink = ip->nlink;
  dip->st_size = ip->size;
  dip->st_uid = ip->uid;
  dip->st_gid = ip->gid;
  dip->st_atime = ip->atime;
  dip->st_mtime = ip->mtime;
  dip->st_ctime = ip->ctime;
  memmove(dip->addrs, ip->addrs, sizeof(uint) * ADDR_SLOTS);
  log_write(bp);
  brelse(bp);
}

struct inode *
iget(uint dev, uint inum)
{
  struct inode *ip, *empty;
  int i, cap;

  acquire(&itable.lock);

  empty = 0;
  cap = itable_capacity();
  for (i = 0; i < cap; i++) {
    ip = itable_slot(i);
    if (!ip)
      continue;
    if (ip->ref > 0 && ip->dev == dev && ip->inum == inum) {
      ip->ref++;
      release(&itable.lock);
      return ip;
    }
    if (empty == 0 && ip->ref == 0)
      empty = ip;
  }

  if (empty == 0 && itable.nextra < MAX_EXTRA_SLABS) {
    struct inode *slab = (struct inode *)kalloc();
    if (slab != 0) {
      int j;
      memset(slab, 0, PGSIZE);
      for (j = 0; j < (int)INODES_PER_PAGE; j++)
        initsleeplock(&slab[j].lock, "inode");
      itable.extra_slabs[itable.nextra++] = slab;
      empty = &slab[0];
    }
  }

  if (empty == 0)
    panic("iget: no inodes");

  ip = empty;
  ip->dev = dev;
  ip->inum = inum;
  ip->ref = 1;
  ip->valid = 0;
  release(&itable.lock);

  return ip;
}

struct inode *
idup(struct inode *ip)
{
  acquire(&itable.lock);
  ip->ref++;
  release(&itable.lock);
  return ip;
}

void
ilock(struct inode *ip)
{
  struct buf *bp;
  struct dinode *dip;

  if (ip == 0 || ip->ref < 1)
    panic("ilock");

  acquiresleep(&ip->lock);

  if (ip->valid == 0) {
    bp = bread(ip->dev, IBLOCK(ip->inum, sb));
    dip = (struct dinode *)bp->data + ip->inum % IPB;
    ip->type = dip->st_mode;
    ip->major = dip->major;
    ip->minor = dip->minor;
    ip->nlink = dip->st_nlink;
    ip->size = dip->st_size;
    ip->uid = dip->st_uid;
    ip->gid = dip->st_gid;
    ip->atime = dip->st_atime;
    ip->mtime = dip->st_mtime;
    ip->ctime = dip->st_ctime;
    memmove(ip->addrs, dip->addrs, sizeof(uint) * ADDR_SLOTS);
    brelse(bp);
    ip->valid = 1;
    if (ip->type == 0)
      panic("ilock: no type");
  }
}

void
iunlock(struct inode *ip)
{
  if (ip == 0 || !holdingsleep(&ip->lock) || ip->ref < 1)
    panic("iunlock");

  releasesleep(&ip->lock);
}

static void
ifree(uint dev, uint inum)
{
  struct buf *bp = bread(dev, IBLOCK(inum, sb));
  struct dinode *dip = (struct dinode *)bp->data + inum % IPB;
  dip->st_mode = 0;
  log_write(bp);
  brelse(bp);
}

void
iput(struct inode *ip)
{
  acquire(&itable.lock);

  int last = (ip->ref == 1 && ip->valid && ip->nlink == 0);
  uint dev = ip->dev, inum = ip->inum;

  if (last) {
    acquiresleep(&ip->lock);
    release(&itable.lock);

    itrunc(ip);
    ip->valid = 0;

    releasesleep(&ip->lock);

    acquire(&itable.lock);
  }

  ip->ref--;
  release(&itable.lock);

  if (last)
    ifree(dev, inum);
}

void
iunlockput(struct inode *ip)
{
  iunlock(ip);
  iput(ip);
}

void
ireclaim(int dev)
{
  for (int inum = 1; inum < sb.ninodes; inum++) {
    struct inode *ip = 0;
    struct buf *bp = bread(dev, IBLOCK(inum, sb));
    struct dinode *dip = (struct dinode *)bp->data + inum % IPB;
    if (dip->st_mode != 0 && dip->st_nlink == 0) {
      printf("ireclaim: orphaned inode %d\n", inum);
      ip = iget(dev, inum);
    }
    brelse(bp);
    if (ip) {
      begin_op();
      ilock(ip);
      iunlock(ip);
      iput(ip);
      end_op();
    }
  }
}

static uint
bmap(struct inode *ip, uint bn)
{
  uint addr, *a;
  struct buf *bp;
  uint ptrs_per_blk = BSIZE / sizeof(uint);

  if (bn < NDIRECT) {
    if ((addr = ip->addrs[bn]) == 0) {
      addr = balloc(ip->dev);
      if (addr == 0)
        return 0;
      ip->addrs[bn] = addr;
    }
    return addr;
  }
  bn -= NDIRECT;

  if (bn < NINDIRECT) {
    if ((addr = ip->addrs[NDIRECT]) == 0) {
      addr = balloc(ip->dev);
      if (addr == 0)
        return 0;
      ip->addrs[NDIRECT] = addr;
    }
    bp = bread(ip->dev, addr);
    a = (uint *)bp->data;
    if ((addr = a[bn]) == 0) {
      addr = balloc(ip->dev);
      if (addr) {
        a[bn] = addr;
        log_write(bp);
      }
    }
    brelse(bp);
    return addr;
  }
  bn -= NINDIRECT;

  if (bn < NDINDIRECT && DBL_INDIRECT_SLOT < ADDR_SLOTS) {
    uint idx1 = bn / ptrs_per_blk;
    uint idx2 = bn % ptrs_per_blk;
    uint l1_addr, l2_addr;
    struct buf *bp1, *bp2;
    uint *a1, *a2;

    if ((l1_addr = ip->addrs[DBL_INDIRECT_SLOT]) == 0) {
      l1_addr = balloc(ip->dev);
      if (l1_addr == 0)
        return 0;
      ip->addrs[DBL_INDIRECT_SLOT] = l1_addr;
    }

    bp1 = bread(ip->dev, l1_addr);
    a1 = (uint *)bp1->data;
    if ((l2_addr = a1[idx1]) == 0) {
      l2_addr = balloc(ip->dev);
      if (l2_addr == 0) {
        brelse(bp1);
        return 0;
      }
      a1[idx1] = l2_addr;
      log_write(bp1);
    }
    brelse(bp1);

    bp2 = bread(ip->dev, l2_addr);
    a2 = (uint *)bp2->data;
    if ((addr = a2[idx2]) == 0) {
      addr = balloc(ip->dev);
      if (addr) {
        a2[idx2] = addr;
        log_write(bp2);
      }
    }
    brelse(bp2);
    return addr;
  }
  bn -= NDINDIRECT;

  if (bn < NTINDIRECT && TPL_INDIRECT_SLOT < ADDR_SLOTS) {
    uint idx1 = bn / NDINDIRECT;
    uint rem1 = bn % NDINDIRECT;
    uint idx2 = rem1 / ptrs_per_blk;
    uint idx3 = rem1 % ptrs_per_blk;
    uint l1_addr, l2_addr, l3_addr;
    struct buf *bp1, *bp2, *bp3;
    uint *a1, *a2, *a3;

    if ((l1_addr = ip->addrs[TPL_INDIRECT_SLOT]) == 0) {
      l1_addr = balloc(ip->dev);
      if (l1_addr == 0)
        return 0;
      ip->addrs[TPL_INDIRECT_SLOT] = l1_addr;
    }

    bp1 = bread(ip->dev, l1_addr);
    a1 = (uint *)bp1->data;
    if ((l2_addr = a1[idx1]) == 0) {
      l2_addr = balloc(ip->dev);
      if (l2_addr == 0) {
        brelse(bp1);
        return 0;
      }
      a1[idx1] = l2_addr;
      log_write(bp1);
    }
    brelse(bp1);

    bp2 = bread(ip->dev, l2_addr);
    a2 = (uint *)bp2->data;
    if ((l3_addr = a2[idx2]) == 0) {
      l3_addr = balloc(ip->dev);
      if (l3_addr == 0) {
        brelse(bp2);
        return 0;
      }
      a2[idx2] = l3_addr;
      log_write(bp2);
    }
    brelse(bp2);

    bp3 = bread(ip->dev, l3_addr);
    a3 = (uint *)bp3->data;
    if ((addr = a3[idx3]) == 0) {
      addr = balloc(ip->dev);
      if (addr) {
        a3[idx3] = addr;
        log_write(bp3);
      }
    }
    brelse(bp3);
    return addr;
  }

  panic("bmap: out of range");
}

void
itrunc(struct inode *ip)
{
  int i, j;
  struct buf *bp;
  uint *a;
  uint ptrs_per_blk = BSIZE / sizeof(uint);

  for (i = 0; i < NDIRECT; i++) {
    if (ip->addrs[i]) {
      bfree(ip->dev, ip->addrs[i]);
      ip->addrs[i] = 0;
    }
  }

  if (ip->addrs[NDIRECT]) {
    bp = bread(ip->dev, ip->addrs[NDIRECT]);
    a = (uint *)bp->data;
    for (j = 0; j < NINDIRECT; j++) {
      if (a[j])
        bfree(ip->dev, a[j]);
    }
    brelse(bp);
    bfree(ip->dev, ip->addrs[NDIRECT]);
    ip->addrs[NDIRECT] = 0;
  }

  if (DBL_INDIRECT_SLOT < ADDR_SLOTS && ip->addrs[DBL_INDIRECT_SLOT]) {
    struct buf *bp1 = bread(ip->dev, ip->addrs[DBL_INDIRECT_SLOT]);
    uint *a1 = (uint *)bp1->data;
    for (uint idx1 = 0; idx1 < ptrs_per_blk; idx1++) {
      if (a1[idx1]) {
        struct buf *bp2 = bread(ip->dev, a1[idx1]);
        uint *a2 = (uint *)bp2->data;
        for (uint idx2 = 0; idx2 < ptrs_per_blk; idx2++) {
          if (a2[idx2])
            bfree(ip->dev, a2[idx2]);
        }
        brelse(bp2);
        bfree(ip->dev, a1[idx1]);
      }
    }
    brelse(bp1);
    bfree(ip->dev, ip->addrs[DBL_INDIRECT_SLOT]);
    ip->addrs[DBL_INDIRECT_SLOT] = 0;
  }

  if (TPL_INDIRECT_SLOT < ADDR_SLOTS && ip->addrs[TPL_INDIRECT_SLOT]) {
    struct buf *bp1 = bread(ip->dev, ip->addrs[TPL_INDIRECT_SLOT]);
    uint *a1 = (uint *)bp1->data;
    for (uint idx1 = 0; idx1 < ptrs_per_blk; idx1++) {
      if (a1[idx1]) {
        struct buf *bp2 = bread(ip->dev, a1[idx1]);
        uint *a2 = (uint *)bp2->data;
        for (uint idx2 = 0; idx2 < ptrs_per_blk; idx2++) {
          if (a2[idx2]) {
            struct buf *bp3 = bread(ip->dev, a2[idx2]);
            uint *a3 = (uint *)bp3->data;
            for (uint idx3 = 0; idx3 < ptrs_per_blk; idx3++) {
              if (a3[idx3])
                bfree(ip->dev, a3[idx3]);
            }
            brelse(bp3);
            bfree(ip->dev, a2[idx2]);
          }
        }
        brelse(bp2);
        bfree(ip->dev, a1[idx1]);
      }
    }
    brelse(bp1);
    bfree(ip->dev, ip->addrs[TPL_INDIRECT_SLOT]);
    ip->addrs[TPL_INDIRECT_SLOT] = 0;
  }

  ip->size = 0;
  ip->mtime = fs_now_sec();
  ip->ctime = ip->mtime;
  iupdate(ip);
}

static short
inode_type_to_st_mode(short type)
{
  if ((type & S_IFMT) != 0)
    return type;
  switch (type) {
  case T_DIR:
    return (short)(S_IFDIR | 0755);
  case T_FILE:
    return (short)(S_IFREG | 0644);
  case T_DEVICE:
    return (short)(S_IFCHR | 0666);
  default:
    return type;
  }
}

void
stati(struct inode *ip, struct stat *st)
{
  st->st_dev = ip->dev;
  st->st_ino = ip->inum;
  st->st_mode = inode_type_to_st_mode(ip->type);
  st->st_nlink = ip->nlink;
  st->st_size = ip->size;
  st->st_uid = ip->uid;
  st->st_gid = ip->gid;
  st->st_atime = ip->atime;
  st->st_mtime = ip->mtime;
  st->st_ctime = ip->ctime;
}

int
readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n)
{
  uint tot, m;
  struct buf *bp;

  if (off > ip->size || off + n < off)
    return 0;
  if (off + n > ip->size)
    n = ip->size - off;

  for (tot = 0; tot < n; tot += m, off += m, dst += m) {
    uint addr = bmap(ip, off / BSIZE);
    if (addr == 0)
      break;
    bp = bread(ip->dev, addr);
    m = min(n - tot, BSIZE - off % BSIZE);
    if (either_copyout(user_dst, dst, bp->data + (off % BSIZE), m) == -1) {
      brelse(bp);
      tot = -1;
      break;
    }
    brelse(bp);
  }
  if (tot > 0)
    ip->atime = fs_now_sec();
  return tot;
}

int
writei(struct inode *ip, int user_src, uint64 src, uint off, uint n)
{
  uint tot, m, end;
  struct buf *bp;

  if (off > ip->size || off + n < off)
    return -1;

  end = off;
  for (tot = 0; tot < n; tot += m, off += m, src += m) {
    uint addr = bmap(ip, off / BSIZE);
    if (addr == 0)
      break;
    bp = bread(ip->dev, addr);
    m = min(n - tot, BSIZE - off % BSIZE);
    if (either_copyin(bp->data + (off % BSIZE), user_src, src, m) == -1) {
      brelse(bp);
      break;
    }
    log_write(bp);
    brelse(bp);
    end = off + m;
  }

  if (end > ip->size)
    ip->size = end;

  if (tot > 0) {
    uint now = fs_now_sec();
    ip->mtime = now;
    ip->ctime = now;
  }

  iupdate(ip);

  return tot;
}

int
namecmp(const char *s, const char *t)
{
  return strncmp(s, t, DIRSIZ);
}

struct inode *
dirlookup(struct inode *dp, char *name, uint *poff)
{
  uint blk_off, inum;
  char blk[BSIZE];

  if (dp->type != T_DIR)
    panic("dirlookup not DIR");

  for (blk_off = 0; blk_off < dp->size; blk_off += BSIZE) {
    uint pos = 0;
    int nread = readi(dp, 0, (uint64)blk, blk_off, BSIZE);
    if (nread <= 0)
      break;

    while (pos < (uint)nread) {
      struct ufs_dir_rec *rec = (struct ufs_dir_rec *)(blk + pos);
      if (rec->d_reclen < UFS_REC_HDR + 4 || pos + rec->d_reclen > (uint)nread)
        break;
      if (rec->d_ino != 0 && rec->d_namlen < BSIZE - pos - UFS_REC_HDR) {
        char nbuf[DIRSIZ + 1];
        uint cplen = (rec->d_namlen < DIRSIZ) ? rec->d_namlen : DIRSIZ;
        memmove(nbuf, rec->d_name, cplen);
        nbuf[cplen] = '\0';
        if (namecmp(name, nbuf) == 0) {
          if (poff)
            *poff = blk_off + pos;
          inum = rec->d_ino;
          return iget(dp->dev, inum);
        }
      }
      pos += rec->d_reclen;
    }
  }

  return 0;
}

int
dirlink(struct inode *dp, char *name, uint inum)
{
  uint blk_off, nlen;
  ushort need;
  char blk[BSIZE];
  struct inode *ip;

  if ((ip = dirlookup(dp, name, 0)) != 0) {
    iput(ip);
    return -1;
  }

  nlen = strlen(name);
  if (nlen == 0 || nlen > 255)
    return -1;
  need = ufs_calc_reclen(nlen);

  for (blk_off = 0; blk_off < dp->size; blk_off += BSIZE) {
    uint pos = 0;
    int nread = readi(dp, 0, (uint64)blk, blk_off, BSIZE);
    if (nread <= 0)
      break;

    while (pos < (uint)nread) {
      struct ufs_dir_rec *rec = (struct ufs_dir_rec *)(blk + pos);
      if (rec->d_reclen < UFS_REC_HDR + 4 || pos + rec->d_reclen > (uint)nread)
        break;

      if (rec->d_ino == 0 && rec->d_reclen >= need) {
        ushort keep_rlen = rec->d_reclen;
        memset(blk + pos, 0, keep_rlen);
        rec->d_ino = inum;
        rec->d_reclen = keep_rlen;
        rec->d_namlen = (uchar)nlen;
        memmove(rec->d_name, name, nlen + 1);
        return writei(dp, 0, (uint64)blk, blk_off, (uint)nread) == nread ? 0 : -1;
      }

      if (rec->d_ino != 0) {
        ushort actual = ufs_calc_reclen(rec->d_namlen);
        if (rec->d_reclen >= actual + need) {
          ushort slack = rec->d_reclen - actual;
          struct ufs_dir_rec *next = (struct ufs_dir_rec *)(blk + pos + actual);
          rec->d_reclen = actual;
          memset(next, 0, slack);
          next->d_ino = inum;
          next->d_reclen = slack;
          next->d_namlen = (uchar)nlen;
          memmove(next->d_name, name, nlen + 1);
          return writei(dp, 0, (uint64)blk, blk_off, (uint)nread) == nread ? 0 : -1;
        }
      }

      pos += rec->d_reclen;
    }
  }

  memset(blk, 0, sizeof(blk));
  struct ufs_dir_rec *first = (struct ufs_dir_rec *)blk;
  first->d_ino = inum;
  first->d_reclen = (ushort)BSIZE;
  first->d_namlen = (uchar)nlen;
  memmove(first->d_name, name, nlen + 1);
  return writei(dp, 0, (uint64)blk, dp->size, BSIZE) == BSIZE ? 0 : -1;
}

static char *
skipelem(char *path, char *name)
{
  char *s;
  int len;

  while (*path == '/')
    path++;
  if (*path == 0)
    return 0;
  s = path;
  while (*path != '/' && *path != 0)
    path++;
  len = path - s;
  if (len >= DIRSIZ)
    memmove(name, s, DIRSIZ);
  else {
    memmove(name, s, len);
    name[len] = 0;
  }
  while (*path == '/')
    path++;
  return path;
}

static struct inode *
namex(char *path, int nameiparent, char *name)
{
  struct inode *ip, *next;

  if (*path == '/')
    ip = iget(ROOTDEV, ROOTINO);
  else
    ip = idup(myproc()->cwd);

  while ((path = skipelem(path, name)) != 0) {
    ilock(ip);
    if (ip->type != T_DIR) {
      iunlockput(ip);
      return 0;
    }
    if (ip->nlink == 0) {
      iunlockput(ip);
      return 0;
    }
    if (nameiparent && *path == '\0') {
      iunlock(ip);
      return ip;
    }
    if ((next = dirlookup(ip, name, 0)) == 0) {
      iunlockput(ip);
      return 0;
    }
    iunlockput(ip);
    ip = next;
  }
  if (nameiparent) {
    iput(ip);
    return 0;
  }
  return ip;
}

struct inode *
namei(char *path)
{
  char name[DIRSIZ];
  return namex(path, 0, name);
}

struct inode *
nameiparent(char *path, char *name)
{
  return namex(path, 1, name);
}
