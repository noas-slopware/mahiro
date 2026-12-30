#include <sys/types.h>
#include_next <sys/uio.h>
#ifndef MT_UIO_H
#define MT_UIO_H
#ifdef __cplusplus
extern "C" {
#endif
ssize_t readv(int, const struct iovec *, int), writev(int, const struct iovec *, int);
#ifdef __cplusplus
}
#endif
#endif
