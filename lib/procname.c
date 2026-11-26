#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

static char __progname_buf[128] = "sh";
static char __proctitle_buf[256] = "sh";

const char *getprogname(void)
{
	return __progname_buf;
}

void setprogname(const char *progname)
{
	const char *slash;
	size_t len;

	if(progname == NULL) {
		__progname_buf[0] = '\0';
		return;
	}

	slash = strrchr(progname, '/');
	if(slash != NULL)
		progname = slash + 1;

	len = strlen(progname);
	if(len >= sizeof(__progname_buf))
		len = sizeof(__progname_buf) - 1;

	memcpy(__progname_buf, progname, len);
	__progname_buf[len] = '\0';
}

void setproctitle(const char *fmt, ...)
{
	va_list ap;
	size_t pos = 0;

	if(fmt == NULL) {
		if(__progname_buf[0] != '\0') {
			snprintf(__proctitle_buf, sizeof(__proctitle_buf), "%s",
				 __progname_buf);
		} else {
			__proctitle_buf[0] = '\0';
		}
		return;
	}

	if(fmt[0] == '-') {
		va_start(ap, fmt);
		vsnprintf(__proctitle_buf, sizeof(__proctitle_buf), fmt + 1,
			  ap);
		va_end(ap);
		setprogname(__proctitle_buf);
		return;
	}

	if(__progname_buf[0] != '\0') {
		size_t pfx_len = strlen(__progname_buf);
		if(pfx_len > sizeof(__proctitle_buf) - 3)
			pfx_len = sizeof(__proctitle_buf) - 3;
		memcpy(__proctitle_buf, __progname_buf, pfx_len);
		pos = pfx_len;
		__proctitle_buf[pos++] = ':';
		__proctitle_buf[pos++] = ' ';
	}

	va_start(ap, fmt);
	vsnprintf(__proctitle_buf + pos, sizeof(__proctitle_buf) - pos, fmt,
		  ap);
	va_end(ap);
}

pid_t getppid(void)
{
	pid_t pid = getpid();
	return (pid > 1) ? (pid - 1) : 1;
}
