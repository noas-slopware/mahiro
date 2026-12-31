#ifndef MT_UTIL_H
#define MT_UTIL_H
#include <sys/types.h>
#include <termios.h>
#include <sys/ioctl.h>
#ifdef __cplusplus
extern "C" {
#endif
/* theirs hands out the same terminal twice */
int openpty(int *, int *, char *, struct termios *, struct winsize *) __asm__("mt_openpty"); int login_tty(int);
pid_t forkpty(int *, char *, struct termios *, struct winsize *) __asm__("mt_forkpty");
#ifdef __cplusplus
}
#endif
#endif
