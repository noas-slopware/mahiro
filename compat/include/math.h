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
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
#define fpclassify(x) __builtin_fpclassify(0,1,4,3,2,x)
#define isnormal(x) __builtin_isnormal(x)
#define isgreater(x, y) __builtin_isgreater(x, y)
#define isgreaterequal(x, y) __builtin_isgreaterequal(x, y)
#define isless(x, y) __builtin_isless(x, y)
#define islessequal(x, y) __builtin_islessequal(x, y)
#define islessgreater(x, y) __builtin_islessgreater(x, y)
#define isunordered(x, y) __builtin_isunordered(x, y)
#define HUGE_VALF __builtin_huge_valf()
#define HUGE_VALL __builtin_huge_vall()
#define FP_ILOGB0 (-2147483647 - 1)
#define FP_ILOGBNAN (-2147483647 - 1)
#define MATH_ERRNO 1
#define MATH_ERREXCEPT 2
#define math_errhandling 0
typedef double double_t; typedef float float_t;
#ifdef __cplusplus
extern "C" {
#endif
double round(double), trunc(double), fmin(double, double), fmax(double, double), fdim(double, double), fma(double, double, double), scalbn(double, int), scalbln(double, long), nearbyint(double), log2(double), exp2(double), rint(double), copysign(double, double), cbrt(double), hypot(double, double), log1p(double), expm1(double);
double nextafter(double, double), nexttoward(double, long double), remainder(double, double), remquo(double, double, int *), tgamma(double), lgamma(double), erf(double), erfc(double), acosh(double), asinh(double), atanh(double), logb(double), nan(const char *);
int ilogb(double); long lrint(double), lround(double); long long llrint(double), llround(double); float nexttowardf(float, long double); long double nexttowardl(long double, long double);
float acosf(float); float acoshf(float); float asinf(float); float asinhf(float); float atanf(float); float atanhf(float); float cbrtf(float); float ceilf(float); float cosf(float); float coshf(float); float erff(float); float erfcf(float); float expf(float); float exp2f(float); float expm1f(float); float fabsf(float); float floorf(float); float lgammaf(float); float logf(float); float log10f(float); float log1pf(float); float log2f(float); float logbf(float); float nearbyintf(float); float rintf(float); float roundf(float); float sinf(float); float sinhf(float); float sqrtf(float); float tanf(float); float tanhf(float); float tgammaf(float); float truncf(float); float atan2f(float, float); float copysignf(float, float); float fdimf(float, float); float fmaxf(float, float); float fminf(float, float); float fmodf(float, float); float hypotf(float, float); float nextafterf(float, float); float powf(float, float); float remainderf(float, float); int ilogbf(float); long lrintf(float); long long llrintf(float); long lroundf(float); long long llroundf(float); float fmaf(float, float, float); float ldexpf(float, int), scalbnf(float, int), scalblnf(float, long); float remquof(float, float, int *); float frexpf(float, int *), modff(float, float *); float nanf(const char *); 
long double acosl(long double); long double acoshl(long double); long double asinl(long double); long double asinhl(long double); long double atanl(long double); long double atanhl(long double); long double cbrtl(long double); long double ceill(long double); long double cosl(long double); long double coshl(long double); long double erfl(long double); long double erfcl(long double); long double expl(long double); long double exp2l(long double); long double expm1l(long double); long double fabsl(long double); long double floorl(long double); long double lgammal(long double); long double logl(long double); long double log10l(long double); long double log1pl(long double); long double log2l(long double); long double logbl(long double); long double nearbyintl(long double); long double rintl(long double); long double roundl(long double); long double sinl(long double); long double sinhl(long double); long double sqrtl(long double); long double tanl(long double); long double tanhl(long double); long double tgammal(long double); long double truncl(long double); long double atan2l(long double, long double); long double copysignl(long double, long double); long double fdiml(long double, long double); long double fmaxl(long double, long double); long double fminl(long double, long double); long double fmodl(long double, long double); long double hypotl(long double, long double); long double nextafterl(long double, long double); long double powl(long double, long double); long double remainderl(long double, long double); int ilogbl(long double); long lrintl(long double); long long llrintl(long double); long lroundl(long double); long long llroundl(long double); long double fmal(long double, long double, long double); long double ldexpl(long double, int), scalbnl(long double, int), scalblnl(long double, long); long double remquol(long double, long double, int *); long double frexpl(long double, int *), modfl(long double, long double *); long double nanl(const char *); 
#ifdef __cplusplus
}
#endif
#endif
