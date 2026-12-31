/* utimes and utime that work on Mac disks. Tenon's say it went well and change nothing there. The Mac's File Manager can do it, and
   after that Tenon's own utimes makes the kernel read the date from the disk again, or it would put its old one back later. */
#define utimes(a, b) utimes_decl(a, b)
#define utime(a, b) utime_decl(a, b)
#include <errno.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/mac_stat.h>
#include <utime.h>
#undef utimes
#undef utime
extern int r_utimes(const char *, const struct timeval *) __asm__("utimes");
extern short PBGetCatInfoSync(void *), PBSetCatInfoSync(void *), PBHGetVInfoSync(void *);
#define S(o) (*(short *)(pb + (o)))
#define L(o) (*(unsigned *)(pb + (o)))
enum { NAME = 18, VOL = 22, INDEX = 28, ID = 48, CREATED = 72, CHANGED = 76 };

int mt_utimes(const char *f, const struct timeval *tv)
{
	unsigned char pb[134], name[256]; struct mac_stat m; int i, k; long want;
	if (r_utimes(f, tv)) return -1;
	want = tv ? tv[1].tv_sec : time(0);
	if (mac_stat(f, &m) || !m.st_name[0] || m.st_unix.st_mtime == want) return 0;  /* only what is on a Mac disk has a Mac name */
	for (i = 1; i < 100; i++) {
		memset(pb, 0, sizeof pb); L(NAME) = (unsigned)name; S(INDEX) = i;
		if (PBHGetVInfoSync(pb)) return 0;
		int vol = S(VOL);
		for (k = 0; k < 3; k++) {  /* Mac dates are local time, so the first try can be an hour off, summer or winter */
			memset(pb, 0, sizeof pb); memcpy(name, m.st_name, sizeof m.st_name); L(NAME) = (unsigned)name; S(VOL) = vol; L(ID) = m.st_parid;
			if (PBGetCatInfoSync(pb) || L(ID) != (unsigned)m.st_unix.st_ino) break;
			L(CHANGED) += want - m.st_unix.st_mtime;
			if (L(CREATED) > L(CHANGED)) L(CREATED) = L(CHANGED);
			L(ID) = m.st_parid;
			if (PBSetCatInfoSync(pb) || r_utimes(f, tv) || mac_stat(f, &m) || m.st_unix.st_mtime == want) return 0;
		}
		if (k) return 0;
	}
	return 0;
}

int mt_utime(const char *f, const struct utimbuf *t)
{
	struct timeval v[2] = {{0}};
	if (t) { v[0].tv_sec = t->actime; v[1].tv_sec = t->modtime; }
	return mt_utimes(f, t ? v : 0);
}

/* A Mac file on MachTen's own disk has its name inside, so rename writes to it and the date becomes now. */
extern int r_rename(const char *, const char *) __asm__("rename");
int mt_rename(const char *from, const char *to)
{
	struct stat s, t; int e = errno, k = !lstat(from, &s) && S_ISREG(s.st_mode);
	if (r_rename(from, to)) return -1;
	if (k && !lstat(to, &t) && t.st_ino == s.st_ino && t.st_mtime != s.st_mtime) {
		struct timeval v[2] = {{ s.st_atime, 0 }, { s.st_mtime, 0 }};
		mt_utimes(to, v);
	}
	errno = e; return 0;
}
