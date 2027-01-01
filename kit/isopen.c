/* isopen FILE: does Mac OS have this file open? 0 yes, 1 no, 2 can't tell. setup asks before it deletes one of Tenon's libraries:
   a library that is in use can be moved, but deleting it or moving another over it empties it, and MachTen has no way to see that */
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

struct info {  /* CInfoPBRec, as far as files have it */
	char queue[16]; short result; unsigned char *name; short volume, ref; char version, filler; short index; unsigned char flags, user; char finder[16]; unsigned id; char rest[56];
} __attribute__((packed));
extern short PBGetCatInfoSync(struct info *);

int main(int n, char **a)
{
	static struct info p; static unsigned char name[64]; char dir[1024], *s; struct stat file, folder; int v;
	if (n != 2 || strlen(a[1]) >= sizeof dir) return 2;
	strcpy(dir, a[1]); s = strrchr(dir, '/'); if (!s || s == dir || strlen(s + 1) > 31 || !s[1]) return 2;
	*s++ = 0; if (stat(a[1], &file) || stat(dir, &folder)) return 2;
	for (v = -1; v > -40; v--) {  /* the volumes. File and folder numbers are Mac OS's own */
		memset(&p, 0, sizeof p); *name = strlen(s); memcpy(name + 1, s, *name); p.name = name; p.volume = v; p.id = folder.st_ino;
		if (!PBGetCatInfoSync(&p) && !(p.flags & 16) && p.id == file.st_ino) return !(p.flags & 0x8c);  /* either fork, the data fork, the resource fork */
	}
	return 2;
}
