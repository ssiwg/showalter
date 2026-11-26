/*-
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Userland wrapper for the kernel SYS_ps process table snapshot.
 */

#include <sys/types.h>
#include <sys/syscall.h>
#include <errno.h>

#ifndef PS_COMM_LEN
#define PS_COMM_LEN 32
#endif

#ifndef PS_TTY_LEN
#define PS_TTY_LEN 16
#endif

struct kps_info {
	int pid;
	int ppid;
	int uid;
	int state;
	uint64 vsz_kb;
	uint64 rss_kb;
	uint64 ticks;
	char tty[PS_TTY_LEN];
	char comm[PS_COMM_LEN];
};

static long sys_ps_raw(void *buf, int max)
{
#if defined(__riscv)
	register long a0 __asm__("a0") = (long) buf;
	register long a1 __asm__("a1") = (long) max;
	register long a7 __asm__("a7") = SYS_ps;

	__asm__ volatile ("ecall":"+r" (a0)
			  :"r"(a1), "r"(a7)
			  :"memory");
	return a0;
#else
	(void) buf;
	(void) max;
	errno = ENOSYS;
	return -1;
#endif
}

int ps_snapshot(struct kps_info *buf, int max)
{
	long rc;

	if(buf == 0 || max <= 0) {
		errno = EINVAL;
		return -1;
	}

	rc = sys_ps_raw(buf, max);
	if(rc < 0) {
		errno = ENOSYS;
		return -1;
	}

	return (int) rc;
}
