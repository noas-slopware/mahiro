#include <stdio.h>
#include <stdarg.h>
typedef struct { FILE *fp; char *buf; size_t size, pos; int err; } OUT;
void mt_out(OUT *, const char *, size_t);
#define NL_ARGMAX 9
union arg;
#define ferror(f) ((f)->err)
