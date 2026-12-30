#include <sys/types.h>
#include_next <sys/stat.h>
#ifndef st_mtim
#define st_atim st_atimespec
#define st_mtim st_mtimespec
#define st_ctim st_ctimespec
#endif
