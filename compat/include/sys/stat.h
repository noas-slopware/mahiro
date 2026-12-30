#include <sys/types.h>
#include_next <sys/stat.h>
#ifndef st_mtim
#define st_atim st_atimespec
#define st_mtim st_mtimespec
#define st_ctim st_ctimespec
#endif
#ifdef __cplusplus
extern "C" {
#endif
int mknod(const char *, mode_t, dev_t);
/* MachTen fills in no nanoseconds and calls a pipe type 0 */
int stat(const char *, struct stat *) __asm__("mt_stat"); int lstat(const char *, struct stat *) __asm__("mt_lstat"); int fstat(int, struct stat *) __asm__("mt_fstat");
#ifdef __cplusplus
}
#endif
