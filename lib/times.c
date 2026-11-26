#include <sys/types.h>
#include <sys/times.h>

extern int uptime(void);

clock_t times(struct tms *buf)
{
	clock_t now = (clock_t) uptime();

	if(buf != (struct tms *) 0) {
		buf->tms_utime = now;
		buf->tms_stime = 0;
		buf->tms_cutime = 0;
		buf->tms_cstime = 0;
	}
	return now;
}
