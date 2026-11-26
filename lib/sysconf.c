#include <errno.h>
#include <limits.h>
#include <unistd.h>

long sysconf(int name)
{
	switch (name) {
#ifdef _SC_OPEN_MAX
	case _SC_OPEN_MAX:
#ifdef OPEN_MAX
		return (long) OPEN_MAX;
#else
		return 64L;
#endif
#endif
#ifdef _SC_PAGESIZE
	case _SC_PAGESIZE:
#ifdef PGSIZE
		return (long) PGSIZE;
#else
		return 4096L;
#endif
#endif
#if defined(_SC_PAGE_SIZE) && (!defined(_SC_PAGESIZE) || _SC_PAGE_SIZE != _SC_PAGESIZE)
	case _SC_PAGE_SIZE:
#ifdef PGSIZE
		return (long) PGSIZE;
#else
		return 4096L;
#endif
#endif
#ifdef _SC_CLK_TCK
	case _SC_CLK_TCK:
		return 100L;
#endif
#ifdef _SC_ARG_MAX
	case _SC_ARG_MAX:
#ifdef ARG_MAX
		return (long) ARG_MAX;
#else
		return 65536L;
#endif
#endif
#ifdef _SC_NGROUPS_MAX
	case _SC_NGROUPS_MAX:
#ifdef NGROUPS_MAX
		return (long) NGROUPS_MAX;
#else
		return 16L;
#endif
#endif
#ifdef _SC_CHILD_MAX
	case _SC_CHILD_MAX:
#ifdef CHILD_MAX
		return (long) CHILD_MAX;
#else
		return 64L;
#endif
#endif
#ifdef _SC_LINE_MAX
	case _SC_LINE_MAX:
#ifdef LINE_MAX
		return (long) LINE_MAX;
#else
		return 2048L;
#endif
#endif
	default:
#ifdef EINVAL
		errno = EINVAL;
#endif
		return -1L;
	}
}
