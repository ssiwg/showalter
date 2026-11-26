#ifndef _TIME_H_
#define _TIME_H_

#include <sys/types.h>
#include <stddef.h>

#ifndef _TIME_T_DECLARED
typedef long time_t;
#define _TIME_T_DECLARED
#endif

#ifndef _CLOCK_T_DECLARED
typedef long clock_t;
#define _CLOCK_T_DECLARED
#endif

#define CLOCKS_PER_SEC 1000000L

struct tm {
	int tm_sec;		/* seconds after the minute [0-60] */
	int tm_min;		/* minutes after the hour [0-59] */
	int tm_hour;		/* hours since midnight [0-23] */
	int tm_mday;		/* day of the month [1-31] */
	int tm_mon;		/* months since January [0-11] */
	int tm_year;		/* years since 1900 */
	int tm_wday;		/* days since Sunday [0-6] */
	int tm_yday;		/* days since January 1 [0-365] */
	int tm_isdst;		/* Daylight Savings Time flag */
	long tm_gmtoff;		/* offset from UTC in seconds */
	const char *tm_zone;	/* timezone abbreviation */
};

time_t time(time_t * tloc);
clock_t clock(void);
struct tm *gmtime(const time_t * timep);
struct tm *gmtime_r(const time_t * timep, struct tm *result);
struct tm *localtime(const time_t * timep);
struct tm *localtime_r(const time_t * timep, struct tm *result);
time_t mktime(struct tm *tm);
size_t strftime(char *s, size_t max, const char *format, const struct tm *tm);

#endif				/* !_TIME_H_ */
