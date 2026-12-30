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
/* one capital letter each: modern C++ headers use those names themselves */
#undef isalnum
#undef isalpha
#undef isblank
#undef iscntrl
#undef isdigit
#undef isgraph
#undef islower
#undef isprint
#undef ispunct
#undef isspace
#undef isupper
#undef isxdigit
#undef isascii
#undef toascii
#undef tolower
#undef toupper
#undef isideogram
#undef isphonogram
#undef isspecial
#undef digittoint
#undef isrune
#undef isnumber
#undef ishexnumber
#undef _A
#undef _C
#undef _D
#undef _G
#undef _L
#undef _P
#undef _S
#undef _U
#undef _X
#undef _B
#undef _R
#undef _I
#undef _T
#undef _Q
#endif
#endif
