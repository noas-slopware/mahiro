/* openpty and forkpty. Tenon's openpty turns "/dev/ptyp0" into "/dev/ttyp0" in a static buffer and leaves it like that, so the second
   call in a program opens the first one's terminal, takes it away from whoever is on it and returns it again. */
#define openpty openpty_decl
#define forkpty forkpty_decl
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <util.h>
#undef openpty
#undef forkpty

int mt_openpty(int *master, int *slave, char *name, struct termios *t, struct winsize *w)
{
	char dev[] = "/dev/ptyXX"; const char *a, *b; struct group *g = getgrnam("tty"); int m, s, gid = g ? g->gr_gid : -1;
	for (a = "pqrs"; *a; a++) for (b = "0123456789abcdef"; *b; b++) {
		dev[5] = 'p'; dev[8] = *a; dev[9] = *b;
		if ((m = open(dev, O_RDWR)) < 0) { if (errno == ENOENT) return -1; continue; }
		dev[5] = 't'; chown(dev, getuid(), gid); chmod(dev, 0620); revoke(dev);
		if ((s = open(dev, O_RDWR)) < 0) { close(m); continue; }
		if (name) strcpy(name, dev);
		if (t) tcsetattr(s, TCSAFLUSH, t);
		if (w) ioctl(s, TIOCSWINSZ, w);
		*master = m; *slave = s; return 0;
	}
	errno = ENOENT; return -1;
}

pid_t mt_forkpty(int *master, char *name, struct termios *t, struct winsize *w)
{
	int m, s; pid_t p;
	if (mt_openpty(&m, &s, name, t, w)) return -1;
	if ((p = fork()) < 0) { int e = errno; close(m); close(s); errno = e; return -1; }
	if (!p) { close(m); setsid(); ioctl(s, TIOCSCTTY, 0); dup2(s, 0); dup2(s, 1); dup2(s, 2); if (s > 2) close(s); return 0; }
	*master = m; close(s); return p;
}
