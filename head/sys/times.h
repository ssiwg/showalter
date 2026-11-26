#ifndef _SYS_TIMES_H_
#define _SYS_TIMES_H_

#include <sys/types.h>

#ifndef _CLOCK_T_DECLARED
typedef long clock_t;
#define _CLOCK_T_DECLARED
#endif

struct tms {
	clock_t tms_utime;	/* user time */
	clock_t tms_stime;	/* system time */
	clock_t tms_cutime;	/* user time of children */
	clock_t tms_cstime;	/* system time of children */
};

clock_t times(struct tms *);

#endif				/* !_SYS_TIMES_H_ */
