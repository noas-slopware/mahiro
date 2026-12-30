#include_next <time.h>
#ifndef MT_TIME_H
#define MT_TIME_H
#include <sys/types.h>
#include <sys/time.h>
#ifndef CLOCK_REALTIME
#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1
typedef int clockid_t;
#endif
#ifdef __cplusplus
extern "C" {
#endif
int clock_gettime(int, struct timespec *), clock_getres(int, struct timespec *), nanosleep(const struct timespec *, struct timespec *);
struct tm *localtime_r(const time_t *, struct tm *), *gmtime_r(const time_t *, struct tm *); char *ctime_r(const time_t *, char *), *asctime_r(const struct tm *, char *);
char *strptime(const char *, const char *, struct tm *); time_t timegm(struct tm *);
extern char *tzname[2];
#ifdef __cplusplus
}
#endif
#endif
