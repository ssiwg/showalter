//
// File-system system calls.
// Mostly argument checking, since we don't trust
// user code, and calls into file.c and vfs.c.
//

#include <sys/types.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/spinlock.h>
#include <sys/proc.h>
#include <sys/fs.h>
#include <sys/vfs.h>
#include <sys/sleeplock.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

extern int kexec(char *path, char **argv);
extern int fetchaddr(uint64 addr, uint64 *ip);
extern int consoleioctl(unsigned long req, uint64 arg, int user_src);

struct sys_dir_rec {
  uint   d_ino;
  ushort d_reclen;
  uchar  d_type;
  uchar  d_namlen;
  char   d_name[];
};

#define SYS_REC_HDR 8U

static struct termios cons_termios = {
  .c_iflag = ICRNL | IXON,
  .c_oflag = OPOST | ONLCR,
  .c_cflag = CS8 | CREAD | CLOCAL,
  .c_lflag = ECHO | ECHOE | ECHOK | ICANON | ISIG,
  .c_cc = {
    [VEOF]   = 4,
    [VERASE] = 127,
    [VINTR]  = 3,
    [VQUIT]  = 28,
    [VSUSP]  = 26,
  },
  .c_ispeed = B38400,
  .c_ospeed = B38400,
};

static pid_t cons_fg_pgrp = 1;

// Fetch the nth word-sized system call argument as a file descriptor
// and return both the descriptor and the corresponding struct file.
static int
argfd(int n, int *pfd, struct file **pf)
{
  int fd;
  struct file *f;

  argint(n, &fd);
  if (fd < 0 || fd >= NOFILE || (f = myproc()->ofile[fd]) == 0)
    return -1;
  if (pfd)
    *pfd = fd;
  if (pf)
    *pf = f;
  return 0;
}

// Allocate a file descriptor for the given file.
// Takes over file reference from caller on success.
static int
fdalloc(struct file *f)
{
  int fd, maxfd;
  struct proc *p = myproc();

  maxfd = NOFILE;
  if (p->rlim[RLIMIT_NOFILE].rlim_cur != RLIM_INFINITY &&
      (rlim_t)maxfd > p->rlim[RLIMIT_NOFILE].rlim_cur) {
    maxfd = (int)p->rlim[RLIMIT_NOFILE].rlim_cur;
  }

  for (fd = 0; fd < maxfd; fd++) {
    if (p->ofile[fd] == 0) {
      p->ofile[fd] = f;
      return fd;
    }
  }
  return -1;
}

uint64
sys_dup(void)
{
  struct file *f;
  int fd;

  if (argfd(0, 0, &f) < 0)
    return -1;
  if ((fd = fdalloc(f)) < 0)
    return -1;
  filedup(f);
  return fd;
}

uint64
sys_dup2(void)
{
  int oldfd, newfd;
  struct file *f, *old_new;
  struct proc *p = myproc();

  argint(0, &oldfd);
  argint(1, &newfd);

  if (oldfd < 0 || oldfd >= NOFILE || newfd < 0 || newfd >= NOFILE)
    return (uint64)-1;
  f = p->ofile[oldfd];
  if (f == 0)
    return (uint64)-1;
  if (oldfd == newfd)
    return (uint64)newfd;

  old_new = p->ofile[newfd];
  p->ofile[newfd] = filedup(f);
  if (old_new != 0)
    fileclose(old_new);
  return (uint64)newfd;
}

uint64
sys_lseek(void)
{
  struct file *f;
  uint64 off_arg;
  int whence;
  off_t offset, cur, size, target;

  argaddr(1, &off_arg);
  argint(2, &whence);
  if (argfd(0, 0, &f) < 0)
    return (uint64)-1;
  if (f->st_type == FD_PIPE)
    return (uint64)-1;

  offset = (off_t)off_arg;
  cur = (off_t)f->off;
  size = 0;

  if (f->st_type == FD_INODE && f->vp != 0) {
    struct stat st;
    acquiresleep(&f->vp->v_lock);
    if (VOP_GETATTR(f->vp, &st) == 0)
      size = (off_t)st.st_size;
    else
      size = (off_t)f->vp->v_size;
    releasesleep(&f->vp->v_lock);
  } else if (f->st_type == FD_INODE && f->ip != 0) {
    ilock(f->ip);
    size = (off_t)f->ip->size;
    iunlock(f->ip);
  }

  if (whence == SEEK_SET)
    target = offset;
  else if (whence == SEEK_CUR)
    target = cur + offset;
  else if (whence == SEEK_END)
    target = size + offset;
  else
    return (uint64)-1;

  if (target < 0)
    return (uint64)-1;

  f->off = (uint)target;
  return (uint64)target;
}

uint64
sys_read(void)
{
  struct file *f;
  int n;
  uint64 p;

  argaddr(1, &p);
  argint(2, &n);
  if (argfd(0, 0, &f) < 0)
    return -1;
  return fileread(f, p, n);
}

uint64
sys_write(void)
{
  struct file *f;
  int n;
  uint64 p;
  rlim_t fsize_lim;
  struct proc *cur = myproc();

  argaddr(1, &p);
  argint(2, &n);
  if (argfd(0, 0, &f) < 0)
    return -1;
  if (n < 0)
    return -1;

  fsize_lim = cur->rlim[RLIMIT_FSIZE].rlim_cur;
  if (f->st_type == FD_INODE && fsize_lim != RLIM_INFINITY && n > 0) {
    uint64 cur_off = f->off;
    if (cur_off >= fsize_lim)
      return -1;
    if ((rlim_t)(cur_off + (uint64)n) > fsize_lim)
      n = (int)(fsize_lim - cur_off);
  }

  return filewrite(f, p, n);
}

uint64
sys_close(void)
{
  int fd;
  struct file *f;

  if (argfd(0, &fd, &f) < 0)
    return -1;
  myproc()->ofile[fd] = 0;
  fileclose(f);
  return 0;
}

uint64
sys_fstat(void)
{
  struct file *f;
  uint64 st; // user pointer to struct stat

  argaddr(1, &st);
  if (argfd(0, 0, &f) < 0)
    return -1;
  return filestat(f, st);
}

uint64
sys_lstat(void)
{
  char path[MAXPATH];
  uint64 staddr;
  struct vnode *vp = 0;
  struct stat st;
  struct proc *p = myproc();

  if (argstr(0, path, MAXPATH) < 0)
    return (uint64)-1;
  argaddr(1, &staddr);

  if (vfs_lookup_path(path, 0, 0, &vp) < 0 || !vp)
    return (uint64)-1;

  acquiresleep(&vp->v_lock);
  if (VOP_GETATTR(vp, &st) < 0) {
    vput(vp);
    return (uint64)-1;
  }
  vput(vp);

  if (copyout(p->pagetable, p->sz, staddr, (char *)&st, sizeof(st)) < 0)
    return (uint64)-1;
  return 0;
}

uint64
sys_readlink(void)
{
  char path[MAXPATH];
  uint64 ubuf;
  int bufsiz, n;
  struct vnode *vp = 0;
  struct stat st;
  char kbuf[MAXPATH];
  struct proc *p = myproc();

  if (argstr(0, path, MAXPATH) < 0)
    return (uint64)-1;
  argaddr(1, &ubuf);
  argint(2, &bufsiz);

  if (bufsiz <= 0)
    return (uint64)-1;
  if (vfs_lookup_path(path, 0, 0, &vp) < 0 || !vp)
    return (uint64)-1;

  acquiresleep(&vp->v_lock);
  if (vp->v_type != VLNK) {
    if (VOP_GETATTR(vp, &st) < 0 || !S_ISLNK(st.st_mode)) {
      vput(vp);
      return (uint64)-1;
    }
  }
  n = (int)vp->v_size;
  if (n >= MAXPATH)
    n = MAXPATH - 1;
  if (n > bufsiz)
    n = bufsiz;
  n = VOP_READ(vp, 0, (uint64)kbuf, 0, (uint)n);
  vput(vp);

  if (n < 0)
    return (uint64)-1;
  if (copyout(p->pagetable, p->sz, ubuf, kbuf, (uint)n) < 0)
    return (uint64)-1;
  return (uint64)n;
}

// Create the path new as a link to the same vnode as old.
uint64
sys_link(void)
{
  char name[DIRSIZ], new[MAXPATH], old[MAXPATH];
  struct vnode *dvp = 0, *vp = 0;

  if (argstr(0, old, MAXPATH) < 0 || argstr(1, new, MAXPATH) < 0)
    return -1;

  begin_op();
  if (vfs_lookup_path(old, 0, 0, &vp) < 0 || !vp) {
    end_op();
    return -1;
  }

  acquiresleep(&vp->v_lock);
  if (vp->v_type == VDIR) {
    vput(vp);
    end_op();
    return -1;
  }

  if (vp->v_nlink >= NLINK_MAX) {
    vput(vp);
    end_op();
    return -1;
  }
  releasesleep(&vp->v_lock);

  if (vfs_lookup_path(new, 1, name, &dvp) < 0 || !dvp) {
    vrele(vp);
    end_op();
    return -1;
  }

  acquiresleep(&dvp->v_lock);
  if (dvp->v_nlink == 0 || dvp->v_dev != vp->v_dev ||
      VOP_LINK(dvp, name, vp) < 0) {
    vput(dvp);
    vrele(vp);
    end_op();
    return -1;
  }
  vput(dvp);
  vrele(vp);
  end_op();

  return 0;
}

uint64
sys_unlink(void)
{
  char name[DIRSIZ], path[MAXPATH];
  struct vnode *dvp = 0;

  if (argstr(0, path, MAXPATH) < 0)
    return -1;

  begin_op();
  if (vfs_lookup_path(path, 1, name, &dvp) < 0 || !dvp) {
    end_op();
    return -1;
  }

  if (strncmp(name, ".", DIRSIZ) == 0 || strncmp(name, "..", DIRSIZ) == 0) {
    vrele(dvp);
    end_op();
    return -1;
  }

  acquiresleep(&dvp->v_lock);
  if (dvp->v_nlink == 0 || VOP_REMOVE(dvp, name) < 0) {
    vput(dvp);
    end_op();
    return -1;
  }
  vput(dvp);
  end_op();

  return 0;
}

static int
dir_is_empty(struct vnode *vp)
{
  char blk[BSIZE];
  uint blk_off = 0;

  for (;;) {
    uint pos = 0;
    int nread = VOP_READ(vp, 0, (uint64)blk, blk_off, sizeof(blk));
    if (nread <= 0)
      break;

    while (pos < (uint)nread) {
      struct sys_dir_rec *rec = (struct sys_dir_rec *)(blk + pos);
      if (rec->d_reclen < SYS_REC_HDR + 4 || pos + rec->d_reclen > (uint)nread)
        return 0;
      if (rec->d_ino != 0) {
        if (!(rec->d_namlen == 1 && rec->d_name[0] == '.') &&
            !(rec->d_namlen == 2 && rec->d_name[0] == '.' && rec->d_name[1] == '.'))
          return 0;
      }
      pos += rec->d_reclen;
    }
    blk_off += (uint)nread;
  }

  return 1;
}

uint64
sys_rmdir(void)
{
  char name[DIRSIZ], path[MAXPATH];
  struct vnode *dvp = 0, *vp = 0;

  if (argstr(0, path, MAXPATH) < 0)
    return -1;

  begin_op();
  if (vfs_lookup_path(path, 1, name, &dvp) < 0 || !dvp) {
    end_op();
    return -1;
  }

  if (strncmp(name, ".", DIRSIZ) == 0 || strncmp(name, "..", DIRSIZ) == 0) {
    vrele(dvp);
    end_op();
    return -1;
  }

  acquiresleep(&dvp->v_lock);
  if (dvp->v_nlink == 0) {
    vput(dvp);
    end_op();
    return -1;
  }

  if (VOP_LOOKUP(dvp, name, &vp) < 0 || !vp) {
    vput(dvp);
    end_op();
    return -1;
  }

  acquiresleep(&vp->v_lock);
  if (vp->v_type != VDIR || vp == dvp || !dir_is_empty(vp)) {
    vput(vp);
    vput(dvp);
    end_op();
    return -1;
  }
  releasesleep(&vp->v_lock);

  if (VOP_REMOVE(dvp, name) < 0) {
    vrele(vp);
    vput(dvp);
    end_op();
    return -1;
  }

  vrele(vp);
  vput(dvp);
  end_op();
  return 0;
}

static struct vnode *
create_vnode(char *path, short vtype, short major, short minor)
{
  struct vnode *vp = 0, *dvp = 0;
  struct proc *p = myproc();
  char name[DIRSIZ];
  uint cur_umask;

  acquire(&p->lock);
  cur_umask = p->umask;
  release(&p->lock);
  (void)cur_umask;

  if (vfs_lookup_path(path, 1, name, &dvp) < 0 || !dvp)
    return 0;

  acquiresleep(&dvp->v_lock);
  if (dvp->v_nlink == 0) {
    vput(dvp);
    return 0;
  }

  if (vtype == VDIR && dvp->v_nlink >= NLINK_MAX) {
    vput(dvp);
    return 0;
  }

  if (VOP_LOOKUP(dvp, name, &vp) == 0 && vp) {
    vput(dvp);
    acquiresleep(&vp->v_lock);
    if (vtype == VREG && (vp->v_type == VREG || vp->v_type == VCHR)) {
      releasesleep(&vp->v_lock);
      return vp;
    }
    vput(vp);
    return 0;
  }

  if (VOP_CREATE(dvp, name, vtype, major, minor, &vp) < 0 || !vp) {
    vput(dvp);
    return 0;
  }

  acquiresleep(&vp->v_lock);
  vp->v_uid = p->uid;
  vp->v_gid = p->gid;
  releasesleep(&vp->v_lock);

  vput(dvp);
  return vp;
}

uint64
sys_open(void)
{
  char path[MAXPATH];
  int fd, omode;
  struct file *f;
  struct vnode *vp = 0;

  argint(1, &omode);
  if (argstr(0, path, MAXPATH) < 0)
    return -1;

  begin_op();

  if (omode & O_CREATE) {
    vp = create_vnode(path, VREG, 0, 0);
    if (!vp) {
      end_op();
      return -1;
    }
  } else {
    if (vfs_lookup_path(path, 0, 0, &vp) < 0 || !vp) {
      end_op();
      return -1;
    }
    acquiresleep(&vp->v_lock);
    if (vp->v_type == VDIR && omode != O_RDONLY) {
      vput(vp);
      end_op();
      return -1;
    }
    releasesleep(&vp->v_lock);
  }

  acquiresleep(&vp->v_lock);
  if (vp->v_type == VCHR && (vp->v_major < 0 || vp->v_major >= NDEV)) {
    vput(vp);
    end_op();
    return -1;
  }

  if ((f = filealloc()) == 0 || (fd = fdalloc(f)) < 0) {
    if (f)
      fileclose(f);
    vput(vp);
    end_op();
    return -1;
  }

  if (vp->v_type == VCHR) {
    f->st_type = FD_DEVICE;
    f->major = vp->v_major;
  } else {
    f->st_type = FD_INODE;
    f->off = 0;
  }
  f->vp = vp;
  f->ip = (struct inode *)vp->v_data;
  f->readable = !(omode & O_WRONLY);
  f->writable = (omode & O_WRONLY) || (omode & O_RDWR);

  if ((omode & O_TRUNC) && vp->v_type == VREG) {
    VOP_TRUNC(vp, 0);
  }

  releasesleep(&vp->v_lock);
  end_op();

  return fd;
}

uint64
sys_mkdir(void)
{
  char path[MAXPATH];
  struct vnode *vp;

  begin_op();
  if (argstr(0, path, MAXPATH) < 0 || (vp = create_vnode(path, VDIR, 0, 0)) == 0) {
    end_op();
    return -1;
  }
  vrele(vp);
  end_op();
  return 0;
}

uint64
sys_mknod(void)
{
  struct vnode *vp;
  char path[MAXPATH];
  int major, minor;

  begin_op();
  argint(1, &major);
  argint(2, &minor);
  if (argstr(0, path, MAXPATH) < 0 ||
      (vp = create_vnode(path, VCHR, (short)major, (short)minor)) == 0) {
    end_op();
    return -1;
  }
  vrele(vp);
  end_op();
  return 0;
}

uint64
sys_chdir(void)
{
  char path[MAXPATH];
  struct vnode *vp = 0;
  struct proc *p = myproc();

  begin_op();
  if (argstr(0, path, MAXPATH) < 0 || vfs_lookup_path(path, 0, 0, &vp) < 0 || !vp) {
    end_op();
    return -1;
  }
  acquiresleep(&vp->v_lock);
  if (vp->v_type != VDIR) {
    vput(vp);
    end_op();
    return -1;
  }
  releasesleep(&vp->v_lock);

  if (p->cwd)
    vrele((struct vnode *)p->cwd);
  end_op();
  p->cwd = (struct inode *)vp;
  return 0;
}

uint64
sys_exec(void)
{
  char path[MAXPATH], *argv[MAXARG];
  int i;
  uint64 uargv, uarg;

  argaddr(1, &uargv);
  if (argstr(0, path, MAXPATH) < 0) {
    return -1;
  }
  memset(argv, 0, sizeof(argv));
  for (i = 0;; i++) {
    if (i >= NELEM(argv)) {
      goto bad;
    }
    if (fetchaddr(uargv + sizeof(uint64) * i, (uint64 *)&uarg) < 0) {
      goto bad;
    }
    if (uarg == 0) {
      argv[i] = 0;
      break;
    }
    argv[i] = kalloc();
    if (argv[i] == 0)
      goto bad;
    if (fetchstr(uarg, argv[i], PGSIZE) < 0)
      goto bad;
  }

  int ret = kexec(path, argv);

  for (i = 0; i < NELEM(argv) && argv[i] != 0; i++)
    kfree(argv[i]);

  return ret;

bad:
  for (i = 0; i < NELEM(argv) && argv[i] != 0; i++)
    kfree(argv[i]);
  return -1;
}

uint64
sys_execve(void)
{
  char path[MAXPATH];
  uint64 uargv, uenvp, uarg;
  char *argv[MAXARG];
  int i, ret;

  if (argstr(0, path, MAXPATH) < 0)
    return (uint64)-1;
  argaddr(1, &uargv);
  argaddr(2, &uenvp);
  (void)uenvp;

  memset(argv, 0, sizeof(argv));
  if (uargv != 0) {
    for (i = 0; i < MAXARG - 1; i++) {
      if (fetchaddr(uargv + i * sizeof(uint64), &uarg) < 0)
        goto fail;
      if (uarg == 0)
        break;
      argv[i] = kalloc();
      if (argv[i] == 0)
        goto fail;
      if (fetchstr(uarg, argv[i], PGSIZE) < 0)
        goto fail;
    }
  }

  ret = kexec(path, argv);
  for (i = 0; i < MAXARG; i++) {
    if (argv[i] != 0)
      kfree(argv[i]);
  }
  return (uint64)ret;

fail:
  for (i = 0; i < MAXARG; i++) {
    if (argv[i] != 0)
      kfree(argv[i]);
  }
  return (uint64)-1;
}

uint64
sys_tcgetattr(void)
{
  struct file *f;
  uint64 addr;
  struct proc *p = myproc();

  argaddr(1, &addr);
  if (argfd(0, 0, &f) < 0)
    return (uint64)-1;
  if (f->st_type != FD_DEVICE || f->major != CONSOLE)
    return (uint64)-1;
  if (copyout(p->pagetable, p->sz, addr, (char *)&cons_termios, sizeof(cons_termios)) < 0)
    return (uint64)-1;
  return 0;
}

uint64
sys_tcgetpgrp(void)
{
  struct file *f;

  if (argfd(0, 0, &f) < 0)
    return (uint64)-1;
  if (f->st_type != FD_DEVICE || f->major != CONSOLE)
    return (uint64)-1;
  return (uint64)cons_fg_pgrp;
}

uint64
sys_tcsetpgrp(void)
{
  struct file *f;
  int pgrp;

  argint(1, &pgrp);
  if (argfd(0, 0, &f) < 0)
    return (uint64)-1;
  if (f->st_type != FD_DEVICE || f->major != CONSOLE || pgrp <= 0)
    return (uint64)-1;
  cons_fg_pgrp = (pid_t)pgrp;
  return 0;
}

uint64
sys_ioctl(void)
{
  int fd;
  uint64 req_u64, arg;
  unsigned long req;
  struct file *f;
  struct proc *p = myproc();

  argaddr(1, &req_u64);
  argaddr(2, &arg);
  req = (unsigned long)req_u64;

  if (argfd(0, &fd, &f) < 0)
    return -1;

  /* Descriptor-level operations apply regardless of underlying object */
  switch (req) {
  case FIOCLEX:
  case FIONCLEX:
    /* Placeholder for close-on-exec flag if tracked per-fd */
    return 0;
  case FIONREAD: {
    int avail = 0;
    if (arg == 0)
      return -1;
    if (f->st_type == FD_DEVICE && f->major == CONSOLE) {
      return (uint64)consoleioctl(req, arg, 1);
    }
    if (f->st_type == FD_INODE && f->vp) {
      struct stat st;
      uint64 sz = 0;
      acquiresleep(&f->vp->v_lock);
      if (VOP_GETATTR(f->vp, &st) == 0)
        sz = (uint64)st.st_size;
      else
        sz = (uint64)f->vp->v_size;
      releasesleep(&f->vp->v_lock);
      if (sz > (uint64)f->off)
        avail = (int)(sz - (uint64)f->off);
      if (either_copyout(1, arg, (char *)&avail, sizeof(avail)) < 0)
        return -1;
      return 0;
    }
    return -1;
  }
  default:
    break;
  }

  /* Device-specific ioctls */
  if (f->st_type == FD_DEVICE) {
    if (f->major == CONSOLE)
      return (uint64)consoleioctl(req, arg, 1);
    return -1;
  }

  (void)p;
  return -1;
}

uint64
sys_pipe(void)
{
  uint64 fdarray; // user pointer to array of two integers
  struct file *rf, *wf;
  int fd0, fd1;
  struct proc *p = myproc();

  argaddr(0, &fdarray);
  if (pipealloc(&rf, &wf) < 0)
    return -1;
  fd0 = -1;
  if ((fd0 = fdalloc(rf)) < 0 || (fd1 = fdalloc(wf)) < 0) {
    if (fd0 >= 0)
      p->ofile[fd0] = 0;
    fileclose(rf);
    fileclose(wf);
    return -1;
  }
  if (copyout(p->pagetable, p->sz, fdarray, (char *)&fd0, sizeof(fd0)) < 0 ||
      copyout(p->pagetable, p->sz, fdarray + sizeof(fd0), (char *)&fd1,
              sizeof(fd1)) < 0) {
    p->ofile[fd0] = 0;
    p->ofile[fd1] = 0;
    fileclose(rf);
    fileclose(wf);
    return -1;
  }
  return 0;
}
