/* the old offsetof isn't a constant expression any more */
#include_next <stddef.h>
#undef offsetof
#define offsetof(t, m) __builtin_offsetof(t, m)
