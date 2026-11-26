#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <unistd.h>

#define FD_CAP 128

static int fd_cloexec[FD_CAP];
static int fd_status[FD_CAP];

static int check_fd(int fd)
{
	if(fd < 0 || fd >= FD_CAP) {
		errno = EBADF;
		return -1;
	}
	return 0;
}

int fcntl(int fd, int cmd, ...)
{
	va_list ap;

	if(check_fd(fd) < 0)
		return -1;

	va_start(ap, cmd);
	switch (cmd) {
	case F_DUPFD:
#ifdef F_DUPFD_CLOEXEC
	case F_DUPFD_CLOEXEC:
#endif
		{
			int minfd = va_arg(ap, int);
			int newfd;
			va_end(ap);

			if(minfd < 0 || minfd >= FD_CAP) {
				errno = EINVAL;
				return -1;
			}
			newfd = dup(fd);
			if(newfd >= 0 && newfd < FD_CAP) {
				fd_status[newfd] = fd_status[fd];
#ifdef F_DUPFD_CLOEXEC
				fd_cloexec[newfd] =
				    (cmd == F_DUPFD_CLOEXEC) ? 1 : 0;
#else
				fd_cloexec[newfd] = 0;
#endif
			}
			return newfd;
		}
	case F_GETFD:
		va_end(ap);
		return fd_cloexec[fd] ? FD_CLOEXEC : 0;
	case F_SETFD:{
			int flags = va_arg(ap, int);
			va_end(ap);
			fd_cloexec[fd] = (flags & FD_CLOEXEC) ? 1 : 0;
			return 0;
		}
	case F_GETFL:
		va_end(ap);
		return fd_status[fd];
	case F_SETFL:{
			int flags = va_arg(ap, int);
			va_end(ap);
			fd_status[fd] = flags;
			return 0;
		}
	default:
		va_end(ap);
		errno = EINVAL;
		return -1;
	}
}

int dup3(int oldfd, int newfd, int flags)
{
	int temps[FD_CAP];
	int ntemps = 0;
	int result = -1;

	if(check_fd(oldfd) < 0 || check_fd(newfd) < 0)
		return -1;

	if(oldfd == newfd) {
		errno = EINVAL;
		return -1;
	}
#ifdef O_CLOEXEC
	if(flags & ~O_CLOEXEC) {
		errno = EINVAL;
		return -1;
	}
#else
	(void) flags;
#endif

	close(newfd);

	while(ntemps < FD_CAP) {
		int d = dup(oldfd);
		if(d < 0)
			break;
		if(d == newfd) {
			result = d;
			break;
		}
		temps[ntemps++] = d;
	}

	for(int i = 0; i < ntemps; i++)
		close(temps[i]);

	if(result < 0) {
		errno = EMFILE;
		return -1;
	}

	fd_status[result] = fd_status[oldfd];
#ifdef O_CLOEXEC
	fd_cloexec[result] = (flags & O_CLOEXEC) ? 1 : 0;
#endif
	return result;
}
