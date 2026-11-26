#include <sys/types.h>
#include <sys/param.h>
#include <sys/spinlock.h>
#include <sys/time.h>
#include <sys/ktime.h>
#include <hal.h>

static struct spinlock ktime_lock;
static uint64 ktime_base_ticks = 0;
static uint64 ktime_epoch_usec = 0;     /* epoch offset in microseconds */

static inline uint64
r_time_csr(void)
{
        return hal_clint_mtime();
}

void
ktimeinit(void)
{
        initlock(&ktime_lock, "ktime");
        acquire(&ktime_lock);
        ktime_base_ticks = r_time_csr();
        ktime_epoch_usec = 0;
        release(&ktime_lock);
}

uint64
ktime_ticks(void)
{
        uint64 now, delta;

        acquire(&ktime_lock);
        now = r_time_csr();
        delta = (now >= ktime_base_ticks) ? (now - ktime_base_ticks) : 0ULL;
        release(&ktime_lock);
        return delta;
}

uint64
ktime_nsec(void)
{
        uint64 ticks = ktime_ticks();
        uint64 sec = ticks / KTIME_HZ;
        uint64 rem = ticks % KTIME_HZ;

        return sec * 1000000000ULL + (rem * 1000000000ULL) / KTIME_HZ;
}

void
ktime_get_timeval(struct timeval *tv)
{
        uint64 ticks, elapsed_usec, total_usec;

        if (!tv)
                return;
        acquire(&ktime_lock);
        ticks = r_time_csr();
        if (ticks >= ktime_base_ticks)
                ticks -= ktime_base_ticks;
        else
                ticks = 0ULL;
        elapsed_usec = (ticks / KTIME_HZ) * 1000000ULL +
            ((ticks % KTIME_HZ) * 1000000ULL) / KTIME_HZ;
        total_usec = ktime_epoch_usec + elapsed_usec;
        release(&ktime_lock);

        tv->tv_sec = (time_t)(total_usec / 1000000ULL);
        tv->tv_usec = (suseconds_t)(total_usec % 1000000ULL);
}

void
ktime_get_timespec(struct timespec *ts)
{
        uint64 ns;

        if (!ts)
                return;
        ns = ktime_nsec();
        ts->tv_sec = (time_t)(ns / 1000000000ULL);
        ts->tv_nsec = (long)(ns % 1000000000ULL);
}

int
ktime_set_timeval(const struct timeval *tv)
{
        uint64 ticks, elapsed_usec, target_usec;

        if (!tv || tv->tv_sec < 0 || tv->tv_usec < 0 || tv->tv_usec >= 1000000)
                return -1;

        target_usec = (uint64)tv->tv_sec * 1000000ULL + (uint64)tv->tv_usec;

        acquire(&ktime_lock);
        ticks = r_time_csr();
        if (ticks >= ktime_base_ticks)
                ticks -= ktime_base_ticks;
        else
                ticks = 0ULL;
        elapsed_usec = (ticks / KTIME_HZ) * 1000000ULL +
            ((ticks % KTIME_HZ) * 1000000ULL) / KTIME_HZ;
        ktime_epoch_usec = (target_usec >= elapsed_usec) ?
            (target_usec - elapsed_usec) : 0ULL;
        release(&ktime_lock);

        return 0;
}
