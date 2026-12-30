#include <sys/types.h>
#include_next <grp.h>
#ifndef MT_GRP_H
#define MT_GRP_H
#ifdef __cplusplus
extern "C"
#endif
int getgrouplist(const char *, gid_t, gid_t *, int *);  /* in libc, declared nowhere */
#endif
