/* Two things MachTen's sockets (OTSocketLib) get wrong, seen in 4.1.4:
 * - SO_KEEPALIVE on a socket that isn't connected yet: connect() then never goes out, blocking or not.
 *   So it waits here until the connection stands.
 * - connect() with an address length above 16 for AF_INET never goes out either. */
#define MT_REAL_SOCKETS
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
static unsigned char want[256];	/* 1 = keepalive to be set once connected */
static int up(int s) { struct sockaddr_in a; int l = sizeof a, e = errno, r = getpeername(s, (struct sockaddr *)&a, &l); errno = e; return !r; }
static void apply(int s) {
	int on = 1, e = errno;
	if (s >= 0 && s < 256 && want[s] && up(s)) { want[s] = 0; setsockopt(s, SOL_SOCKET, SO_KEEPALIVE, &on, sizeof on); errno = e; }
}
int mt_connect(int s, const struct sockaddr *a, int l) {
	int r;
	if (a->sa_family == AF_INET && l > (int)sizeof(struct sockaddr_in)) l = sizeof(struct sockaddr_in);
	r = connect(s, a, l); if (!r) apply(s);
	return r;
}
int mt_setsockopt(int s, int level, int o, const void *v, int l) {
	int t, tl = sizeof t;
	if (level == SOL_SOCKET && o == SO_KEEPALIVE && s >= 0 && s < 256 && l >= (int)sizeof(int)) {
		want[s] = 0;
		if (*(const int *)v && !getsockopt(s, SOL_SOCKET, SO_TYPE, &t, &tl) && t == SOCK_STREAM && !up(s)) { want[s] = 1; return 0; }
	}
	return setsockopt(s, level, o, v, l);
}
/* whoever connects without blocking asks for SO_ERROR when it's done */
int mt_getsockopt(int s, int level, int o, void *v, int *l) {
	apply(s);
	if (level == SOL_SOCKET && o == SO_KEEPALIVE && s >= 0 && s < 256 && want[s] && *l >= (int)sizeof(int)) { *(int *)v = 1; *l = sizeof(int); return 0; }
	return getsockopt(s, level, o, v, l);
}
