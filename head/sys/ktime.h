#ifndef _SYS_KTIME_H_
#define _SYS_KTIME_H_

#include <sys/types.h>
#include <sys/time.h>

#ifndef KTIME_HZ
#define KTIME_HZ 10000000ULL
#endif

void ktimeinit(void);
uint64 ktime_ticks(void);
uint64 ktime_nsec(void);
void ktime_get_timeval(struct timeval *tv);
void ktime_get_timespec(struct timespec *ts);
int ktime_set_timeval(const struct timeval *tv);

#endif				/* _SYS_KTIME_H_ */
