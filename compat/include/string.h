#include_next <string.h>
#ifndef MT_STRING_H
#define MT_STRING_H
#ifdef __cplusplus
extern "C" {
#endif
char *strcasestr(const char *, const char *); void *memmem(const void *, size_t, const void *, size_t);
size_t strlcpy(char *, const char *, size_t); size_t strlcat(char *, const char *, size_t); size_t strnlen(const char *, size_t);
char *strndup(const char *, size_t); char *strtok_r(char *, const char *, char **); char *stpcpy(char *, const char *);
char *stpncpy(char *, const char *, size_t); char *strchrnul(const char *, int); void *memrchr(const void *, int, size_t);
char *strsignal(int); int strverscmp(const char *, const char *); void explicit_bzero(void *, size_t); int strerror_r(int, char *, size_t);
void *mempcpy(void *, const void *, size_t);
#ifdef __cplusplus
}
#endif
#endif
