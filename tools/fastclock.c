/*
 * fastclock: a wall clock that runs one second per call, for gate G7
 * (tools/compare-multi). Nothing a creature can sense may depend on the
 * wall clock (D15): a run under this clock must equal a run under the
 * real one.
 *
 *   cc -O2 -shared -fPIC -o build/fastclock.so tools/fastclock.c
 *   LD_PRELOAD=$PWD/build/fastclock.so tierra si
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */
#include <sys/time.h>
#include <time.h>

static time_t now = 1700000000;

time_t time(time_t *t)
{
    time_t v = now++;

    if (t)
        *t = v;
    return v;
}

int gettimeofday(struct timeval *tv, void *tz)
{
    (void)tz;              /* glibc declares tv nonnull */
    tv->tv_sec = now++;
    tv->tv_usec = 0;
    return 0;
}
