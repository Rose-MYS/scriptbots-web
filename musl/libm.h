/* origin: FreeBSD /usr/src/lib/msun/src/math_private.h */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

#pragma once
#include <float.h>
#include <math.h>
#include <stdint.h>

#ifndef M_PI_2
#define M_PI_2 0x1.921fb54442d18p+0
#endif

#define FORCE_EVAL(x) do {                        \
	if (sizeof(x) == sizeof(float)) {         \
		volatile float __x;               \
		__x = (x);                        \
	} else if (sizeof(x) == sizeof(double)) { \
		volatile double __x;              \
		__x = (x);                        \
	} else {                                  \
		volatile long double __x;         \
		__x = (x);                        \
	}                                         \
} while(0)

/* Get two 32 bit ints from a double.  */
#define EXTRACT_WORDS(hi,lo,d)                    \
do {                                              \
  union {double f; uint64_t i;} __u;              \
  __u.f = (d);                                    \
  (hi) = __u.i >> 32;                             \
  (lo) = (uint32_t)__u.i;                         \
} while (0)

/* Get the more significant 32 bit int from a double.  */
#define GET_HIGH_WORD(hi,d)                       \
do {                                              \
  union {double f; uint64_t i;} __u;              \
  __u.f = (d);                                    \
  (hi) = __u.i >> 32;                             \
} while (0)

/* Get the less significant 32 bit int from a double.  */
#define GET_LOW_WORD(lo,d)                        \
do {                                              \
  union {double f; uint64_t i;} __u;              \
  __u.f = (d);                                    \
  (lo) = (uint32_t)__u.i;                         \
} while (0)

/* Set a double from two 32 bit ints.  */
#define INSERT_WORDS(d,hi,lo)                     \
do {                                              \
  union {double f; uint64_t i;} __u;              \
  __u.i = ((uint64_t)(hi)<<32) | (uint32_t)(lo);  \
  (d) = __u.f;                                    \
} while (0)

/* Set the more significant 32 bits of a double from an int.  */
#define SET_HIGH_WORD(d,hi)                       \
do {                                              \
  union {double f; uint64_t i;} __u;              \
  __u.f = (d);                                    \
  __u.i &= 0xffffffff;                            \
  __u.i |= (uint64_t)(hi) << 32;                  \
  (d) = __u.f;                                    \
} while (0)

/* Set the less significant 32 bits of a double from an int.  */
#define SET_LOW_WORD(d,lo)                        \
do {                                              \
  union {double f; uint64_t i;} __u;              \
  __u.f = (d);                                    \
  __u.i &= 0xffffffff00000000ull;                 \
  __u.i |= (uint32_t)(lo);                        \
  (d) = __u.f;                                    \
} while (0)

/* Get a 32 bit int from a float.  */
#define GET_FLOAT_WORD(w,d)                       \
do {                                              \
  union {float f; uint32_t i;} __u;               \
  __u.f = (d);                                    \
  (w) = __u.i;                                    \
} while (0)

/* Set a float from a 32 bit int.  */
#define SET_FLOAT_WORD(d,w)                       \
do {                                              \
  union {float f; uint32_t i;} __u;               \
  __u.i = (w);                                    \
  (d) = __u.f;                                    \
} while (0)

/* Keep all imported symbols private to the simulation library. */
#define sin sbm_sin
#define sinf sbm_sinf
#define cos sbm_cos
#define cosf sbm_cosf
#define atan2 sbm_atan2
#define atan2f sbm_atan2f
#define atan sbm_atan
#define atanf sbm_atanf
#define acos sbm_acos
#define acosf sbm_acosf
#define expf sbm_expf
#define log sbm_log
#define pow sbm_pow
#define scalbn sbm_scalbn
#define scalbnf sbm_scalbnf
#define __sin sbm_kernel_sin
#define __cos sbm_kernel_cos
#define __sindf sbm_kernel_sindf
#define __cosdf sbm_kernel_cosdf
#define __rem_pio2 sbm_kernel_rem_pio2
#define __rem_pio2f sbm_kernel_rem_pio2f
#define __rem_pio2_large sbm_kernel_rem_pio2_large

double sin(double x);
float sinf(float x);
double cos(double x);
float cosf(float x);
double atan2(double y, double x);
float atan2f(float y, float x);
double atan(double x);
float atanf(float x);
double acos(double x);
float acosf(float x);
float expf(float x);
double log(double x);
double pow(double x, double y);
double scalbn(double x, int n);
float scalbnf(float x, int n);
double __sin(double x, double y, int iy);
double __cos(double x, double y);
float __sindf(double x);
float __cosdf(double x);
int __rem_pio2(double x, double *y);
int __rem_pio2f(float x, double *y);
int __rem_pio2_large(double *x, double *y, int e0, int nx, int prec);
