#ifndef _SYS_UIO_H_
#define _SYS_UIO_H_

#include <sys/types.h>
#include <stddef.h>

#ifndef _SSIZE_T_DECLARED
typedef __PTRDIFF_TYPE__ ssize_t;
#define _SSIZE_T_DECLARED
#endif

struct iovec {
	void *iov_base;
	size_t iov_len;
};

ssize_t readv(int, const struct iovec *, int);
ssize_t writev(int, const struct iovec *, int);

#endif				/* !_SYS_UIO_H_ */
