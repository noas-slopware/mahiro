/* what unistd.h and sys/stat.h put in front of the real calls */
#define stat(a, b) stat_decl(a, b)
#define lstat(a, b) lstat_decl(a, b)
#define fstat(a, b) fstat_decl(a, b)
#define read(a, b, c) read_decl(a, b, c)
#define write(a, b, c) write_decl(a, b, c)
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#undef stat
#undef lstat
#undef fstat
#undef read
#undef write
/* -1 is ERESTART, which only the kernel should ever see */
extern int r_stat(const char *, struct stat *) __asm__("stat"), r_lstat(const char *, struct stat *) __asm__("lstat"), r_fstat(int, struct stat *) __asm__("fstat");
extern ssize_t r_read(int, void *, size_t) __asm__("read"), r_write(int, const void *, size_t) __asm__("write");
static int tidy(int r, struct stat *s) {
	if (!r) { s->st_atimespec.ts_nsec = s->st_mtimespec.ts_nsec = s->st_ctimespec.ts_nsec = 0; if (!(s->st_mode & S_IFMT)) s->st_mode |= S_IFIFO; }
	return r;
}
int mt_stat(const char *f, struct stat *s) { return tidy(r_stat(f, s), s); }
int mt_lstat(const char *f, struct stat *s) { return tidy(r_lstat(f, s), s); }
int mt_fstat(int d, struct stat *s) { return tidy(r_fstat(d, s), s); }
ssize_t mt_read(int d, void *b, size_t n) { ssize_t r = r_read(d, b, n); if (r < 0 && errno == -1) errno = EINTR; return r; }
ssize_t mt_write(int d, const void *b, size_t n) { ssize_t r = r_write(d, b, n); if (r < 0 && errno == -1) errno = EINTR; return r; }
