/* X: start Tenon's X server from anywhere: a window of MachTen's, ssh, xinit, xdm.
 *
 * The server reads the keyboard and the mouse from the terminal of its own MachTen window. Cmd-T starts it in there. Started in any
 * other way it took the terminal it was typed in, or the console, and nobody had opened the one the events went to. So: ask MachTen
 * for the window (needs "setup kernel"), open its terminal, and hand that to the server as its input. The server is told about input by
 * SIGIO, which goes to the processes the terminal belongs to, so it has to belong to the server.
 *
 * Tenon's server doesn't look if there is one already, and two at once share one screen. As "startx" this looks and runs startX. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/ioctl.h>
#include <sys/param.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#define BIN "/usr/X11R6/bin/"

/* A session of our own. Who leads a process group can't have one, and xinit makes us lead one: so move to a child's group first */
static void own(void)
{
	int c, s;
	if (setsid() >= 0 || (c = fork()) < 0) return;
	if (!c) { pause(); _exit(0); }
	setpgid(c, c); setpgid(0, c); setsid();
	kill(c, SIGKILL); waitpid(c, &s, 0);
}

static int running(const char *display)
{
	struct sockaddr_un a; int s = socket(AF_UNIX, SOCK_STREAM, 0), r;
	memset(&a, 0, sizeof a); a.sun_family = AF_UNIX; sprintf(a.sun_path, "/tmp/.X11-unix/X%d", atoi(display + 1));
	r = s >= 0 && !connect(s, (struct sockaddr *)&a, sizeof a); close(s);
	if (r) fprintf(stderr, "X is running already (display %s)\n", display);
	return r;
}

/* Did MachTen's window manager start us, maybe through xinit or xdm? The kernel's list of processes has 374 bytes for each: the number
 * at 50, the parent's at 52, and at 146 where its name is, 4 bytes in. */
static int cmd_t(void)
{
	static char b[65536]; int m[3] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL }, up = getppid(), i, k; size_t n = sizeof b; char *w;
	if (sysctl(m, 3, b, &n, 0, 0)) return 1;
	for (k = 0; k < 4; k++) {
		for (i = 0; i + 374 <= (int)n && *(short *)(b + i + 50) != up; i += 374) ;
		if (i + 374 > (int)n || !(w = *(char **)(b + i + 146))) return 0;
		if (!strcmp(w += 4, "wind")) return 1;
		if (strcmp(w, "xinit") && strcmp(w, "xdm") && strcmp(w, "startX")) return 0;
		up = *(short *)(b + i + 52);
	}
	return 0;
}

/* startX writes what goes wrong into a file and says nothing */
static int startx(char **v)
{
	time_t t = time(0); int s, n, f; char b[512]; pid_t p = fork();
	if (p <= 0) { execv(BIN "startX", v); perror(BIN "startX"); return 1; }
	signal(SIGINT, SIG_IGN); while (waitpid(p, &s, 0) < 0 && errno == EINTR) ;
	if (time(0) - t < 10 && (f = open("/var/adm/startXmsgs", O_RDONLY)) >= 0) { while ((n = read(f, b, sizeof b)) > 0) write(2, b, n); close(f); return 1; }
	return 0;
}

int main(int c, char **v)
{
	char dev[16], to[1024] = BIN "XMachTen", l[900]; struct stat a, b; int n, f; const char *me = strrchr(*v, '/');
	if (running(c > 1 && *v[1] == ':' ? v[1] : ":0")) return 1;
	if (!strcmp(me ? me + 1 : *v, "startx")) return startx(v);
	if ((n = readlink("/usr/local/var/original/X11R6/bin/X", l, sizeof l - 1)) > 0) {	/* the server this name meant before */
		l[n] = 0; if (*l == '/') strcpy(to, l); else sprintf(to, BIN "%s", l);
	}
	n = syscall(244, 88);	/* wait_next_event_ctl */
	if (n < 256 && !cmd_t()) {
		fputs("X would freeze the Mac from here: this MachTen has no fix for it yet. Run sh setup kernel and restart MachTen, or use Cmd-T\n", stderr);
		return 1;
	}
	if (n >= 256) {
		sprintf(dev, "/dev/wina%x", n & 15);
		if (stat(dev, &a) || fstat(0, &b) || !S_ISCHR(b.st_mode) || a.st_rdev != b.st_rdev) {
			if ((f = open(dev, O_RDWR)) < 0) { perror(dev); return 1; }
			if (f) { dup2(f, 0); close(f); }
			own(); n = getpid(); if (ioctl(0, TIOCSCTTY, 0) || ioctl(0, TIOCSPGRP, &n)) perror("X: no input");
		}
	}
	execv(to, v); perror(to); return 1;
}
