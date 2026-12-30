#include <sys/types.h>
#include_next <glob.h>
#ifndef GLOB_NOMATCH
#define GLOB_NOMATCH (-3)
#endif
