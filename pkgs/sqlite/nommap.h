/* no mmap here. It only gets asked for the shared memory of a database in WAL mode, which then says so; locking_mode=exclusive doesn't need it */
#include <sys/types.h>
#include <sys/mman.h>
#include <errno.h>
#include <unistd.h>
#ifndef MAP_FAILED
#define MAP_FAILED ((void *)-1)
#endif
#ifndef MAP_SHARED
#define MAP_SHARED 1
#endif
static void *no_mmap(void *a, size_t n, int p, int f, int d, off_t o) { errno = ENODEV; return MAP_FAILED; }
static int no_munmap(void *a, size_t n) { return 0; }
#define mmap no_mmap
#define munmap no_munmap
