/* the 1994 test "older than gcc 2.5?" looks at the minor number alone and throws every __attribute__ away on gcc 16.1 */
#include_next <sys/cdefs.h>
#ifndef MT_CDEFS_H
#define MT_CDEFS_H
#undef __attribute__
#undef __dead
#undef __pure
#define __dead __attribute__((__noreturn__))
#define __pure __attribute__((__const__))
#endif
