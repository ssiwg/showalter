#ifndef _FCNTL_H_
#define _FCNTL_H_

#include <sys/fcntl.h>

#ifndef F_DUPFD
#define F_DUPFD 0
#define F_GETFD 1
#define F_SETFD 2
#define F_GETFL 3
#define F_SETFL 4
#endif

#ifndef F_MAXFD
#define F_MAXFD         10
#endif

#ifndef FD_CLOEXEC
#define FD_CLOEXEC 1
#endif

int open(const char *, int, ...);
int fcntl(int, int, ...);

#endif				/* _FCNTL_H_ */
