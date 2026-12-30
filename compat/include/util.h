#ifndef MT_UTIL_H
#define MT_UTIL_H
#include <sys/types.h>
#include <termios.h>
#include <sys/ioctl.h>
#ifdef __cplusplus
extern "C" {
#endif
int openpty(int *, int *, char *, struct termios *, struct winsize *), login_tty(int); pid_t forkpty(int *, char *, struct termios *, struct winsize *);
#ifdef __cplusplus
}
#endif
#endif
