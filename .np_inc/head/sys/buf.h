#ifndef _SYS_BUF_H_
#define _SYS_BUF_H_

#include <sys/sleeplock.h>
#include <sys/fs.h>

struct buf {
	int valid;		// has data been read from disk?
	int disk;		// does disk "own" buf?
	uint dev;
	uint blockno;
	struct sleeplock lock;
	uint refcnt;
	struct buf *prev;	// LRU cache list
	struct buf *next;
	uchar data[BSIZE];
};

#endif				/* _SYS_BUF_H_ */
