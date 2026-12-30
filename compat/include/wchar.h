#ifndef MT_WCHAR_H
#define MT_WCHAR_H
#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <limits.h>
#include <time.h>
typedef int wint_t; typedef unsigned long wctype_t; typedef const int *wctrans_t;
typedef struct { unsigned a, b; } mbstate_t;
#ifndef WEOF
#define WEOF (-1)
#endif
#ifndef WCHAR_MIN
#define WCHAR_MIN (-2147483647-1)
#define WCHAR_MAX 2147483647
#endif
#ifdef __cplusplus
extern "C" {
#endif
size_t mbrtowc(wchar_t *, const char *, size_t, mbstate_t *); size_t wcrtomb(char *, wchar_t, mbstate_t *); size_t mbrlen(const char *, size_t, mbstate_t *);
size_t mbsrtowcs(wchar_t *, const char **, size_t, mbstate_t *); size_t wcsrtombs(char *, const wchar_t **, size_t, mbstate_t *);
size_t mbsnrtowcs(wchar_t *, const char **, size_t, size_t, mbstate_t *); size_t wcsnrtombs(char *, const wchar_t **, size_t, size_t, mbstate_t *);
wint_t btowc(int); int wctob(wint_t); int mbsinit(const mbstate_t *); int wcwidth(wchar_t); int wcswidth(const wchar_t *, size_t);
wchar_t *wcscpy(wchar_t *, const wchar_t *), *wcsncpy(wchar_t *, const wchar_t *, size_t), *wcscat(wchar_t *, const wchar_t *), *wcsncat(wchar_t *, const wchar_t *, size_t);
wchar_t *wcschr(const wchar_t *, wchar_t), *wcsrchr(const wchar_t *, wchar_t), *wcsstr(const wchar_t *, const wchar_t *), *wcspbrk(const wchar_t *, const wchar_t *), *wcstok(wchar_t *, const wchar_t *, wchar_t **), *wcsdup(const wchar_t *);
wchar_t *wmemcpy(wchar_t *, const wchar_t *, size_t), *wmemmove(wchar_t *, const wchar_t *, size_t), *wmemset(wchar_t *, wchar_t, size_t), *wmemchr(const wchar_t *, wchar_t, size_t);
wchar_t *wcpcpy(wchar_t *, const wchar_t *), *wcpncpy(wchar_t *, const wchar_t *, size_t), *wcswcs(const wchar_t *, const wchar_t *);
int wcscmp(const wchar_t *, const wchar_t *), wcsncmp(const wchar_t *, const wchar_t *, size_t), wmemcmp(const wchar_t *, const wchar_t *, size_t), wcscoll(const wchar_t *, const wchar_t *);
int wcscasecmp(const wchar_t *, const wchar_t *), wcsncasecmp(const wchar_t *, const wchar_t *, size_t);
size_t wcslen(const wchar_t *), wcsnlen(const wchar_t *, size_t), wcsspn(const wchar_t *, const wchar_t *), wcscspn(const wchar_t *, const wchar_t *), wcsxfrm(wchar_t *, const wchar_t *, size_t);
long wcstol(const wchar_t *, wchar_t **, int); unsigned long wcstoul(const wchar_t *, wchar_t **, int); double wcstod(const wchar_t *, wchar_t **); long double wcstold(const wchar_t *, wchar_t **); float wcstof(const wchar_t *, wchar_t **);
long long wcstoll(const wchar_t *, wchar_t **, int); unsigned long long wcstoull(const wchar_t *, wchar_t **, int);
wint_t fgetwc(FILE *), getwc(FILE *), getwchar(void), fputwc(wchar_t, FILE *), putwc(wchar_t, FILE *), putwchar(wchar_t), ungetwc(wint_t, FILE *);
wchar_t *fgetws(wchar_t *, int, FILE *); int fputws(const wchar_t *, FILE *); int swprintf(wchar_t *, size_t, const wchar_t *, ...), vswprintf(wchar_t *, size_t, const wchar_t *, va_list), wprintf(const wchar_t *, ...), vwprintf(const wchar_t *, va_list), fwprintf(FILE *, const wchar_t *, ...), vfwprintf(FILE *, const wchar_t *, va_list); size_t wcsftime(wchar_t *, size_t, const wchar_t *, const struct tm *);
int iswalnum(wint_t), iswalpha(wint_t), iswblank(wint_t), iswcntrl(wint_t), iswdigit(wint_t), iswgraph(wint_t), iswlower(wint_t), iswprint(wint_t), iswpunct(wint_t), iswspace(wint_t), iswupper(wint_t), iswxdigit(wint_t);
wint_t towlower(wint_t), towupper(wint_t), towctrans(wint_t, wctrans_t); int iswctype(wint_t, wctype_t); wctype_t wctype(const char *); wctrans_t wctrans(const char *);
#ifdef __cplusplus
}
#endif
#endif
