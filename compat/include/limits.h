#include_next <limits.h>
#ifndef LLONG_MAX
#define LLONG_MAX 9223372036854775807LL
#define LLONG_MIN (-LLONG_MAX-1)
#define ULLONG_MAX 18446744073709551615ULL
#endif
#ifndef LONG_BIT
#define LONG_BIT 32
#define WORD_BIT 32
#endif
#ifndef IOV_MAX
#define IOV_MAX 1024
#endif
#ifndef _POSIX_HOST_NAME_MAX
#define _POSIX_HOST_NAME_MAX 255
#define HOST_NAME_MAX 255
#endif
