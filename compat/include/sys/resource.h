#include <sys/types.h>
#include <sys/time.h>
#include_next <sys/resource.h>
#ifndef MT_RLIM
#define MT_RLIM
typedef long rlim_t;
#define RLIM_SAVED_CUR RLIM_INFINITY
#define RLIM_SAVED_MAX RLIM_INFINITY
#endif
