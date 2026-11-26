#ifndef _SYS_STAT_H_
#define _SYS_STAT_H_

#include <sys/types.h>
#include <sys/time.h>

/* Legacy xv6 node types */
#define T_DIR    1		// Directory
#define T_FILE   2		// File
#define T_DEVICE 3		// Device

/* 4.4BSD st_mode file type bits */
#define S_IFMT   0170000
#define S_IFIFO  0010000
#define S_IFCHR  0020000
#define S_IFDIR  0040000
#define S_IFBLK  0060000
#define S_IFREG  0100000
#define S_IFLNK  0120000
#define S_IFSOCK 0140000

#define S_ISFIFO(m) (((m) & S_IFMT) == S_IFIFO)
#define S_ISCHR(m)  (((m) & S_IFMT) == S_IFCHR)
#define S_ISDIR(m)  (((m) & S_IFMT) == S_IFDIR)
#define S_ISBLK(m)  (((m) & S_IFMT) == S_IFBLK)
#define S_ISREG(m)  (((m) & S_IFMT) == S_IFREG)
#define S_ISLNK(m)  (((m) & S_IFMT) == S_IFLNK)
#define S_ISSOCK(m) (((m) & S_IFMT) == S_IFSOCK)

#ifndef S_IRWXU
#define S_IRWXU 0000700
#define S_IRUSR 0000400
#define S_IWUSR 0000200
#define S_IXUSR 0000100
#endif

#ifndef S_ISUID
#define S_ISUID 0004000
#endif
#ifndef S_ISGID
#define S_ISGID 0002000
#endif
#ifndef S_ISVTX
#define S_ISVTX 0001000
#endif

#ifndef S_IRWXG
#define S_IRWXG 0000070
#define S_IRGRP 0000040
#define S_IWGRP 0000020
#define S_IXGRP 0000010
#endif

#ifndef S_IRWXO
#define S_IRWXO 0000007
#define S_IROTH 0000004
#define S_IWOTH 0000002
#define S_IXOTH 0000001
#endif

struct stat {
	uint st_dev;		// File system's disk device
	uint st_ino;		// Inode number
	short st_mode;		// Type and mode of file
	short st_nlink;		// Number of links to file
	uint st_size;		// Size of file in bytes
	uint st_uid;		// Owner user ID
	uint st_gid;		// Group ID
	time_t st_atime;	// Last access time
	time_t st_mtime;	// Last modification time
	time_t st_ctime;	// Last status change time
	struct timespec st_atim;
	struct timespec st_mtim;
	struct timespec st_ctim;
};

int fstat(int fd, struct stat *st);
int stat(const char *path, struct stat *st);

#endif				/* _SYS_STAT_H_ */
