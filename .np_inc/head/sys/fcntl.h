#ifndef _SYS_FCNTL_H_
#define _SYS_FCNTL_H_

/*
 * 4.4BSD-compatible file control flags and fcntl() commands.
 */

/* Access modes (bottom 2 bits, matching 4.4BSD O_ACCMODE) */
#define O_RDONLY    0x0000	/* open for reading only */
#define O_WRONLY    0x0001	/* open for writing only */
#define O_RDWR      0x0002	/* open for reading and writing */
#define O_ACCMODE   0x0003	/* mask for file access modes */

/* File status flags (shared across duplicated file descriptions) */
#define O_NONBLOCK  0x0004	/* no delay */
#define O_NDELAY    O_NONBLOCK	/* compatibility synonym */
#define O_APPEND    0x0008	/* set append mode */
#define O_ASYNC     0x0040	/* signal pgrp when data ready */
#define O_FSYNC     0x0080	/* synchronous writes */
#define O_SYNC      O_FSYNC	/* POSIX synonym */
#define O_NOFOLLOW  0x0100	/* do not follow symlinks */

/* Open-time creation/truncation flags */
#define O_CREAT     0x0200	/* create if nonexistent */
#define O_CREATE    O_CREAT	/* xv6 compatibility alias */
#define O_TRUNC     0x0400	/* truncate to zero length */
#define O_EXCL      0x0800	/* error if already exists */
#define O_SHLOCK    0x0010	/* open with shared file lock */
#define O_EXLOCK    0x0020	/* open with exclusive file lock */

/* Descriptor-private flags */
#define O_CLOEXEC   0x00010000	/* close-on-exec flag */
#define FD_CLOEXEC  1		/* fcntl() FD flag value */

/* fcntl() commands (4.4BSD numbering) */
#define F_DUPFD     0		/* duplicate file descriptor */
#define F_GETFD     1		/* get close-on-exec flag */
#define F_SETFD     2		/* set close-on-exec flag */
#define F_GETFL     3		/* get file status flags */
#define F_SETFL     4		/* set file status flags */
#define F_GETOWN    5		/* get SIGIO/SIGURG owner */
#define F_SETOWN    6		/* set SIGIO/SIGURG owner */
#define F_GETLK     7		/* get record-locking information */
#define F_SETLK     8		/* set record-locking information */
#define F_SETLKW    9		/* F_SETLK; wait if blocked */
#define F_DUP2FD    10		/* duplicate to specific fd */
#define F_DUPFD_CLOEXEC 17	/* F_DUPFD with FD_CLOEXEC set */

/* Advisory record lock types (struct flock) */
#define F_RDLCK     1		/* shared or read lock */
#define F_UNLCK     2		/* unlock */
#define F_WRLCK     3		/* exclusive or write lock */

/* flock() operation flags */
#define LOCK_SH     0x01	/* shared file lock */
#define LOCK_EX     0x02	/* exclusive file lock */
#define LOCK_NB     0x04	/* don't block when locking */
#define LOCK_UN     0x08	/* unlock file */

/* lseek() whence values */
#ifndef SEEK_SET
#define SEEK_SET    0		/* set file offset to offset */
#define SEEK_CUR    1		/* set file offset to current plus offset */
#define SEEK_END    2		/* set file offset to EOF plus offset */
#endif

#ifndef _OFF_T_DECLARED
typedef long off_t;
#define _OFF_T_DECLARED
#endif

#ifndef _PID_T_DECLARED
typedef int pid_t;
#define _PID_T_DECLARED
#endif

struct flock {
	off_t l_start;		/* starting offset */
	off_t l_len;		/* len = 0 means until end of file */
	pid_t l_pid;		/* lock owner (returned by F_GETLK) */
	short l_type;		/* lock type: read/write, etc. */
	short l_whence;		/* type of l_start (SEEK_SET/CUR/END) */
};

#endif				/* _SYS_FCNTL_H_ */
