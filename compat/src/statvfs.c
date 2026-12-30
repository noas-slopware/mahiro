#include <sys/types.h>
#include <sys/param.h>
#include <sys/mount.h>
#include <sys/statvfs.h>
#include <string.h>
static int cv(const struct statfs *s, struct statvfs *v) {
	memset(v, 0, sizeof *v); v->f_bsize = v->f_frsize = s->f_bsize; v->f_blocks = s->f_blocks; v->f_bfree = s->f_bfree; v->f_bavail = s->f_bavail > 0 ? s->f_bavail : 0;
	v->f_files = s->f_files; v->f_ffree = v->f_favail = s->f_ffree; v->f_flag = (s->f_flags & MNT_RDONLY ? ST_RDONLY : 0) | (s->f_flags & MNT_NOSUID ? ST_NOSUID : 0); v->f_namemax = 255; return 0;
}
int statvfs(const char *p, struct statvfs *v) { struct statfs s; return statfs(p, &s) ? -1 : cv(&s, v); }
int fstatvfs(int f, struct statvfs *v) { struct statfs s; return fstatfs(f, &s) ? -1 : cv(&s, v); }
