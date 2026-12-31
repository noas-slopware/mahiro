#include_next <stdio.h>
#ifndef MT_STDIO_H
#define MT_STDIO_H
#include <stdarg.h>
#include <sys/types.h>
#ifdef __cplusplus
extern "C" {
#endif
int rename(const char *, const char *) __asm__("mt_rename");  /* theirs changes the date of a Mac file */
/* The whole printf and scanf families come from libmtcompat: C99 formats, %lld, %zu */
int asprintf(char **, const char *, ...); int vasprintf(char **, const char *, va_list);
ssize_t getline(char **, size_t *, FILE *); ssize_t getdelim(char **, size_t *, int, FILE *);
int dprintf(int, const char *, ...); int vdprintf(int, const char *, va_list);
int fseeko(FILE *, off_t, int); off_t ftello(FILE *);
#undef vfscanf  /* theirs is a macro */
int vfscanf(FILE *, const char *, va_list); int vsscanf(const char *, const char *, va_list); int vscanf(const char *, va_list);
#define flockfile(f) ((void)(f))
#define funlockfile(f) ((void)(f))
#define ftrylockfile(f) ((void)(f), 0)
#define getc_unlocked(f) getc(f)
#define putc_unlocked(c, f) putc(c, f)
#define getchar_unlocked() getchar()
#define putchar_unlocked(c) putchar(c)
#ifdef __cplusplus
}
#endif
#endif
