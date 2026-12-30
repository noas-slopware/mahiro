#include <sys/types.h>
#include_next <signal.h>
#ifndef MT_SIGNAL_H
#define MT_SIGNAL_H
#undef SIG_DFL
#undef SIG_IGN
#undef SIG_ERR
#define SIG_DFL ((void (*)(int))0)
#define SIG_IGN ((void (*)(int))1)
#define SIG_ERR ((void (*)(int))-1)
extern const char *const sys_siglist[];
#ifdef __cplusplus
extern "C"
#endif
int sigaltstack(const struct sigaltstack *, struct sigaltstack *);
typedef struct sigaltstack stack_t;
#define ss_sp ss_base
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
