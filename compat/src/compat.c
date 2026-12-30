/* What Power MachTen's 1998 libc lacks, for programs built with mtcc. */
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <langinfo.h>
#include <locale.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include "mtprintf.h"
#undef ferror
#define ferror(p) __sferror(p)

/* ---- printf ---- */
int printf_core(OUT *, const char *, va_list *, void *, int *);
void mt_out(OUT *o, const char *s, size_t n) {
	if (o->fp) { if (n && fwrite(s, 1, n, o->fp) != n) o->err = 1; }
	else if (o->pos < o->size) memcpy(o->buf + o->pos, s, n < o->size - o->pos ? n : o->size - o->pos);
	o->pos += n;
}
static int core(OUT *o, const char *f, va_list ap) {
	va_list a2; int type[NL_ARGMAX + 1] = {0}, r; long long arg[NL_ARGMAX + 1];
	va_copy(a2, ap);
	r = printf_core(0, f, &a2, arg, type) < 0 ? -1 : printf_core(o, f, &a2, arg, type);
	va_end(a2);
	return r;
}
int vfprintf(FILE *fp, const char *f, va_list ap) {
	OUT o = { fp }; char b[1024]; int r;
	/* unbuffered (stderr): one write per call, not one per piece */
	if (fp->_flags & __SNBF) {
		OUT m = { 0, b, sizeof b };
		r = core(&m, f, ap);
		if (r >= 0 && r <= (int)sizeof b) return fwrite(b, 1, r, fp) == (size_t)r ? r : -1;
	}
	r = core(&o, f, ap);
	return o.err ? -1 : r;
}
int vsnprintf(char *b, size_t n, const char *f, va_list ap) {
	OUT o = { 0, b, n ? n - 1 : 0 }; int r = core(&o, f, ap);
	if (n) b[r < 0 ? 0 : (size_t)r < n ? r : n - 1] = 0;
	return r;
}
int vsprintf(char *b, const char *f, va_list ap) { return vsnprintf(b, 0x7fffffff, f, ap); }
int vprintf(const char *f, va_list ap) { return vfprintf(stdout, f, ap); }
int vasprintf(char **p, const char *f, va_list ap) {
	int n = vsnprintf(0, 0, f, ap);
	if (n < 0 || !(*p = malloc(n + 1))) { *p = 0; return -1; }
	return vsnprintf(*p, n + 1, f, ap);
}
int vdprintf(int fd, const char *f, va_list ap) {
	char *p; int n = vasprintf(&p, f, ap);
	if (n >= 0) { if (write(fd, p, n) != n) n = -1; free(p); }
	return n;
}
#define V(call) int r; va_list ap; va_start(ap, f); r = call; va_end(ap); return r
int printf(const char *f, ...) { V(vfprintf(stdout, f, ap)); }
int fprintf(FILE *fp, const char *f, ...) { V(vfprintf(fp, f, ap)); }
int sprintf(char *b, const char *f, ...) { V(vsprintf(b, f, ap)); }
int snprintf(char *b, size_t n, const char *f, ...) { V(vsnprintf(b, n, f, ap)); }
int asprintf(char **p, const char *f, ...) { V(vasprintf(p, f, ap)); }
int dprintf(int fd, const char *f, ...) { V(vdprintf(fd, f, ap)); }

/* ---- stdio ---- */
ssize_t getdelim(char **l, size_t *n, int d, FILE *f) {
	size_t i = 0; int c; char *p;
	if (!*l) *n = 0;
	do {
		c = getc(f);
		if (c == EOF && !i) return -1;
		if (i + 2 > *n) { size_t z = *n ? *n * 2 : 128; if (!(p = realloc(*l, z))) return -1; *l = p; *n = z; }
		if (c != EOF) (*l)[i++] = c;
	} while (c != EOF && c != d);
	(*l)[i] = 0;
	return i;
}
ssize_t getline(char **l, size_t *n, FILE *f) { return getdelim(l, n, '\n', f); }
/* a positioned FILE deals in fpos_t (64 bit) already */
off_t ftello(FILE *f) { fpos_t p; return fgetpos(f, &p) ? -1 : p; }
int fseeko(FILE *f, off_t o, int w) {
	fpos_t p; struct stat s;
	if (w == SEEK_CUR) { off_t c = ftello(f); if (c < 0) return -1; o += c; }
	if (w == SEEK_END) { if (fflush(f) || fstat(fileno(f), &s)) return -1; o += s.st_size; }
	if (o < 0) { errno = EINVAL; return -1; }
	p = o;
	return fsetpos(f, &p);
}

/* ---- locale: bytes, or UTF-8 when the environment says so ---- */
int mt_mb_cur_max = 1;
static char lname[40] = "C";
char *setlocale(int cat, const char *l) {
	const char *e;
	if (!l) return lname;
	if (!*l) {
		if (!((e = getenv("LC_ALL")) && *e) && !((e = getenv("LC_CTYPE")) && *e) && !((e = getenv("LANG")) && *e)) e = "C";
		l = e;
	}
	if (strlen(l) >= sizeof lname) return 0;
	if (cat == LC_ALL || cat == LC_CTYPE) {
		mt_mb_cur_max = strcasestr(l, "utf-8") || strcasestr(l, "utf8") ? 4 : 1;
		if (l != lname) strcpy(lname, l);
	}
	return lname;
}
char *nl_langinfo(nl_item i) {
	static char *day[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" }, *mon[] = { "January", "February",
		"March", "April", "May", "June", "July", "August", "September", "October", "November", "December" }, ab[4];
	if (i == CODESET) return mt_mb_cur_max > 1 ? "UTF-8" : "US-ASCII";
	if (i >= DAY_1 && i <= DAY_7) return day[i - DAY_1];
	if (i >= MON_1 && i <= MON_12) return mon[i - MON_1];
	if (i >= ABDAY_1 && i <= ABDAY_7) return memcpy(ab, day[i - ABDAY_1], 3);
	if (i >= ABMON_1 && i <= ABMON_12) return memcpy(ab, mon[i - ABMON_1], 3);
	switch (i) {
	case RADIXCHAR: return "."; case YESEXPR: return "^[yY]"; case NOEXPR: return "^[nN]"; case AM_STR: return "AM"; case PM_STR: return "PM";
	case D_T_FMT: return "%a %b %e %H:%M:%S %Y"; case D_FMT: return "%m/%d/%y"; case T_FMT: return "%H:%M:%S"; case T_FMT_AMPM: return "%I:%M:%S %p";
	}
	return "";
}
static const char *const cname[] = { "alnum", "alpha", "blank", "cntrl", "digit", "graph", "lower", "print", "punct", "space", "upper", "xdigit" };
int wcscoll(const wchar_t *a, const wchar_t *b) { return wcscmp(a, b); }
size_t wcsxfrm(wchar_t *d, const wchar_t *s, size_t n) { size_t l = wcslen(s); if (n) { wcsncpy(d, s, n - 1); d[n - 1] = 0; } return l; }
static size_t narrow(char *b, const wchar_t *s, size_t n) { size_t i = 0; while (s[i] && i + 1 < n && s[i] < 128 && s[i] >= 0) { b[i] = s[i]; i++; } b[i] = 0; return i; }
long wcstol(const wchar_t *s, wchar_t **e, int base) { char b[80], *p; long r; narrow(b, s, 80); r = strtol(b, &p, base); if (e) *e = (wchar_t *)s + (p - b); return r; }
unsigned long wcstoul(const wchar_t *s, wchar_t **e, int base) { char b[80], *p; unsigned long r; narrow(b, s, 80); r = strtoul(b, &p, base); if (e) *e = (wchar_t *)s + (p - b); return r; }
double wcstod(const wchar_t *s, wchar_t **e) { char b[80], *p; double r; narrow(b, s, 80); r = strtod(b, &p); if (e) *e = (wchar_t *)s + (p - b); return r; }
long double wcstold(const wchar_t *s, wchar_t **e) { return wcstod(s, e); }
float wcstof(const wchar_t *s, wchar_t **e) { char b[80], *p; float r; narrow(b, s, 80); r = strtof(b, &p); if (e) *e = (wchar_t *)s + (p - b); return r; }
long long wcstoll(const wchar_t *s, wchar_t **e, int base) { char b[80], *p; long long r; narrow(b, s, 80); r = strtoll(b, &p, base); if (e) *e = (wchar_t *)s + (p - b); return r; }
unsigned long long wcstoull(const wchar_t *s, wchar_t **e, int base) { char b[80], *p; unsigned long long r; narrow(b, s, 80); r = strtoull(b, &p, base); if (e) *e = (wchar_t *)s + (p - b); return r; }
/* the wide printf family goes through the narrow one (field widths count bytes) */
static char *mbs(const wchar_t *w) { size_t n = wcslen(w) * 4 + 1; char *b = malloc(n); if (b && wcstombs(b, w, n) == (size_t)-1) { free(b); b = 0; } return b; }
int vfwprintf(FILE *f, const wchar_t *w, va_list ap) { char *b = mbs(w); int r; if (!b) return -1; r = vfprintf(f, b, ap); free(b); return r; }
int vwprintf(const wchar_t *w, va_list ap) { return vfwprintf(stdout, w, ap); }
int fwprintf(FILE *f, const wchar_t *w, ...) { va_list ap; int r; va_start(ap, w); r = vfwprintf(f, w, ap); va_end(ap); return r; }
int wprintf(const wchar_t *w, ...) { va_list ap; int r; va_start(ap, w); r = vfwprintf(stdout, w, ap); va_end(ap); return r; }
int vswprintf(wchar_t *d, size_t n, const wchar_t *w, va_list ap) {
	char *b = mbs(w), *o = 0; int r = -1; va_list aq; size_t l;
	if (!b) return -1;
	va_copy(aq, ap); r = vsnprintf(0, 0, b, aq); va_end(aq);
	if (r >= 0 && (o = malloc(r + 1))) { vsnprintf(o, r + 1, b, ap); l = mbstowcs(d, o, n); r = l == (size_t)-1 || l >= n ? -1 : (int)l; if (r < 0 && n) d[n - 1] = 0; } else r = -1;
	free(o); free(b); return r;
}
int swprintf(wchar_t *d, size_t n, const wchar_t *w, ...) { va_list ap; int r; va_start(ap, w); r = vswprintf(d, n, w, ap); va_end(ap); return r; }
size_t wcsftime(wchar_t *d, size_t n, const wchar_t *w, const struct tm *t) {
	char *b = mbs(w), *o = malloc(n * 4 + 1); size_t l = 0;
	if (b && o && strftime(o, n * 4 + 1, b, t)) { l = mbstowcs(d, o, n); if (l >= n) l = 0; }
	free(b); free(o); return l;
}
wint_t fgetwc(FILE *f) {
	mbstate_t st = {0}; wchar_t w; char c; int i; size_t r;
	while ((i = getc(f)) != EOF) { c = i; r = mbrtowc(&w, &c, 1, &st); if (r == (size_t)-1) return WEOF; if (r != (size_t)-2) return w; }
	return WEOF;
}
wint_t getwc(FILE *f) { return fgetwc(f); }
wint_t getwchar(void) { return fgetwc(stdin); }
wint_t fputwc(wchar_t w, FILE *f) { char b[8]; mbstate_t st = {0}; size_t n = wcrtomb(b, w, &st); return n == (size_t)-1 || fwrite(b, 1, n, f) != n ? WEOF : w; }
wint_t putwc(wchar_t w, FILE *f) { return fputwc(w, f); }
wint_t putwchar(wchar_t w) { return fputwc(w, stdout); }
int fputws(const wchar_t *s, FILE *f) { while (*s) if (fputwc(*s++, f) == WEOF) return -1; return 0; }
wchar_t *fgetws(wchar_t *s, int n, FILE *f) { wchar_t *p = s; wint_t c = 0; while (--n > 0 && (c = fgetwc(f)) != WEOF) if ((*p++ = c) == '\n') break; *p = 0; return p == s ? 0 : s; }
wint_t ungetwc(wint_t w, FILE *f) { return w >= 0 && w < 128 ? ungetc(w, f) : WEOF; }

/* ---- numbers ---- */
long long strtoll(const char *s, char **e, int b) { return strtoq(s, e, b); }
unsigned long long strtoull(const char *s, char **e, int b) { return strtouq(s, e, b); }
long long atoll(const char *s) { return strtoq(s, 0, 10); }
long long llabs(long long x) { return x < 0 ? -x : x; }
lldiv_t lldiv(long long a, long long b) { lldiv_t r = { a / b, a % b }; return r; }

/* ---- memory and strings ---- */
void *reallocarray(void *p, size_t a, size_t b) { if (b && a > (size_t)-1 / b) { errno = ENOMEM; return 0; } return realloc(p, a * b); }
void explicit_bzero(void *p, size_t n) { volatile char *q = p; while (n--) *q++ = 0; }
void *mempcpy(void *d, const void *s, size_t n) { return (char *)memcpy(d, s, n) + n; }
char *strsignal(int s) { static char b[24]; if (s > 0 && s < NSIG && sys_siglist[s]) return (char *)sys_siglist[s]; sprintf(b, "Signal %d", s); return b; }
int strerror_r(int e, char *b, size_t n) { strlcpy(b, strerror(e), n); return 0; }
void _Exit(int c) { _exit(c); }

/* ---- files ---- */
ssize_t pread(int fd, void *b, size_t n, off_t o) {
	off_t c = lseek(fd, 0, SEEK_CUR); ssize_t r; int e;
	if (c < 0 || lseek(fd, o, SEEK_SET) < 0) return -1;
	r = read(fd, b, n); e = errno; lseek(fd, c, SEEK_SET); errno = e; return r;
}
ssize_t pwrite(int fd, const void *b, size_t n, off_t o) {
	off_t c = lseek(fd, 0, SEEK_CUR); ssize_t r; int e;
	if (c < 0 || lseek(fd, o, SEEK_SET) < 0) return -1;
	r = write(fd, b, n); e = errno; lseek(fd, c, SEEK_SET); errno = e; return r;
}
char *mkdtemp(char *t) {
	int i, n = strlen(t); char *x = t + n - 6; unsigned v; struct timeval tv;
	if (n < 6 || strcmp(x, "XXXXXX")) { errno = EINVAL; return 0; }
	gettimeofday(&tv, 0); v = tv.tv_usec ^ tv.tv_sec << 12 ^ getpid() * 7919;
	for (i = 0; i < 1000; i++, v += 7777) { unsigned q = v, k; for (k = 0; k < 6; k++, q /= 36) x[k] = "0123456789abcdefghijklmnopqrstuvwxyz"[q % 36];
		if (!mkdir(t, 0700)) return t; if (errno != EEXIST) return 0; }
	return 0;
}

/* ---- time ---- */
int clock_gettime(int id, struct timespec *t) {
	static struct timeval last; struct timeval v;
	if (id != CLOCK_REALTIME && id != CLOCK_MONOTONIC) { errno = EINVAL; return -1; }
	if (gettimeofday(&v, 0)) return -1;
	if (id == CLOCK_MONOTONIC) { if (timercmp(&v, &last, <)) v = last; else last = v; }  /* the wall clock, but it never goes back */
	t->tv_sec = v.tv_sec; t->tv_nsec = v.tv_usec * 1000; return 0;
}
int clock_getres(int id, struct timespec *t) { if (t) { t->tv_sec = 0; t->tv_nsec = 1000000000 / 60; } return 0; }
int nanosleep(const struct timespec *t, struct timespec *rem) {
	struct timeval v, a, b;
	v.tv_sec = t->tv_sec; v.tv_usec = (t->tv_nsec + 999) / 1000; if (v.tv_usec > 999999) { v.tv_sec++; v.tv_usec = 0; }
	gettimeofday(&a, 0);
	if (!select(0, 0, 0, 0, &v)) return 0;
	if (rem) { long u; gettimeofday(&b, 0); u = (t->tv_sec - (b.tv_sec - a.tv_sec)) * 1000000 + t->tv_nsec / 1000 - (b.tv_usec - a.tv_usec); if (u < 0) u = 0; rem->tv_sec = u / 1000000; rem->tv_nsec = u % 1000000 * 1000; }
	return -1;
}
struct tm *localtime_r(const time_t *t, struct tm *r) { struct tm *p = localtime(t); return p ? memcpy(r, p, sizeof *r) : 0; }
struct tm *gmtime_r(const time_t *t, struct tm *r) { struct tm *p = gmtime(t); return p ? memcpy(r, p, sizeof *r) : 0; }
char *ctime_r(const time_t *t, char *b) { return strcpy(b, ctime(t)); }
char *asctime_r(const struct tm *t, char *b) { return strcpy(b, asctime(t)); }

int poll(struct pollfd *p, nfds_t n, int ms) {
	fd_set r, w, x; struct timeval v; int m = -1, k, c = 0; nfds_t i;
	FD_ZERO(&r); FD_ZERO(&w); FD_ZERO(&x);
	for (i = 0; i < n; i++) {
		p[i].revents = 0; if (p[i].fd < 0) continue;
		if (p[i].fd >= FD_SETSIZE || fcntl(p[i].fd, F_GETFL, 0) < 0) { p[i].revents = POLLNVAL; c++; continue; }
		if (p[i].events & POLLIN) FD_SET(p[i].fd, &r);
		if (p[i].events & POLLOUT) FD_SET(p[i].fd, &w);
		if (p[i].events & POLLPRI) FD_SET(p[i].fd, &x);
		if (p[i].fd > m) m = p[i].fd;
	}
	if (c) ms = 0;
	v.tv_sec = ms / 1000; v.tv_usec = ms % 1000 * 1000;
	if ((k = select(m + 1, &r, &w, &x, ms < 0 ? 0 : &v)) < 0) return -1;
	for (i = 0; i < n; i++) {
		if (p[i].fd < 0 || p[i].revents) continue;
		if (FD_ISSET(p[i].fd, &r)) p[i].revents |= POLLIN;
		if (FD_ISSET(p[i].fd, &w)) p[i].revents |= POLLOUT;
		if (FD_ISSET(p[i].fd, &x)) p[i].revents |= POLLPRI;
		if (p[i].revents) c++;
	}
	return c;
}

/* ---- math ---- */
double rint(double);
double nearbyint(double x) { return rint(x); }
long lrint(double x) { return rint(x); }
long long llrint(double x) { return rint(x); }
char *tzname[2] = { "UTC", "UTC" };

/* ---- names and addresses (IPv4) ---- */
#include <netdb.h>
void freeaddrinfo(struct addrinfo *a) { while (a) { struct addrinfo *n = a->ai_next; free(a->ai_canonname); free(a); a = n; } }
int getaddrinfo(const char *h, const char *s, const struct addrinfo *hint, struct addrinfo **res) {
	static const struct addrinfo zero; const struct addrinfo *i = hint ? hint : &zero; struct in_addr one, *list[2] = { &one, 0 }, **l = list;
	struct hostent *he = 0; struct addrinfo *head = 0, **tail = &head; int port = 0, t = i->ai_socktype ? i->ai_socktype : SOCK_STREAM; char *e;
	*res = 0;
	if (i->ai_family && i->ai_family != AF_INET) return EAI_FAMILY;
	if (!h && !s) return EAI_NONAME;
	if (s && *s) {
		port = htons(strtoul(s, &e, 10));
		if (*e) { struct servent *se = i->ai_flags & AI_NUMERICSERV ? 0 : getservbyname(s, t == SOCK_DGRAM ? "udp" : "tcp"); if (!se) return EAI_SERVICE; port = se->s_port; }
	}
	if (!h) one.s_addr = htonl(i->ai_flags & AI_PASSIVE ? INADDR_ANY : INADDR_LOOPBACK);
	else if (!inet_aton(h, &one)) {
		if (i->ai_flags & AI_NUMERICHOST) return EAI_NONAME;
		if (!(he = gethostbyname(h))) return h_errno == TRY_AGAIN ? EAI_AGAIN : h_errno == NO_RECOVERY ? EAI_FAIL : EAI_NONAME;
		if (he->h_addrtype != AF_INET) return EAI_FAMILY;
		l = (struct in_addr **)he->h_addr_list;
	}
	for (; *l; l++) {
		struct { struct addrinfo a; struct sockaddr_in s; } *n = calloc(1, sizeof *n);
		if (!n) { freeaddrinfo(head); return EAI_MEMORY; }
		n->s.sin_len = sizeof n->s; n->s.sin_family = AF_INET; n->s.sin_port = port; memcpy(&n->s.sin_addr, *l, 4);
		n->a.ai_family = AF_INET; n->a.ai_socktype = t; n->a.ai_protocol = i->ai_protocol ? i->ai_protocol : t == SOCK_STREAM ? IPPROTO_TCP : t == SOCK_DGRAM ? IPPROTO_UDP : 0;
		n->a.ai_addrlen = sizeof n->s; n->a.ai_addr = (struct sockaddr *)&n->s;
		if (i->ai_flags & AI_CANONNAME && !head) n->a.ai_canonname = strdup(he ? he->h_name : h ? h : "localhost");
		*tail = &n->a; tail = &n->a.ai_next;
	}
	*res = head;
	return head ? 0 : EAI_NONAME;
}
int getnameinfo(const struct sockaddr *sa, socklen_t l, char *h, socklen_t hl, char *s, socklen_t sl, int f) {
	const struct sockaddr_in *a = (const void *)sa; struct hostent *he; struct servent *se;
	if (sa->sa_family != AF_INET) return EAI_FAMILY;
	if (h && hl) {
		he = f & NI_NUMERICHOST ? 0 : gethostbyaddr((char *)&a->sin_addr, 4, AF_INET);
		if (!he && f & NI_NAMEREQD) return EAI_NONAME;
		if (strlcpy(h, he ? he->h_name : inet_ntoa(a->sin_addr), hl) >= hl) return EAI_OVERFLOW;
	}
	if (s && sl) {
		se = f & NI_NUMERICSERV ? 0 : getservbyport(a->sin_port, f & NI_DGRAM ? "udp" : "tcp");
		if (se ? strlcpy(s, se->s_name, sl) >= sl : snprintf(s, sl, "%d", ntohs(a->sin_port)) >= sl) return EAI_OVERFLOW;
	}
	return 0;
}
const char *gai_strerror(int e) {
	switch (e) {
	case 0: return "Success"; case EAI_NONAME: return "Name does not resolve"; case EAI_AGAIN: return "Try again"; case EAI_FAIL: return "Non-recoverable error";
	case EAI_FAMILY: return "Unrecognized address family or invalid length"; case EAI_SERVICE: return "Unrecognized service"; case EAI_MEMORY: return "Out of memory";
	case EAI_SYSTEM: return "System error"; case EAI_OVERFLOW: return "Overflow";
	}
	return "Unknown error";
}
/* 4.4BSD can only tell a process its own group */
pid_t getpgid(pid_t p) { if (p == 0 || p == getpid()) return getpgrp(); errno = EPERM; return -1; }
int mt_usleep(unsigned u) { struct timespec t; t.tv_sec = u / 1000000; t.tv_nsec = u % 1000000 * 1000; return nanosleep(&t, 0); }
intmax_t strtoimax(const char *s, char **e, int b) { return strtoll(s, e, b); }
uintmax_t strtoumax(const char *s, char **e, int b) { return strtoull(s, e, b); }
intmax_t imaxabs(intmax_t n) { return n < 0 ? -n : n; }
