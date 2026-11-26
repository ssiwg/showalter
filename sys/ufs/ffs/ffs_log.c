#include <sys/types.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <sys/param.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/fs.h>
#include <sys/buf.h>
#include <sys/systm.h>

/*
 * Simple logging that allows concurrent FS system calls.
 *
 * A log transaction contains the updates of multiple FS system
 * calls. The logging system only commits when there are
 * no FS system calls active. Thus there is never
 * any reasoning required about whether a commit might
 * write an uncommitted system call's updates to disk.
 *
 * A system call should call begin_op()/end_op() to mark
 * its start and end. Usually begin_op() just increments
 * the count of in-progress FS system calls and returns.
 * But if it thinks the log is close to running out, it
 * sleeps until the last outstanding end_op() commits.
 *
 * The log is a physical re-do log containing disk blocks.
 * The on-disk log format:
 *   header block, containing block #s for block A, B, C, ...
 *   block A
 *   block B
 *   block C
 *   ...
 * Log appends are synchronous.
 */

/*
 * Contents of the header block, used for both the on-disk header block
 * and to keep track in memory of logged block# before commit.
 */
struct logheader {
	int n;
	int block[LOGBLOCKS];
};

struct log {
	struct spinlock lock;
	int start;
	int outstanding;	/* how many FS sys calls are executing. */
	int committing;		/* in commit(), please wait. */
	int dev;
	int ncommit;
	struct logheader lh;
};

static struct log fslog;

static void recover_from_log(void);
static void commit(void);

void
initlog(int dev, struct superblock *sb)
{
	if (sizeof(struct logheader) >= BSIZE)
		panic("initlog: too big logheader");

	initlock(&fslog.lock, "log");
	fslog.start = sb->logstart;
	fslog.dev = dev;
	recover_from_log();
}

/* Copy committed blocks from log to their home location */
static void
install_trans(int recovering)
{
	int tail;

	for (tail = 0; tail < fslog.lh.n; tail++) {
		if (recovering) {
			printf("recovering tail %d dst %d\n", tail,
			    fslog.lh.block[tail]);
		}
		struct buf *lbuf = bread(fslog.dev, fslog.start + tail + 1);
		struct buf *dbuf = bread(fslog.dev, fslog.lh.block[tail]);
		memmove(dbuf->data, lbuf->data, BSIZE);
		bwrite(dbuf);
		if (recovering == 0)
			bunpin(dbuf);
		brelse(lbuf);
		brelse(dbuf);
	}
}

/* Read the log header from disk into the in-memory log header */
static void
read_head(void)
{
	struct buf *buf = bread(fslog.dev, fslog.start);
	struct logheader *lh = (struct logheader *)(buf->data);
	int i;

	fslog.lh.n = lh->n;
	for (i = 0; i < fslog.lh.n; i++) {
		fslog.lh.block[i] = lh->block[i];
	}
	brelse(buf);
}

/*
 * Write in-memory log header to disk.
 * This is the true point at which the
 * current transaction commits.
 */
static void
write_head(void)
{
	struct buf *buf = bread(fslog.dev, fslog.start);
	struct logheader *hb = (struct logheader *)(buf->data);
	int i;

	hb->n = fslog.lh.n;
	for (i = 0; i < fslog.lh.n; i++) {
		hb->block[i] = fslog.lh.block[i];
	}
	bwrite(buf);
	brelse(buf);
}

static void
recover_from_log(void)
{
	read_head();
	install_trans(1);	/* if committed, copy from log to disk */
	fslog.lh.n = 0;
	write_head();		/* clear the log */
}

/* called at the start of each FS system call. */
void
begin_op(void)
{
	acquire(&fslog.lock);
	while (1) {
		if (fslog.committing) {
			sleep_prepare(&fslog);
			release(&fslog.lock);
			sleep();
			acquire(&fslog.lock);
		} else if (fslog.lh.n + (fslog.outstanding + 1) * MAXOPBLOCKS >
		    LOGBLOCKS) {
			/* this op might exhaust log space; wait for commit. */
			sleep_prepare(&fslog);
			release(&fslog.lock);
			sleep();
			acquire(&fslog.lock);
		} else {
			fslog.outstanding += 1;
			release(&fslog.lock);
			break;
		}
	}
}

/*
 * called at the end of each FS system call.
 * commits if this was the last outstanding operation.
 */
void
end_op(void)
{
	int do_commit = 0;

	acquire(&fslog.lock);
	fslog.outstanding -= 1;
	if (fslog.committing)
		panic("log.committing");
	if (fslog.outstanding == 0) {
		do_commit = 1;
		fslog.committing = 1;
	} else {
		/*
		 * begin_op() may be waiting for log space,
		 * and decrementing log.outstanding has decreased
		 * the amount of reserved space.
		 */
		wakeup(&fslog);
	}
	release(&fslog.lock);

	if (do_commit) {
		/*
		 * call commit w/o holding locks, since not allowed
		 * to sleep with locks.
		 */
		commit();
		acquire(&fslog.lock);
		fslog.committing = 0;
		fslog.ncommit += 1;
		wakeup(&fslog);
		release(&fslog.lock);
	}
}

/* Copy modified blocks from cache to log. */
static void
write_log(void)
{
	int tail;

	for (tail = 0; tail < fslog.lh.n; tail++) {
		struct buf *to = bread(fslog.dev, fslog.start + tail + 1);
		struct buf *from = bread(fslog.dev, fslog.lh.block[tail]);
		memmove(to->data, from->data, BSIZE);
		bwrite(to);
		brelse(from);
		brelse(to);
	}
}

static void
commit(void)
{
	if (fslog.lh.n > 0) {
		write_log();		/* Write modified blocks from cache to log */
		write_head();		/* Write header to disk -- the real commit */
		install_trans(0);	/* Now install writes to home locations */
		fslog.lh.n = 0;
		write_head();		/* Erase the transaction from the log */
	}
}

/*
 * Caller has modified b->data and is done with the buffer.
 * Record the block number and pin in the cache by increasing refcnt.
 * commit()/write_log() will do the disk write.
 *
 * log_write() replaces bwrite(); a typical use is:
 *   bp = bread(...)
 *   modify bp->data[]
 *   log_write(bp)
 *   brelse(bp)
 */
void
log_write(struct buf *b)
{
	int i;

	acquire(&fslog.lock);
	if (fslog.lh.n >= LOGBLOCKS)
		panic("too big a transaction");
	if (fslog.outstanding < 1)
		panic("log_write outside of trans");

	for (i = 0; i < fslog.lh.n; i++) {
		if (fslog.lh.block[i] == b->blockno)	/* log absorption */
			break;
	}
	fslog.lh.block[i] = b->blockno;
	if (i == fslog.lh.n) {	/* Add new block to log? */
		bpin(b);
		fslog.lh.n++;
	}
	release(&fslog.lock);
}

uint64
sys_sync(void)
{
	acquire(&fslog.lock);
	if (fslog.committing || fslog.outstanding > 0) {
		int n = fslog.ncommit + 1;
		while (fslog.ncommit < n) {
			sleep_prepare(&fslog);
			release(&fslog.lock);
			sleep();
			acquire(&fslog.lock);
		}
	}
	release(&fslog.lock);
	return (0);
}
