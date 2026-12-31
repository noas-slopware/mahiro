#include <sys/types.h>
#include_next <utime.h>
#ifndef MT_UTIME_H
#define MT_UTIME_H
#ifdef __cplusplus
extern "C" {
#endif
int utime(const char *, const struct utimbuf *) __asm__("mt_utime");
#ifdef __cplusplus
}
#endif
#endif
