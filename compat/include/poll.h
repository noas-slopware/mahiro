#ifndef MT_POLL_H
#define MT_POLL_H
struct pollfd { int fd; short events, revents; };
typedef unsigned nfds_t;
#define POLLIN 1
#define POLLPRI 2
#define POLLOUT 4
#define POLLERR 8
#define POLLHUP 16
#define POLLNVAL 32
#define POLLRDNORM POLLIN
#define POLLRDBAND POLLPRI
#define POLLWRNORM POLLOUT
#define POLLWRBAND POLLOUT
#ifdef __cplusplus
extern "C"
#endif
int poll(struct pollfd *, nfds_t, int);
#endif
