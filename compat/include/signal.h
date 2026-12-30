#include <sys/types.h>
#include_next <signal.h>
#ifndef MT_SIGNAL_H
#define MT_SIGNAL_H
extern const char *const sys_siglist[];
#ifdef __cplusplus
extern "C"
#endif
int sigaltstack(const struct sigaltstack *, struct sigaltstack *);
typedef struct sigaltstack stack_t;
#ifndef SA_RESETHAND
#define SA_RESETHAND 0
#endif
#ifndef SA_NODEFER
#define SA_NODEFER 0
#endif
#ifndef SA_RESTART
#define SA_RESTART 0
#endif
#endif
