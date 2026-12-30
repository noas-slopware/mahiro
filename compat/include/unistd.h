#include_next <unistd.h>
#ifndef MT_UNISTD_H
#define MT_UNISTD_H
#ifdef __cplusplus
extern "C" {
#endif
pid_t getpgid(pid_t); ssize_t pread(int, void *, size_t, off_t), pwrite(int, const void *, size_t, off_t); int getentropy(void *, size_t);
#ifndef HAVE_MT_GETOPT
extern char *optarg; extern int optind, opterr, optopt; int getopt(int, char *const *, const char *);
#endif
#ifdef __cplusplus
}
#endif
#endif
