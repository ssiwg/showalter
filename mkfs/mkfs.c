#ifndef T_DIR
#define T_DIR    1
#endif
#ifndef T_FILE
#define T_FILE   2
#endif
#ifndef T_DEVICE
#define T_DEVICE 3
#endif

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <getopt.h>
#include <fcntl.h>
#include <assert.h>
#include <dirent.h>
#include <sys/stat.h>

typedef dev_t host_dev_t;
#define dev_t host_dev_t

typedef unsigned char uchar;
typedef unsigned short ushort;
typedef unsigned int uint;

#undef st_atime
#undef st_mtime
#undef st_ctime

#define _SYS_SLEEPLOCK_H_
struct sleeplock {
        int dummy;
};

#define stat xv6_stat
#define dirent xv6_dirent
#undef dev_t
#define dev_t xv6_dev_t
#include "sys/types.h"
#include "sys/stat.h"
#include "sys/fs.h"
#include "sys/param.h"
#undef stat
#undef dirent
#undef dev_t

#ifndef T_DIR
#define T_DIR    1
#endif
#ifndef T_FILE
#define T_FILE   2
#endif
#ifndef T_DEVICE
#define T_DEVICE 3
#endif

#ifndef static_assert
#define static_assert(a, b)                                                    \
  do {                                                                         \
    switch (0)                                                                 \
    case 0:                                                                    \
    case (a):;                                                                 \
  } while (0)
#endif

#define DEFAULT_NINODES 2048
#define DEFAULT_FSSIZE  FSSIZE

#ifndef UFS_NDADDR
#define UFS_NDADDR 12
#endif
#ifndef UFS_NIADDR
#define UFS_NIADDR 3
#endif

struct ufs_dirent {
        uint d_ino;
        ushort d_reclen;
        uchar d_type;
        uchar d_namlen;
        char d_name[256];
};

enum {
        UFS_DT_UNKNOWN = 0,
        UFS_DT_FIFO = 1,
        UFS_DT_CHR = 2,
        UFS_DT_DIR = 4,
        UFS_DT_BLK = 6,
        UFS_DT_REG = 8,
        UFS_DT_LNK = 10,
        UFS_DT_SOCK = 12
};

#define UFS_DIR_ALIGN 4U
#define UFS_DIR_HDR_SIZE (sizeof(uint) + sizeof(ushort) + sizeof(uchar) + sizeof(uchar))

static ushort ufs_reclen(uint namlen)
{
        uint raw = UFS_DIR_HDR_SIZE + namlen + 1;
        uint aligned = (raw + (UFS_DIR_ALIGN - 1)) & ~(UFS_DIR_ALIGN - 1);
        return (ushort) aligned;
}

static uchar ufs_dtype_from_itype(ushort itype)
{
        switch (itype) {
        case T_DIR:
                return UFS_DT_DIR;
        case T_FILE:
                return UFS_DT_REG;
        case T_DEVICE:
                return UFS_DT_CHR;
        default:
                return UFS_DT_UNKNOWN;
        }
}

int ninodes = DEFAULT_NINODES;
int fssize = DEFAULT_FSSIZE;
int nbitmap;
int ninodeblocks;
int nlog = LOGBLOCKS + 1;
int nmeta;
int nblocks;

int fsfd;
struct superblock sb;
char zeroes[BSIZE];
uint freeinode = 1;
uint freeblock;

void balloc(int);
void wsect(uint, void *);
void winode(uint, struct dinode *);
void rinode(uint inum, struct dinode *ip);
void rsect(uint sec, void *buf);
uint ialloc(ushort type);
void iappend(uint inum, void *p, int n);
void die(const char *);

static void usage(const char *prog, int code)
{
        FILE *out = (code == 0) ? stdout : stderr;
        fprintf(out,
                "usage: %s [-h] [-n ninodes] [-s blocks] [-b bindir] [-e etcdir] [-u usrdir] [-d dst:src] fs.img [files...]\n"
                "  -b bindir      populate /bin from files in bindir\n"
                "  -d dst:src     populate image directory dst from host directory src\n"
                "  -e etcdir      populate /etc from files in etcdir\n"
                "  -h             show this help message and exit\n"
                "  -n ninodes     set number of inodes (default: %d)\n"
                "  -s blocks      set total filesystem blocks (default: %d)\n"
                "  -u usrdir      populate /usr from files in usrdir\n",
                prog, DEFAULT_NINODES, DEFAULT_FSSIZE);
        exit(code);
}

ushort xshort(ushort x)
{
        ushort y;
        uchar *a = (uchar *) & y;
        a[0] = x;
        a[1] = x >> 8;
        return y;
}

uint xint(uint x)
{
        uint y;
        uchar *a = (uchar *) & y;
        a[0] = x;
        a[1] = x >> 8;
        a[2] = x >> 16;
        a[3] = x >> 24;
        return y;
}

static uint inode_block_addr(const struct dinode *din, uint fbn)
{
        if(fbn < UFS_NDADDR) {
                return xint(din->addrs[fbn]);
        }
        if(fbn < UFS_NDADDR + NINDIRECT) {
                uint ind[NINDIRECT];
                uint s_addr = xint(din->addrs[UFS_NDADDR]);
                if(s_addr == 0)
                        return 0;
                rsect(s_addr, (char *) ind);
                return xint(ind[fbn - UFS_NDADDR]);
        }
        if(fbn < UFS_NDADDR + NINDIRECT + NDINDIRECT) {
                uint dind[NINDIRECT], ind[NINDIRECT];
                uint dbn = fbn - UFS_NDADDR - NINDIRECT;
                uint d_addr = xint(din->addrs[UFS_NDADDR + 1]);
                uint l1_addr;
                if(d_addr == 0)
                        return 0;
                rsect(d_addr, (char *) dind);
                l1_addr = xint(dind[dbn / NINDIRECT]);
                if(l1_addr == 0)
                        return 0;
                rsect(l1_addr, (char *) ind);
                return xint(ind[dbn % NINDIRECT]);
        }
        if(fbn < MAXFILE) {
                uint tind[NINDIRECT], dind[NINDIRECT], ind[NINDIRECT];
                uint tbn = fbn - UFS_NDADDR - NINDIRECT - NDINDIRECT;
                uint t_addr = xint(din->addrs[UFS_NDADDR + 2]);
                uint l1_addr, l2_addr;
                if(t_addr == 0)
                        return 0;
                rsect(t_addr, (char *) tind);
                l1_addr = xint(tind[tbn / NDINDIRECT]);
                if(l1_addr == 0)
                        return 0;
                rsect(l1_addr, (char *) dind);
                l2_addr = xint(dind[(tbn % NDINDIRECT) / NINDIRECT]);
                if(l2_addr == 0)
                        return 0;
                rsect(l2_addr, (char *) ind);
                return xint(ind[(tbn % NDINDIRECT) % NINDIRECT]);
        }
        return 0;
}

static void
ufs_dir_add_entry(uint dirino, uint target_inum, ushort target_type,
                  const char *name)
{
        struct dinode din;
        char blk[BSIZE];
        uint size, blk_off;
        ushort reclen = ufs_reclen((uint) strlen(name));
        uchar record[BSIZE];

        assert(strlen(name) <= 255);
        memset(record, 0, sizeof(record));

        uint ino_le = xint(target_inum);
        ushort rlen_le = xshort(reclen);
        uchar dtype = ufs_dtype_from_itype(target_type);
        uchar nlen = (uchar) strlen(name);

        memcpy(record + 0, &ino_le, sizeof(ino_le));
        memcpy(record + 4, &rlen_le, sizeof(rlen_le));
        memcpy(record + 6, &dtype, sizeof(dtype));
        memcpy(record + 7, &nlen, sizeof(nlen));
        memcpy(record + 8, name, nlen);
        record[8 + nlen] = '\0';

        rinode(dirino, &din);
        size = xint(din.st_size);

        if(size > 0 && (size % BSIZE) == 0) {
                blk_off = size - BSIZE;
                uint addr = inode_block_addr(&din, blk_off / BSIZE);
                if(addr != 0) {
                        uint pos = 0;
                        rsect(addr, blk);
                        while(pos < BSIZE) {
                                ushort cur_rlen;
                                uchar cur_nlen;
                                memcpy(&cur_rlen, blk + pos + 4,
                                       sizeof(cur_rlen));
                                memcpy(&cur_nlen, blk + pos + 7,
                                       sizeof(cur_nlen));
                                cur_rlen = xshort(cur_rlen);
                                if(cur_rlen < UFS_DIR_HDR_SIZE + 4
                                   || pos + cur_rlen > BSIZE)
                                        break;
                                if(pos + cur_rlen == BSIZE) {
                                        uint ino_check;
                                        memcpy(&ino_check, blk + pos,
                                               sizeof(ino_check));
                                        if(xint(ino_check) == 0
                                           && cur_rlen >= reclen) {
                                                ushort keep_rlen =
                                                    xshort(cur_rlen);
                                                memset(blk + pos, 0, cur_rlen);
                                                memcpy(blk + pos, &ino_le,
                                                       sizeof(ino_le));
                                                memcpy(blk + pos + 4,
                                                       &keep_rlen,
                                                       sizeof(keep_rlen));
                                                memcpy(blk + pos + 6, &dtype,
                                                       sizeof(dtype));
                                                memcpy(blk + pos + 7, &nlen,
                                                       sizeof(nlen));
                                                memcpy(blk + pos + 8, name,
                                                       nlen);
                                                blk[pos + 8 + nlen] = '\0';
                                                wsect(addr, blk);
                                                return;
                                        }
                                        ushort actual = ufs_reclen(cur_nlen);
                                        if(cur_rlen >= actual + reclen) {
                                                ushort slack =
                                                    cur_rlen - actual;
                                                ushort actual_le =
                                                    xshort(actual);
                                                ushort slack_le = xshort(slack);
                                                memcpy(blk + pos + 4,
                                                       &actual_le,
                                                       sizeof(actual_le));
                                                memset(blk + pos + actual, 0,
                                                       slack);
                                                memcpy(blk + pos + actual,
                                                       &ino_le, sizeof(ino_le));
                                                memcpy(blk + pos + actual + 4,
                                                       &slack_le,
                                                       sizeof(slack_le));
                                                memcpy(blk + pos + actual + 6,
                                                       &dtype, sizeof(dtype));
                                                memcpy(blk + pos + actual + 7,
                                                       &nlen, sizeof(nlen));
                                                memcpy(blk + pos + actual + 8,
                                                       name, nlen);
                                                blk[pos + actual + 8 + nlen] =
                                                    '\0';
                                                wsect(addr, blk);
                                                return;
                                        }
                                }
                                pos += cur_rlen;
                        }
                }
        }

        memset(blk, 0, sizeof(blk));
        ushort full_rlen = xshort((ushort) BSIZE);
        memcpy(record + 4, &full_rlen, sizeof(full_rlen));
        memcpy(blk, record, reclen);
        iappend(dirino, blk, BSIZE);
}

static uint create_subdir(uint parent_inum, const char *name)
{
        uint dirino = ialloc(T_DIR);

        ufs_dir_add_entry(dirino, dirino, T_DIR, ".");
        ufs_dir_add_entry(dirino, parent_inum, T_DIR, "..");
        ufs_dir_add_entry(parent_inum, dirino, T_DIR, name);
        return dirino;
}

static uint ensure_path_dir(uint rootino, const char *path)
{
        char copy[512];
        char *p, *tok;
        uint cur = rootino;

        if(!path || path[0] == '\0' || strcmp(path, "/") == 0)
                return rootino;

        snprintf(copy, sizeof(copy), "%s", path);
        p = copy;
        while(*p == '/')
                p++;

        while(*p != '\0') {
                char *slash = strchr(p, '/');
                if(slash)
                        *slash = '\0';
                tok = p;
                if(*tok != '\0') {
                        struct dinode din;
                        char blk[BSIZE];
                        uint off, found_ino = 0;

                        rinode(cur, &din);
                        for(off = 0; off < xint(din.st_size); off += BSIZE) {
                                uint pos = 0;
                                uint addr = inode_block_addr(&din, off / BSIZE);
                                if(addr == 0)
                                        continue;
                                rsect(addr, blk);
                                while(pos < BSIZE) {
                                        uint dino;
                                        ushort rlen;
                                        uchar nlen;
                                        memcpy(&dino, blk + pos, sizeof(dino));
                                        memcpy(&rlen, blk + pos + 4,
                                               sizeof(rlen));
                                        memcpy(&nlen, blk + pos + 7,
                                               sizeof(nlen));
                                        dino = xint(dino);
                                        rlen = xshort(rlen);
                                        if(rlen < UFS_DIR_HDR_SIZE + 4
                                           || pos + rlen > BSIZE)
                                                break;
                                        if(dino != 0 && nlen == strlen(tok) &&
                                           memcmp(blk + pos + 8, tok,
                                                  nlen) == 0) {
                                                found_ino = dino;
                                                break;
                                        }
                                        pos += rlen;
                                }
                                if(found_ino != 0)
                                        break;
                        }

                        if(found_ino != 0)
                                cur = found_ino;
                        else
                                cur = create_subdir(cur, tok);
                }
                if(!slash)
                        break;
                p = slash + 1;
                while(*p == '/')
                        p++;
        }

        return cur;
}

static void
add_file_to_dir(uint dirino, const char *host_path, const char *entry_name,
                int strip_lead_underscore)
{
        int fd, cc;
        uint inum;
        char buf[BSIZE];
        const char *name = entry_name;

        if(strip_lead_underscore && name[0] == '_')
                name += 1;

        if((fd = open(host_path, 0)) < 0)
                die(host_path);

        inum = ialloc(T_FILE);
        ufs_dir_add_entry(dirino, inum, T_FILE, name);

        while((cc = read(fd, buf, sizeof(buf))) > 0)
                iappend(inum, buf, cc);

        close(fd);
}

static void
populate_dir_from_host(uint xv6_dirino, const char *host_dir,
                       int strip_lead_underscore)
{
        DIR *d;
        struct dirent *ent;
        char fullpath[512];

        if(host_dir == NULL)
                return;

        d = opendir(host_dir);
        if(d == NULL)
                return;

        while((ent = readdir(d)) != NULL) {
                struct stat hst;

                if(strcmp(ent->d_name, ".") == 0
                   || strcmp(ent->d_name, "..") == 0)
                        continue;
                if(snprintf
                   (fullpath, sizeof(fullpath), "%s/%s", host_dir,
                    ent->d_name) >= (int) sizeof(fullpath))
                        die("path too long");
                if(stat(fullpath, &hst) < 0)
                        continue;
                if(S_ISREG(hst.st_mode))
                        add_file_to_dir(xv6_dirino, fullpath, ent->d_name,
                                        strip_lead_underscore);
        }

        closedir(d);
}

int main(int argc, char *argv[])
{
        int i, opt;
        uint rootino, binino = 0, etcino = 0, usrino = 0;
        char buf[BSIZE];
        const char *bindir = NULL;
        const char *etcdir = NULL;
        const char *usrdir = NULL;
        const char *extra_mappings[64];
        int nextra = 0;

        static_assert(sizeof(int) == 4, "Integers must be 4 bytes!");

        while((opt = getopt(argc, argv, "b:d:e:hn:s:u:")) != -1) {
                switch (opt) {
                case 'b':
                        bindir = optarg;
                        break;
                case 'd':
                        if(nextra < 64)
                                extra_mappings[nextra++] = optarg;
                        break;
                case 'e':
                        etcdir = optarg;
                        break;
                case 'h':
                        usage(argv[0], 0);
                        break;
                case 'n':
                        ninodes = atoi(optarg);
                        if(ninodes <= 0)
                                usage(argv[0], 1);
                        break;
                case 's':
                        fssize = atoi(optarg);
                        if(fssize <= 10)
                                usage(argv[0], 1);
                        break;
                case 'u':
                        usrdir = optarg;
                        break;
                default:
                        usage(argv[0], 1);
                }
        }

        argc -= optind;
        argv += optind;

        if(argc < 1)
                usage("newfs", 1);

        assert((BSIZE % sizeof(struct dinode)) == 0);

        nbitmap = fssize / BPB + 1;
        ninodeblocks = ninodes / IPB + 1;
        nmeta = 2 + nlog + ninodeblocks + nbitmap;
        nblocks = fssize - nmeta;
        assert(nblocks > 0);

        fsfd = open(argv[0], O_RDWR | O_CREAT | O_TRUNC, 0666);
        if(fsfd < 0)
                die(argv[0]);

        sb.magic = xint(FSMAGIC);
        sb.st_size = xint(fssize);
        sb.nblocks = xint(nblocks);
        sb.ninodes = xint(ninodes);
        sb.nlog = xint(nlog);
        sb.logstart = xint(2);
        sb.inodestart = xint(2 + nlog);
        sb.bmapstart = xint(2 + nlog + ninodeblocks);

        printf
            ("nmeta %d (boot, super, log blocks %u, inode blocks %u, bitmap blocks %u) blocks %d total %d\n",
             nmeta, nlog, ninodeblocks, nbitmap, nblocks, fssize);

        freeblock = nmeta;

        for(i = 0; i < fssize; i++)
                wsect(i, zeroes);

        memset(buf, 0, sizeof(buf));
        memmove(buf, &sb, sizeof(sb));
        wsect(1, buf);

        rootino = ialloc(T_DIR);
        assert(rootino == ROOTINO);

        ufs_dir_add_entry(rootino, rootino, T_DIR, ".");
        ufs_dir_add_entry(rootino, rootino, T_DIR, "..");

        if(bindir != NULL) {
                binino = ensure_path_dir(rootino, "/bin");
                populate_dir_from_host(binino, bindir, 1);
        }

        if(etcdir != NULL) {
                etcino = ensure_path_dir(rootino, "/etc");
                populate_dir_from_host(etcino, etcdir, 0);
        }

        if(usrdir != NULL) {
                usrino = ensure_path_dir(rootino, "/usr");
                populate_dir_from_host(usrino, usrdir, 0);
        }

        for(i = 0; i < nextra; i++) {
                char spec[512];
                char *colon;
                uint target_ino;

                snprintf(spec, sizeof(spec), "%s", extra_mappings[i]);
                colon = strchr(spec, ':');
                if(!colon)
                        continue;
                *colon = '\0';
                target_ino = ensure_path_dir(rootino, spec);
                populate_dir_from_host(target_ino, colon + 1, 0);
        }

        for(i = 1; i < argc; i++) {
                char *slash = strrchr(argv[i], '/');
                char *shortname = slash ? slash + 1 : argv[i];

                assert(index(shortname, '/') == 0);
                add_file_to_dir(rootino, argv[i], shortname, 1);
        }

        balloc(freeblock);

        exit(0);
}

void wsect(uint sec, void *buf)
{
        off_t off = (off_t) sec * BSIZE;
        if(lseek(fsfd, off, SEEK_SET) != off)
                die("lseek");
        if(write(fsfd, buf, BSIZE) != BSIZE)
                die("write");
}

void winode(uint inum, struct dinode *ip)
{
        char buf[BSIZE];
        uint bn;
        struct dinode *dip;

        bn = IBLOCK(inum, sb);
        rsect(bn, buf);
        dip = ((struct dinode *) buf) + (inum % IPB);
        *dip = *ip;
        wsect(bn, buf);
}

void rinode(uint inum, struct dinode *ip)
{
        char buf[BSIZE];
        uint bn;
        struct dinode *dip;

        bn = IBLOCK(inum, sb);
        rsect(bn, buf);
        dip = ((struct dinode *) buf) + (inum % IPB);
        *ip = *dip;
}

void rsect(uint sec, void *buf)
{
        off_t off = (off_t) sec * BSIZE;
        ssize_t n;
        if(lseek(fsfd, off, SEEK_SET) != off)
                die("lseek");
        n = read(fsfd, buf, BSIZE);
        if(n < 0)
                die("read");
        if(n == 0)
                memset(buf, 0, BSIZE);
        else if(n < BSIZE)
                memset((char *) buf + n, 0, (size_t) (BSIZE - n));
}

uint ialloc(ushort type)
{
        uint inum = freeinode++;
        struct dinode din;

        bzero(&din, sizeof(din));
        din.st_type = xshort(type);
        din.st_nlink = xshort(1);
        din.st_size = xint(0);
        winode(inum, &din);
        return inum;
}

void balloc(int used)
{
        uchar buf[BSIZE];
        int b, bi, blk;

        printf("balloc: first %d blocks have been allocated\n", used);
        assert(used <= fssize);

        for(b = 0; b < fssize; b += BPB) {
                bzero(buf, BSIZE);
                for(bi = 0; bi < BPB && (b + bi) < used; bi++) {
                        buf[bi / 8] |= (uchar) (0x1 << (bi % 8));
                }
                blk = (int) xint(sb.bmapstart) + (b / BPB);
                printf("balloc: write bitmap block at sector %d\n", blk);
                wsect((uint) blk, buf);
        }
}

#define min(a, b) ((a) < (b) ? (a) : (b))

void iappend(uint inum, void *xp, int n)
{
        char *p = (char *) xp;
        uint fbn, off, n1;
        struct dinode din;
        char buf[BSIZE];
        uint indirect[NINDIRECT];
        uint dindirect[NINDIRECT];
        uint tindirect[NINDIRECT];
        uint x;

        rinode(inum, &din);
        off = xint(din.st_size);
        while(n > 0) {
                fbn = off / BSIZE;
                assert(fbn < MAXFILE);
                if(fbn < UFS_NDADDR) {
                        if(xint(din.addrs[fbn]) == 0)
                                din.addrs[fbn] = xint(freeblock++);
                        x = xint(din.addrs[fbn]);
                } else if(fbn < UFS_NDADDR + NINDIRECT) {
                        uint s_slot = UFS_NDADDR;
                        if(xint(din.addrs[s_slot]) == 0)
                                din.addrs[s_slot] = xint(freeblock++);
                        rsect(xint(din.addrs[s_slot]), (char *) indirect);
                        if(indirect[fbn - UFS_NDADDR] == 0) {
                                indirect[fbn - UFS_NDADDR] = xint(freeblock++);
                                wsect(xint(din.addrs[s_slot]),
                                      (char *) indirect);
                        }
                        x = xint(indirect[fbn - UFS_NDADDR]);
                } else if(fbn < UFS_NDADDR + NINDIRECT + NDINDIRECT) {
                        uint d_slot = UFS_NDADDR + 1;
                        uint dbn = fbn - UFS_NDADDR - NINDIRECT;
                        uint idx1 = dbn / NINDIRECT;
                        uint idx2 = dbn % NINDIRECT;
                        uint l1;

                        if(xint(din.addrs[d_slot]) == 0)
                                din.addrs[d_slot] = xint(freeblock++);
                        rsect(xint(din.addrs[d_slot]), (char *) dindirect);
                        if(dindirect[idx1] == 0) {
                                dindirect[idx1] = xint(freeblock++);
                                wsect(xint(din.addrs[d_slot]),
                                      (char *) dindirect);
                        }
                        l1 = xint(dindirect[idx1]);
                        rsect(l1, (char *) indirect);
                        if(indirect[idx2] == 0) {
                                indirect[idx2] = xint(freeblock++);
                                wsect(l1, (char *) indirect);
                        }
                        x = xint(indirect[idx2]);
                } else {
                        uint t_slot = UFS_NDADDR + 2;
                        uint tbn = fbn - UFS_NDADDR - NINDIRECT - NDINDIRECT;
                        uint idx1 = tbn / NDINDIRECT;
                        uint rem1 = tbn % NDINDIRECT;
                        uint idx2 = rem1 / NINDIRECT;
                        uint idx3 = rem1 % NINDIRECT;
                        uint l1, l2;

                        if(xint(din.addrs[t_slot]) == 0)
                                din.addrs[t_slot] = xint(freeblock++);
                        rsect(xint(din.addrs[t_slot]), (char *) tindirect);
                        if(tindirect[idx1] == 0) {
                                tindirect[idx1] = xint(freeblock++);
                                wsect(xint(din.addrs[t_slot]),
                                      (char *) tindirect);
                        }
                        l1 = xint(tindirect[idx1]);
                        rsect(l1, (char *) dindirect);
                        if(dindirect[idx2] == 0) {
                                dindirect[idx2] = xint(freeblock++);
                                wsect(l1, (char *) dindirect);
                        }
                        l2 = xint(dindirect[idx2]);
                        rsect(l2, (char *) indirect);
                        if(indirect[idx3] == 0) {
                                indirect[idx3] = xint(freeblock++);
                                wsect(l2, (char *) indirect);
                        }
                        x = xint(indirect[idx3]);
                }
                n1 = min(n, (fbn + 1) * BSIZE - off);
                rsect(x, buf);
                bcopy(p, buf + off - (fbn * BSIZE), n1);
                wsect(x, buf);
                n -= n1;
                off += n1;
                p += n1;
        }
        din.st_size = xint(off);
        winode(inum, &din);
}

void die(const char *s)
{
        perror(s);
        exit(1);
}
