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
typedef signed char I8s;        /*  8 bit integer */
typedef unsigned char I8u;      /*  8 bit integer */
typedef signed short I16s;      /* 16 bit integer */
typedef unsigned short I16u;    /* 16 bit integer */
typedef signed int I32s;        /* 32 bit integer */
typedef unsigned int I32u;      /* 32 bit integer */
typedef unsigned int N32u;      /* 32 bit integer - net format */
typedef unsigned short N16u;    /* 16 bit integer - net format */







#define  I8U_MAX  ((I8u) (~0))
#define  I8S_MAX  ((I8s) ( I8U_MAX >> 1))
#define I16U_MAX ((I16u) (~0))
#define I16S_MAX ((I16s) (I16U_MAX >> 1))
#define I32U_MAX ((I32u) (~0))
#define I32S_MAX ((I32s) (I32U_MAX >> 1))
#define INTU_MAX  ((unsigned int)(~0))
#define INTS_MAX  ((int)(INTU_MAX>>1))

#ifdef ANSI     /* ANSI prototyping */
#define P_(A) A
#else /* non-ANSI prototyping */
#define P_(A) ()
#define const
#endif

typedef N32u             xdrwrd;
typedef I32s Ints;
typedef I32u Intu;

#endif /* #ifndef PORTABLE_H */
