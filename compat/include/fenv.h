#ifndef MT_FENV_H
#define MT_FENV_H
#define FE_TONEAREST	0
#define FE_TOWARDZERO	1
#define FE_UPWARD	2
#define FE_DOWNWARD	3

#define FE_INEXACT	0x02000000
#define FE_DIVBYZERO	0x04000000
#define FE_UNDERFLOW	0x08000000
#define FE_OVERFLOW	0x10000000
#define FE_INVALID	0x20000000

#define FE_ALL_EXCEPT	0x3e000000
typedef unsigned fexcept_t; typedef double fenv_t;
#define FE_DFL_ENV ((const fenv_t *)-1)
#ifdef __cplusplus
extern "C" {
#endif
int feclearexcept(int), fegetexceptflag(fexcept_t *, int), feraiseexcept(int), fesetexceptflag(const fexcept_t *, int), fetestexcept(int);
int fegetround(void), fesetround(int), fegetenv(fenv_t *), feholdexcept(fenv_t *), fesetenv(const fenv_t *), feupdateenv(const fenv_t *);
#ifdef __cplusplus
}
#endif
#endif
