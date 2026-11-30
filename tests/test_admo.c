/* test_admo.c - ad(), mo() and the register arithmetic of tierra.h
 * (docs/semantics.md, section 2; Phase 3, steps 5 and 8).
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */

#include "tierra.h"

#include <stdio.h>

int32_t SoupSize;
static int failures;

static void check(const char *what, int32_t got, int32_t want)
{   if (got != want)
    {   printf("FAIL %s: %d, expected %d\n", what, got, want);
        failures++;
    }
}

int main(int argc, char *argv[])
{   int32_t a;

    (void)argc;
    (void)argv;

    SoupSize = 60000;
    check("ad(0)", ad(0), 0);
    check("ad(59999)", ad(59999), 59999);
    check("ad(60000)", ad(60000), 0);
    check("ad(-1)", ad(-1), 59999);
    check("ad(-60000)", ad(-60000), 0);
    check("ad(-60001)", ad(-60001), 59999);
    check("ad(INT32_MAX)", ad(INT32_MAX), INT32_MAX % 60000);
    a = INT32_MIN;
    /* V6.02: -INT32_MIN wraps to INT32_MIN, INT32_MIN % 60000 is -23648,
     * and (60000 - -23648) % 60000 is 23648. Not the mathematical 36352. */
    check("ad(INT32_MIN)", ad(a), 23648);

    check("mo(7, 6)", mo(7, 6), 1);
    check("mo(-1, 6)", mo(-1, 6), 5);
    check("mo(-6, 6)", mo(-6, 6), 0);
    check("mo(INT32_MIN, 6)", mo(a, 6), (6 - (INT32_MIN % 6)) % 6);

    check("tadd32(INT32_MAX, 1)", tadd32(INT32_MAX, 1), INT32_MIN);
    check("tadd32(INT32_MIN, -1)", tadd32(INT32_MIN, -1), INT32_MAX);
    check("tmul32(0x10000, 0x10000)", tmul32(0x10000, 0x10000), 0);
    check("tmul32(2, INT32_MAX)", tmul32(2, INT32_MAX), -2);
    check("tneg32(INT32_MIN)", tneg32(INT32_MIN), INT32_MIN);
    check("tneg32(5)", tneg32(5), -5);
    check("tshl32(-1, 1)", tshl32(-1, 1), -2);
    check("tshl32(0x40000000, 1)", tshl32(0x40000000, 1), INT32_MIN);

    if (failures)
        return 1;
    printf("ad, mo and register arithmetic: all checks passed\n");
    return 0;
}
