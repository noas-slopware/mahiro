#include_next <stdlib.h>
#ifndef MT_STDLIB_H
#define MT_STDLIB_H
#include <sys/types.h>
#ifdef __cplusplus
extern "C" {
#endif
/* multibyte = UTF-8 when setlocale() finds it in LC_ALL, LC_CTYPE or LANG */
extern int mt_mb_cur_max;
#undef MB_CUR_MAX
#define MB_CUR_MAX mt_mb_cur_max
long long strtoll(const char *, char **, int); unsigned long long strtoull(const char *, char **, int);
long long atoll(const char *); long long llabs(long long); float strtof(const char *, char **); long double strtold(const char *, char **);
#ifndef __cplusplus
typedef struct { long long quot, rem; } lldiv_t; lldiv_t lldiv(long long, long long);
#endif
void _Exit(int); int mkstemp(char *); char *mkdtemp(char *); int mkstemps(char *, int); char *mktemp(char *);
void *reallocarray(void *, size_t, size_t); int posix_memalign(void **, size_t, size_t); void *aligned_alloc(size_t, size_t);
unsigned arc4random(void); void arc4random_buf(void *, size_t); unsigned arc4random_uniform(unsigned);
char *realpath(const char *, char *) __asm__("mt_realpath");
int getloadavg(double *, int); void qsort_r(void *, size_t, size_t, int (*)(const void *, const void *, void *), void *);
#ifdef __cplusplus
}
#endif
#endif
