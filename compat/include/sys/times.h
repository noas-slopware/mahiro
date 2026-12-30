#include <sys/types.h>
#include_next <sys/times.h>
#ifndef MT_TIMES_H
#define MT_TIMES_H
#ifdef __cplusplus
extern "C" {
#endif
clock_t times(struct tms *);
#ifdef __cplusplus
}
#endif
#endif
