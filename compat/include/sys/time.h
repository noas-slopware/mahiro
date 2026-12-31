#define ts_sec tv_sec
#define ts_nsec tv_nsec
#include_next <sys/time.h>
#ifndef MT_SYS_TIME_H
#define MT_SYS_TIME_H
#ifdef __cplusplus
extern "C" {
#endif
int utimes(const char *, const struct timeval *) __asm__("mt_utimes");  /* theirs does nothing on a Mac disk */
#ifdef __cplusplus
}
#endif
#endif
