/* the 750's floating point status register, as in musl's powerpc/fenv.S */
#include <fenv.h>
typedef union { double d; unsigned w[2]; } U;
static unsigned get(void) { U u; __asm__ __volatile__("mffs %0" : "=f"(u.d)); return u.w[1]; }
static void put(unsigned v) { U u; u.w[0] = 0xfff80000u; u.w[1] = v; __asm__ __volatile__("mtfsf 255,%0" : : "f"(u.d)); }
int feclearexcept(int m) { m &= FE_ALL_EXCEPT; if (m & FE_INVALID) m |= 0x01f80700; put(get() & ~m); return 0; }
int feraiseexcept(int m) { m &= FE_ALL_EXCEPT; if (m & FE_INVALID) m |= 0x400; put(get() | m); return 0; }
int fetestexcept(int m) { return get() & m & FE_ALL_EXCEPT; }
int fegetround(void) { return get() & 3; }
int fesetround(int r) { if (r < 0 || r > 3) return -1; put((get() & ~3u) | r); return 0; }
int __flt_rounds(void) { switch (fegetround()) { case FE_TOWARDZERO: return 0; case FE_UPWARD: return 2; case FE_DOWNWARD: return 3; } return 1; }
int fegetenv(fenv_t *e) { U u; u.w[0] = 0; u.w[1] = get(); *e = u.d; return 0; }
int fesetenv(const fenv_t *e) { U u; if (e == FE_DFL_ENV) put(0); else { u.d = *e; put(u.w[1]); } return 0; }
int feholdexcept(fenv_t *e) { fegetenv(e); feclearexcept(FE_ALL_EXCEPT); return 0; }
int feupdateenv(const fenv_t *e) { int x = fetestexcept(FE_ALL_EXCEPT); fesetenv(e); feraiseexcept(x); return 0; }
int fegetexceptflag(fexcept_t *f, int m) { *f = fetestexcept(m); return 0; }
int fesetexceptflag(const fexcept_t *f, int m) { feclearexcept(~*f & m); feraiseexcept(*f & m); return 0; }
