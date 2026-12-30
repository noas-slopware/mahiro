#include <sys/types.h>
#include_next <ctype.h>
#ifndef MT_CTYPE_H
#define MT_CTYPE_H
/* the originals are macros only; parentheses keep them out of this */
#ifdef __cplusplus
extern "C" {
#endif
int (isalnum)(int), (isalpha)(int), (isblank)(int), (iscntrl)(int), (isdigit)(int), (isgraph)(int), (islower)(int);
int (isprint)(int), (ispunct)(int), (isspace)(int), (isupper)(int), (isxdigit)(int), (isascii)(int), (toascii)(int);
#ifdef __cplusplus
}
#endif
#endif
