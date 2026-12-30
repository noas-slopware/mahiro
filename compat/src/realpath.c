/* POSIX 2008: realpath(name, NULL) allocates. MachTen's writes to address 0 instead, and that's where the
 * Mac keeps its exception vectors: the whole machine is gone. */
#include <sys/types.h>
#include <sys/param.h>
#include <errno.h>
char *realpath(const char *, char *);
void *malloc(size_t); void free(void *);
char *mt_realpath(const char *n, char *o) {
	char *b = o, *r; int e;
	if (!n) { errno = EINVAL; return 0; }
	if (!b && !(b = malloc(MAXPATHLEN + 1))) return 0;
	r = realpath(n, b); if (!r && !o) { e = errno; free(b); errno = e; }
	return r;
}
