#include_next <unistd.h>
#ifndef MT_UNISTD_H
#define MT_UNISTD_H
#ifdef __cplusplus
extern "C" {
#endif
pid_t getpgid(pid_t); ssize_t pread(int, void *, size_t, off_t), pwrite(int, const void *, size_t, off_t); int getentropy(void *, size_t);
/* a signal handler that closes the descriptor makes these fail with the kernel's own ERESTART (-1): EINTR now */
ssize_t read(int, void *, size_t) __asm__("mt_read"); ssize_t write(int, const void *, size_t) __asm__("mt_write");
int mt_usleep(unsigned);
#define usleep mt_usleep  /* theirs returns nothing */
#ifndef HAVE_MT_GETOPT
extern char *optarg; extern int optind, opterr, optopt; int getopt(int, char *const *, const char *);
#endif
#ifdef __cplusplus
}
#endif
#endif
