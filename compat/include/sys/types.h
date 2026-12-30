#include_next <sys/types.h>
#ifndef MT_TYPES_H
#define MT_TYPES_H
typedef long long int64_t; typedef unsigned long long u_int64_t;
typedef long suseconds_t; typedef unsigned id_t; typedef int clockid_t; typedef unsigned socklen_t;
typedef long blkcnt_t, blksize_t; typedef unsigned long fsblkcnt_t, fsfilcnt_t;
#endif
