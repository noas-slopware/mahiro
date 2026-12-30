#include <sys/cdefs.h>
#undef __pure  /* "const" return types clash with plain prototypes before C17 */
#define __pure
#include_next <math.h>
#ifndef MT_MATH_H
#define MT_MATH_H
#include <float.h>
#ifndef INFINITY
#define INFINITY __builtin_inff()
#endif
#ifndef NAN
#define NAN __builtin_nanf("")
#endif
#undef isnan
#undef isinf
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf_sign(x)
#define isfinite(x) __builtin_isfinite(x)
#define signbit(x) __builtin_signbit(x)
#define fpclassify(x) __builtin_fpclassify(0,1,4,3,2,x)
#ifdef __cplusplus
extern "C" {
#endif
double round(double), trunc(double), fmin(double, double), fmax(double, double), scalbn(double, int), nearbyint(double), log2(double), exp2(double), rint(double), copysign(double, double), cbrt(double), hypot(double, double), log1p(double), expm1(double);
long lrint(double), lround(double); long long llround(double); long double frexpl(long double, int *);
#ifdef __cplusplus
}
#endif
#endif
