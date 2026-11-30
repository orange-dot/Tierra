/* @(#)portable.h       1.2 12/15/94 */
/* portable.h 30-3-98 definitions for portability */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */
/*
   #ifndef lint
   static char     sccsid[] = "@(#)portable.h 1.30     11/16/91";
   #endif
 */

#include "license.h"

#ifndef PORTABLE_H
#define PORTABLE_H







#ifdef HAVE_LIMITS_H
#include <limits.h>
#endif /* HAVE_LIMITS_H */

#ifdef __GNUC__
#define ANSI
#else
#endif /* __GNUC__ */

#define Hp     *
#define Fp     *
#define Np     *
/* V6.02 had its own integer types here: I8s, I8u, I16s, I16u, I32s,
 * I32u, and N16u and N32u for values in network byte order. Phase 3,
 * step 3, replaced them with the <stdint.h> types of the same width:
 * int8_t, uint8_t, int16_t, uint16_t, int32_t, uint32_t. */
#include <stdint.h>







#define  I8U_MAX  ((uint8_t) (~0))
#define  I8S_MAX  ((int8_t) ( I8U_MAX >> 1))
#define I16U_MAX ((uint16_t) (~0))
#define I16S_MAX ((int16_t) (I16U_MAX >> 1))
#define I32U_MAX ((uint32_t) (~0))
#define I32S_MAX ((int32_t) (I32U_MAX >> 1))
#define INTU_MAX  ((unsigned int)(~0))
#define INTS_MAX  ((int)(INTU_MAX>>1))


/* TARRAYSIZE(a) is sizeof(a) for an array, and does not compile for a
 * pointer, whose sizeof would be wrong as a buffer size (Phase 3, step 7). */
#define TARRAYSIZE(a) (sizeof(a) + 0 * sizeof(struct { \
    static_assert(!__builtin_types_compatible_p(typeof(a), \
        typeof(&(a)[0])), "TARRAYSIZE needs an array"); int tarray_; }))

typedef uint32_t             xdrwrd;
/* The genebank stores genomes and GenBits in 4-byte XDR words. */
static_assert(sizeof(xdrwrd) == 4, "xdrwrd must be 4 bytes");
typedef int32_t Ints;
typedef uint32_t Intu;

#endif /* #ifndef PORTABLE_H */
