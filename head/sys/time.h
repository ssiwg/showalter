#ifndef _SYS_TIME_H_
#define _SYS_TIME_H_

#include <sys/types.h>

#ifndef _TIME_T_DECLARED
typedef long time_t;
#define _TIME_T_DECLARED
#endif

#ifndef _SUSECONDS_T_DECLARED
typedef long suseconds_t;
#define _SUSECONDS_T_DECLARED
#endif

#ifndef KTIME_HZ
#define KTIME_HZ 10000000ULL
#endif

#ifndef CLOCK_REALTIME
#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1
#endif

#ifndef _STRUCT_TIMEVAL_DECLARED
struct timeval {
	time_t tv_sec;
	suseconds_t tv_usec;
};
#define _STRUCT_TIMEVAL_DECLARED
#endif

#ifndef _STRUCT_TIMESPEC_DECLARED
struct timespec {
	time_t tv_sec;
	long tv_nsec;
};
#define _STRUCT_TIMESPEC_DECLARED
#endif

#ifndef timercmp
#define timercmp(tvp, uvp, cmp) \
        (((tvp)->tv_sec == (uvp)->tv_sec) ? \
         ((tvp)->tv_usec cmp (uvp)->tv_usec) : \
         ((tvp)->tv_sec cmp (uvp)->tv_sec))
#endif

int gettimeofday(struct timeval *, void *);
int clock_gettime(int, struct timespec *);
time_t time(time_t *);

#ifndef timespeccmp
#define timespeccmp(a, b, cmp) \
        (((a)->tv_sec == (b)->tv_sec) ? \
         ((a)->tv_nsec cmp (b)->tv_nsec) : \
         ((a)->tv_sec cmp (b)->tv_sec))
#endif

#ifndef TIMEVAL_TO_TIMESPEC
#define TIMEVAL_TO_TIMESPEC(tv, ts) do {                \
        (ts)->tv_sec = (tv)->tv_sec;                    \
        (ts)->tv_nsec = (tv)->tv_usec * 1000L;          \
} while (0)
#endif

#ifndef timerclear
#define timerclear(tvp) do {                            \
        (tvp)->tv_sec = (tvp)->tv_usec = 0;             \
} while (0)
#endif

#ifndef timeradd
#define timeradd(a, b, res) do {                        \
        (res)->tv_sec = (a)->tv_sec + (b)->tv_sec;      \
        (res)->tv_usec = (a)->tv_usec + (b)->tv_usec;   \
        if ((res)->tv_usec >= 1000000L) {               \
                (res)->tv_sec++;                        \
                (res)->tv_usec -= 1000000L;             \
        }                                               \
} while (0)
#endif

#ifndef timersub
#define timersub(a, b, res) do {                        \
        (res)->tv_sec = (a)->tv_sec - (b)->tv_sec;      \
        (res)->tv_usec = (a)->tv_usec - (b)->tv_usec;   \
        if ((res)->tv_usec < 0) {                       \
                (res)->tv_sec--;                        \
                (res)->tv_usec += 1000000L;             \
        }                                               \
} while (0)
#endif

#ifndef timespecsub
#define timespecsub(a, b, res) do {                     \
        (res)->tv_sec = (a)->tv_sec - (b)->tv_sec;      \
        (res)->tv_nsec = (a)->tv_nsec - (b)->tv_nsec;   \
        if ((res)->tv_nsec < 0) {                       \
                (res)->tv_sec--;                        \
                (res)->tv_nsec += 1000000000L;          \
        }                                               \
} while (0)
#endif

#endif				/* _SYS_TIME_H_ */
