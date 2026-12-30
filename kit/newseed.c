/* newseed USER : give USER a random seed of their own (~/.saner-seed). Root's is /etc/dropbear/seed.
 * Programs that need random numbers (curl, carl, git, dbclient) refuse to run without one. */
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
int main(int c, char **v) {
	struct passwd *p; struct stat st; char f[1100]; unsigned char b[32]; int fd;
	if (c != 2) { fprintf(stderr, "usage: newseed USER\n"); return 2; }
	if (geteuid()) { fprintf(stderr, "newseed: only root can do this\n"); return 1; }
	if (!(p = getpwnam(v[1]))) { fprintf(stderr, "newseed: no user %s\n", v[1]); return 1; }
	if (!p->pw_uid) { fprintf(stderr, "newseed: root uses /etc/dropbear/seed\n"); return 1; }
	snprintf(f, sizeof f, "%.1000s/.saner-seed", p->pw_dir);
	if (!lstat(f, &st)) { printf("newseed: %s is already there\n", f); return 0; }
	arc4random_buf(b, 32);
	fd = open(f, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (fd < 0 || write(fd, b, 32) != 32 || fchown(fd, p->pw_uid, p->pw_gid) || close(fd)) { perror(f); return 1; }
	printf("newseed: made %s\n", f); return 0;
}
