/* musl reads numbers through a FILE; here it is only ever a string */
#include <stdio.h>
#include <sys/types.h>
struct mt_str { const unsigned char *s; long n; };
#undef FILE
#define FILE struct mt_str
#define sh_fromstring(f, str) ((f)->s = (const void *)(str), (f)->n = 0)
#define shlim(f, l) ((f)->n = 0)
#define shcnt(f) ((f)->n)
#define shgetc(f) ((f)->n++, *(f)->s++)
#define shunget(f) ((f)->n--, (void)(f)->s--)
