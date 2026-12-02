/*
 * Copyright © 2005-2014 Rich Felker, et al.
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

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

// Portable C kernels from musl 1.1.18 (src/math); see musl/libm.h.
#include "dmath.h"

extern "C" {
double sbm_sin(double x);
float sbm_sinf(float x);
double sbm_cos(double x);
float sbm_cosf(float x);
double sbm_atan2(double y, double x);
float sbm_atan2f(float y, float x);
double sbm_acos(double x);
float sbm_acosf(float x);
float sbm_expf(float x);
double sbm_log(double x);
double sbm_pow(double x, double y);
}

namespace dmath {
double sin(double x) { return sbm_sin(x); }
float sin(float x) { return sbm_sinf(x); }
double cos(double x) { return sbm_cos(x); }
float cos(float x) { return sbm_cosf(x); }
double atan2(double y, double x) { return sbm_atan2(y, x); }
float atan2(float y, float x) { return sbm_atan2f(y, x); }
double acos(double x) { return sbm_acos(x); }
float acos(float x) { return sbm_acosf(x); }
float exp(float x) { return sbm_expf(x); }
double log(double x) { return sbm_log(x); }
double pow(double x, double y) { return sbm_pow(x, y); }
}
