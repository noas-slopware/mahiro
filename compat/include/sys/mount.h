#include <sys/types.h>
#include_next <sys/mount.h>

#ifndef MT_MOUNT_H
#define MT_MOUNT_H
#ifdef __cplusplus
extern "C" {
#endif
int statfs(const char *, struct statfs *);
int fstatfs(int, struct statfs *);
#ifdef __cplusplus
}
#endif
#endif
#ifndef KERNEL
#ifdef __cplusplus
extern "C"
#endif
int getmntinfo(struct statfs **, int);
#endif
