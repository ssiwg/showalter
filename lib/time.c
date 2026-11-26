#include <sys/time.h>
#include <unistd.h>
#include <time.h>

static struct tm _tm_buf;

static int _is_leap_year(int year)
{
	return ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
}

static int _month_days(int year, int mon)
{
	static const int mdays[12] = {
		31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
	};
	if(mon == 1 && _is_leap_year(year))
		return 29;
	if(mon < 0 || mon > 11)
		return 30;
	return mdays[mon];
}

int gettimeofday(struct timeval *tv, void *tz)
{
	int ticks;

	(void) tz;
	if(!tv)
		return -1;
	ticks = uptime();
	if(ticks < 0)
		ticks = 0;
	/* Approximate 100 Hz tick rate if exact hz isn't exposed yet */
	tv->tv_sec = (time_t) (ticks / 100);
	tv->tv_usec = (suseconds_t) ((ticks % 100) * 10000);
	return 0;
}

int clock_gettime(int clk_id, struct timespec *ts)
{
	struct timeval tv;

	(void) clk_id;
	if(!ts || gettimeofday(&tv, 0) < 0)
		return -1;
	ts->tv_sec = tv.tv_sec;
	ts->tv_nsec = tv.tv_usec * 1000L;
	return 0;
}

time_t time(time_t *tloc)
{
	struct timeval tv;

	if(gettimeofday(&tv, 0) < 0)
		return (time_t) - 1;
	if(tloc)
		*tloc = tv.tv_sec;
	return tv.tv_sec;
}

struct tm *gmtime_r(const time_t *timep, struct tm *result)
{
	long long secs;
	long long days;
	long long rem;
	int year = 1970;
	int mon;

	if(!timep || !result)
		return NULL;

	secs = (long long) (*timep);
	days = secs / 86400LL;
	rem = secs % 86400LL;
	if(rem < 0) {
		rem += 86400LL;
		days -= 1;
	}

	result->tm_hour = (int) (rem / 3600LL);
	rem %= 3600LL;
	result->tm_min = (int) (rem / 60LL);
	result->tm_sec = (int) (rem % 60LL);
	result->tm_wday = (int) (((days + 4LL) % 7LL + 7LL) % 7LL);

	if(days >= 0) {
		for(;;) {
			long long ydays = _is_leap_year(year) ? 366LL : 365LL;
			if(days < ydays)
				break;
			days -= ydays;
			year++;
		}
	} else {
		for(;;) {
			long long ydays;
			year--;
			ydays = _is_leap_year(year) ? 366LL : 365LL;
			days += ydays;
			if(days >= 0)
				break;
		}
	}

	result->tm_year = year - 1900;
	result->tm_yday = (int) days;

	for(mon = 0; mon < 11; mon++) {
		int md = _month_days(year, mon);
		if(days < md)
			break;
		days -= md;
	}
	result->tm_mon = mon;
	result->tm_mday = (int) days + 1;
	result->tm_isdst = 0;
	result->tm_gmtoff = 0;
	result->tm_zone = "UTC";
	return result;
}

struct tm *gmtime(const time_t *timep)
{
	return gmtime_r(timep, &_tm_buf);
}

struct tm *localtime_r(const time_t *timep, struct tm *result)
{
	return gmtime_r(timep, result);
}

struct tm *localtime(const time_t *timep)
{
	return localtime_r(timep, &_tm_buf);
}

size_t strftime(char *s, size_t max, const char *format, const struct tm *tm)
{
	static const char *wdays[7] = {
		"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
	};
	static const char *months[12] = {
		"Jan", "Feb", "Mar", "Apr", "May", "Jun",
		"Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
	};
	size_t pos = 0;

	if(s == NULL || max == 0 || format == NULL || tm == NULL)
		return 0;

	while(*format != '\0' && pos + 1 < max) {
		char tmp[32];
		const char *ins = NULL;

		if(*format != '%') {
			s[pos++] = *format++;
			continue;
		}
		format++;
		if(*format == '\0')
			break;

		switch (*format) {
		case '%':
			s[pos++] = '%';
			break;
		case 'a':
			ins =
			    wdays[(tm->tm_wday >= 0
				   && tm->tm_wday < 7) ? tm->tm_wday : 0];
			break;
		case 'b':
		case 'h':
			ins =
			    months[(tm->tm_mon >= 0
				    && tm->tm_mon < 12) ? tm->tm_mon : 0];
			break;
		case 'd':
			snprintf(tmp, sizeof(tmp), "%02d", tm->tm_mday);
			ins = tmp;
			break;
		case 'H':
			snprintf(tmp, sizeof(tmp), "%02d", tm->tm_hour);
			ins = tmp;
			break;
		case 'I':{
				int h12 = tm->tm_hour % 12;
				if(h12 == 0)
					h12 = 12;
				snprintf(tmp, sizeof(tmp), "%02d", h12);
				ins = tmp;
				break;
			}
		case 'm':
			snprintf(tmp, sizeof(tmp), "%02d", tm->tm_mon + 1);
			ins = tmp;
			break;
		case 'M':
			snprintf(tmp, sizeof(tmp), "%02d", tm->tm_min);
			ins = tmp;
			break;
		case 'p':
			ins = (tm->tm_hour >= 12) ? "PM" : "AM";
			break;
		case 'S':
			snprintf(tmp, sizeof(tmp), "%02d", tm->tm_sec);
			ins = tmp;
			break;
		case 'Y':
			snprintf(tmp, sizeof(tmp), "%04d", tm->tm_year + 1900);
			ins = tmp;
			break;
		default:
			s[pos++] = '%';
			if(pos + 1 < max)
				s[pos++] = *format;
			break;
		}

		if(ins != NULL) {
			while(*ins != '\0' && pos + 1 < max)
				s[pos++] = *ins++;
		}
		format++;
	}

	s[pos] = '\0';
	return pos;
}
