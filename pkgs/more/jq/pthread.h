/* jq has one thread here. It wants a place to keep things for it, and to run them at the end */
#ifndef ONE_THREAD_H
#define ONE_THREAD_H
#include <stdlib.h>
typedef int pthread_once_t, pthread_mutex_t;
typedef struct { void *v; void (*end)(void *); } *pthread_key_t;
#define PTHREAD_ONCE_INIT 0
#define PTHREAD_MUTEX_INITIALIZER 0
static inline int pthread_once(pthread_once_t *o, void (*f)(void)) { if (!*o) { *o = 1; f(); } return 0; }
static inline int pthread_key_create(pthread_key_t *k, void (*end)(void *)) { *k = calloc(1, sizeof **k); if (!*k) return 12; (*k)->end = end; return 0; }
static inline void *pthread_getspecific(pthread_key_t k) { return k ? k->v : 0; }
static inline int pthread_setspecific(pthread_key_t k, const void *v) { k->v = (void *)v; return 0; }
static inline int pthread_mutex_lock(pthread_mutex_t *m) { return 0; }
static inline int pthread_mutex_unlock(pthread_mutex_t *m) { return 0; }
#endif
