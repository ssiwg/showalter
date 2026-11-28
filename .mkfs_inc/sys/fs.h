#ifndef _SYS_FS_H_
#define _SYS_FS_H_

// On-disk file system format.
// Both the kernel and user programs use this header file.

#include <sys/sleeplock.h>

#define ROOTINO 1		// root i-number
#define BSIZE   1024		// block size

struct superblock {
	uint magic;		// Must be FSMAGIC
	uint st_size;		// Size of file system image (blocks)
	uint nblocks;		// Number of data blocks
	uint ninodes;		// Number of inodes.
	uint nlog;		// Number of log blocks
	uint logstart;		// Block number of first log block
	uint inodestart;	// Block number of first inode block
	uint bmapstart;		// Block number of first free map block
};

#define FSMAGIC 0x10203040

#define UFS_NDADDR        12
#define UFS_NIADDR        3
#define ADDR_SLOTS        (UFS_NDADDR + UFS_NIADDR)
#define NDIRECT           UFS_NDADDR
#define NINDIRECT         (BSIZE / sizeof(uint))
#define NDINDIRECT        (NINDIRECT * NINDIRECT)
#define NTINDIRECT        (NINDIRECT * NINDIRECT * NINDIRECT)
#define MAXFILE           (UFS_NDADDR + NINDIRECT + NDINDIRECT + NTINDIRECT)
#define DBL_INDIRECT_SLOT (UFS_NDADDR + 1)
#define TPL_INDIRECT_SLOT (UFS_NDADDR + 2)
#define NLINK_MAX         32767	// nlink is a short; refuse links past its maximum

// On-disk inode structure
struct dinode {
	union {
		short st_mode;	// File mode / type (kernel)
		short st_type;	// File type (mkfs)
	};
	short major;		// Major device number (T_DEVICE only)
	short minor;		// Minor device number (T_DEVICE only)
	short st_nlink;		// Number of links to inode in file system
	uint st_size;		// Size of file (bytes)
	uint st_uid;		// Owner user ID
	uint st_gid;		// Group ID
	uint addrs[ADDR_SLOTS];	// Data block addresses (12 direct + 3 indirect)
	uint st_atime;		// Last access time
	uint st_mtime;		// Last modification time
	uint st_ctime;		// Last status change time
	uint pad[9];		// Pad to 128 bytes (8 dinodes per 1024-byte block)
};

struct inode {
	uint dev;		// Device number
	uint inum;		// Inode number
	int ref;		// Reference count
	int valid;		// Inode has been read from disk?
	struct sleeplock lock;	// Protects everything below here
	short type;		// Copy of disk inode type / mode
	short major;
	short minor;
	short nlink;
	uint size;
	uint uid;
	uint gid;
	uint atime;
	uint mtime;
	uint ctime;
	uint addrs[ADDR_SLOTS];
};

// Inodes per block.
#define IPB (BSIZE / sizeof(struct dinode))

// Block containing inode i
#define IBLOCK(i, sb) ((i) / IPB + (sb).inodestart)

// Bitmap bits per block
#define BPB (BSIZE * 8)

// Block of free map containing bit for block b
#define BBLOCK(b, sb) ((b) / BPB + (sb).bmapstart)

// Directory is a file containing a sequence of dirent structures.
#define DIRSIZ 14

struct fs_dirent {
	ushort inum;
	char name[DIRSIZ] __attribute__((nonstring));
};

#ifndef _POSIX_DIRENT_H
struct dirent {
	ushort inum;
	char name[DIRSIZ] __attribute__((nonstring));
};
#endif

#endif				/* _SYS_FS_H_ */
