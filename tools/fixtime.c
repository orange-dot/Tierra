/*
 * fixtime: a constant wall clock for comparing two Tierra runs byte for
 * byte (Phase 3b). Genebank archives with thread analysis data hold
 * wall-clock times that tools/ref-hash does not mask; with this preloaded,
 * two runs of the same build give identical files.
 *
 *   cc -O2 -shared -fPIC -o build/fixtime.so tools/fixtime.c
 *   LD_PRELOAD=$PWD/build/fixtime.so tierra si
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */
#include <sys/time.h>
#include <time.h>

#define FIXTIME 1700000000

time_t time(time_t *t)
{
    if (t)
        *t = FIXTIME;
    return FIXTIME;
}

int gettimeofday(struct timeval *tv, void *tz)
{
    (void)tz;              /* glibc declares tv nonnull */
    tv->tv_sec = FIXTIME;
    tv->tv_usec = 0;
    return 0;
}
