/* mihari: the package manager for Power MachTen.

   Checksums: a download is compared with the SHA-256 in the index. Inside a package gzip's CRC covers everything, and nothing is
   swapped in before its end was reached. What was written is read back and compared with a cheap sum, because half a program freezes
   the whole Mac. So installing never computes a SHA-256 per file; "check" does. MachTen takes the processor away from nobody, so a
   long job gives it back by itself a few times a second. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <ctype.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>
#ifdef __linux__
#include <sys/statvfs.h>
#else
#include <sys/mount.h>
#endif
#include <zlib.h>

#define URL "https://github.com/noas-slopware/mahiro/releases/download/packages"
static const char help[] =
"The package manager for Power MachTen.\n\n"
"	mihari update                 read the list of packages again\n"
"	mihari search [WORD]          what there is\n"
"	mihari install NAME...        install, with everything it needs (a .tgz file works too, \"all\" is everything)\n"
"	mihari upgrade [NAME...]      newer versions of what is installed\n"
"	mihari remove NAME...\n"
"	mihari list                   what is installed\n"
"	mihari info NAME\n"
"	mihari files NAME\n"
"	mihari owns FILE              which package a file belongs to\n"
"	mihari check [NAME...]        are all files still what they were\n\n"
"-y doesn't ask. Nearly everything goes to /usr/local. perl, openssl, make and zlib replace MachTen's own in /usr.\n"
"Whatever a package replaces is kept in /usr/local/var/original and comes back when the package goes.\n";

typedef struct { char *name, *hash; } File;
typedef struct Pkg {
	char *name, *version, *about, *home, *file, *sha;
	char **needs;		/* lists end with 0 */
	double size, installed, system;
	int stays, have, nf; File *f;		/* f: read when somebody asks */
	struct Pkg *next;
} Pkg;

static char P[512], L[600], DB[640], CACHE[640], ORIG[640], buf[65536];
static int yes, force;
static Pkg *have, *idx;

/* ---- small things ---- */
static char **halfway; static int nhalf;	/* new files that are not in place yet: a stop removes them */
static void tidy(void) { while (nhalf) unlink(halfway[--nhalf]); }
static void die(const char *f, ...)
{
	va_list a; fflush(stdout); tidy(); fputs("mihari: ", stderr); va_start(a, f); vfprintf(stderr, f, a); va_end(a); fputc('\n', stderr); exit(1);
}
static void stopped(int s) { tidy(); write(2, "\nstopped\n", 9); _exit(1); }
static void *get(size_t n) { void *p = malloc(n ? n : 1); if (!p) die("not enough memory"); return p; }
static void *more(void *o, size_t n) { void *p = realloc(o, n); if (!p) die("not enough memory"); return p; }
static char *fmt(const char *f, ...)
{
	char b[4096], *r; va_list a; int n; va_start(a, f); n = vsnprintf(b, sizeof b, f, a); va_end(a);
	if (n < 0 || n >= (int)sizeof b) die("a name is too long"); r = get(n + 1); memcpy(r, b, n + 1); return r;
}
static int there(const char *f) { struct stat s; return !lstat(f, &s); }
static int isdir(const char *f) { struct stat s; return !stat(f, &s) && S_ISDIR(s.st_mode); }
static int islink(const char *f) { struct stat s; return !lstat(f, &s) && S_ISLNK(s.st_mode); }
static int isreg(const char *f) { struct stat s; return !stat(f, &s) && S_ISREG(s.st_mode); }
static const char *size(double n) { static char b[4][32]; static int i; char *r = b[i++ & 3]; if (n >= 1048576) sprintf(r, "%.1f MB", n / 1048576); else sprintf(r, "%.0f KB", (double)(long)((n + 1023) / 1024)); return r; }
static double disk(Pkg *p) { return p ? p->installed + p->system : 0; }
static void breathe(void)
{
	static struct timeval last; struct timeval t; gettimeofday(&t, 0);
	if ((t.tv_sec - last.tv_sec) * 1000 + (t.tv_usec - last.tv_usec) / 1000 < 200 && t.tv_sec >= last.tv_sec) return;
	t.tv_sec = 0; t.tv_usec = 16000; select(0, 0, 0, 0, &t); gettimeofday(&last, 0);
}
static char *path(const char *f)	/* nothing in a package may leave /usr */
{
	const char *p = f;
	if (*f == '/' || !*f) die("bad file name in the package: %s", f);
	for (; p; p = strchr(p, '/')) { if (*p == '/') p++; if (!strncmp(p, "..", 2) && (!p[2] || p[2] == '/')) die("bad file name in the package: %s", f); }
	return fmt("%s/%s", P, f);
}
static void all(int fd, const char *b, size_t n, const char *f, const char *what)
{
	while (n) { ssize_t k = write(fd, b, n); if (k <= 0) { if (k < 0 && errno == EINTR) continue; if (errno == ENOSPC) die("no room left on the disk, %s is as it was", what); die("%s: %s", f, strerror(errno)); } b += k; n -= k; }
}
static void must(int r, const char *f) { if (r) die("%s: %s", f, strerror(errno)); }
static char *slurp(const char *f, size_t max, size_t *len)
{
	struct stat s; int fd = open(f, O_RDONLY); size_t n = 0, w; ssize_t k; char *b;
	if (fd < 0) return 0;
	if (fstat(fd, &s)) die("%s: %s", f, strerror(errno));
	w = s.st_size; if (max && w > max) w = max; b = get(w + 1);
	while (n < w && (k = read(fd, b + n, w - n)) > 0) n += k;
	close(fd); b[n] = 0; if (len) *len = n; return b;
}

/* ---- SHA-256 ---- */
typedef struct { unsigned h[8], n; double len; unsigned char b[64]; } Sha;
static const unsigned K[64] = {
0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
#define R(x, n) ((x) >> (n) | (x) << (32 - (n)))
#define T(a, b, c, d, e, f, g, h, i, w) h += (R(e, 6) ^ R(e, 11) ^ R(e, 25)) + (g ^ (e & (f ^ g))) + K[i] + (w); d += h; h += (R(a, 2) ^ R(a, 13) ^ R(a, 22)) + ((a & b) | (c & (a | b)));
#define W(i) (w[(i) & 15] += (R(w[((i) + 1) & 15], 7) ^ R(w[((i) + 1) & 15], 18) ^ w[((i) + 1) & 15] >> 3) + w[((i) + 9) & 15] + (R(w[((i) + 14) & 15], 17) ^ R(w[((i) + 14) & 15], 19) ^ w[((i) + 14) & 15] >> 10))
#define E8(i, V) T(a, b, c, d, e, f, g, h, i, V(i)) T(h, a, b, c, d, e, f, g, i + 1, V((i + 1))) T(g, h, a, b, c, d, e, f, i + 2, V((i + 2))) T(f, g, h, a, b, c, d, e, i + 3, V((i + 3))) \
	T(e, f, g, h, a, b, c, d, i + 4, V((i + 4))) T(d, e, f, g, h, a, b, c, i + 5, V((i + 5))) T(c, d, e, f, g, h, a, b, i + 6, V((i + 6))) T(b, c, d, e, f, g, h, a, i + 7, V((i + 7)))
#define V0(i) w[i]
static void block(unsigned *s, const unsigned char *p)
{
	unsigned w[16], a = s[0], b = s[1], c = s[2], d = s[3], e = s[4], f = s[5], g = s[6], h = s[7]; int i;
	for (i = 0; i < 16; i++, p += 4) w[i] = (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
	E8(0, V0) E8(8, V0)
	for (i = 16; i < 64; i += 8) { E8(i, W) }
	s[0] += a; s[1] += b; s[2] += c; s[3] += d; s[4] += e; s[5] += f; s[6] += g; s[7] += h;
}
static void sha_start(Sha *s) { static const unsigned h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 }; memcpy(s->h, h, 32); s->n = 0; s->len = 0; }
static void sha_add(Sha *s, const void *v, size_t n)
{
	const unsigned char *p = v; s->len += n;
	if (s->n) { size_t k = 64 - s->n; if (k > n) k = n; memcpy(s->b + s->n, p, k); s->n += k; p += k; n -= k; if (s->n < 64) return; block(s->h, s->b); s->n = 0; }
	for (; n >= 64; p += 64, n -= 64) block(s->h, p);
	memcpy(s->b, p, n); s->n = n;
}
static void sha_end(Sha *s, char *out)
{
	double len = s->len; unsigned hi = (unsigned)(len / 536870912.0), lo = (unsigned)(len - hi * 536870912.0) << 3; int i;
	s->b[s->n++] = 0x80; if (s->n > 56) { memset(s->b + s->n, 0, 64 - s->n); block(s->h, s->b); s->n = 0; }
	memset(s->b + s->n, 0, 56 - s->n);
	for (i = 0; i < 4; i++) { s->b[56 + i] = hi >> (24 - 8 * i); s->b[60 + i] = lo >> (24 - 8 * i); }
	block(s->h, s->b); for (i = 0; i < 8; i++) sprintf(out + 8 * i, "%08x", s->h[i]);
}
/* is this file what the list says? a link is ">target" there */
static int is(const char *f, const char *want)
{
	char h[65]; Sha s; int fd; ssize_t n;
	if (islink(f)) { char t[1024]; n = readlink(f, t, sizeof t - 1); if (n < 0) return 0; t[n] = 0; return *want == '>' && !strcmp(t, want + 1); }
	if (*want == '>' || (fd = open(f, O_RDONLY)) < 0) return 0;
	sha_start(&s); while ((n = read(fd, buf, sizeof buf)) > 0) { sha_add(&s, buf, n); breathe(); }
	close(fd); sha_end(&s, h); return !n && !strcmp(h, want);
}

/* ---- the JSON that mkrepo.py writes. Strings are cut out of the text in place ---- */
static const char *jwhat; static char *J;
static void jbad(void) { die("%s is damaged", jwhat); }
static int jpeek(void) { while (*J == ' ' || *J == '\n' || *J == '\t' || *J == '\r') J++; return *J; }
static void jeat(int c) { if (jpeek() != c) jbad(); J++; }
static char *jstr(void)
{
	char *s, *o; jeat('"');
	for (s = o = J; *J != '"'; ) {
		if (!*J) jbad();
		if (*J != '\\') { *o++ = *J++; continue; }
		switch (*++J) {
		case 'n': *o++ = '\n'; break; case 't': *o++ = '\t'; break; case 'r': *o++ = '\r'; break; case 'b': *o++ = '\b'; break; case 'f': *o++ = '\f'; break;
		case 'u': { unsigned c = 0; int i; for (i = 1; i < 5; i++) { int d = J[i]; if (!isxdigit(d & 255)) jbad(); c = c << 4 | (isdigit(d) ? d - '0' : (d | 32) - 'a' + 10); }
			J += 4; if (c < 0x80) *o++ = c; else if (c < 0x800) { *o++ = 0xc0 | c >> 6; *o++ = 0x80 | (c & 63); } else { *o++ = 0xe0 | c >> 12; *o++ = 0x80 | (c >> 6 & 63); *o++ = 0x80 | (c & 63); } break; }
		case 0: jbad(); default: *o++ = *J; }
		J++;
	}
	J++; *o = 0; return s;
}
static void jskip(void)
{
	int c = jpeek();
	if (c == '"') jstr();
	else if (c == '{' || c == '[') { int e = c == '{' ? '}' : ']'; J++; while (jpeek() != e) { if (c == '{') { jstr(); jeat(':'); } jskip(); if (jpeek() == ',') J++; else if (*J != e) jbad(); } J++; }
	else { if (!c) jbad(); while (*J && !strchr(",]} \n\t\r", *J)) J++; }
}
static char **jlist(void)
{
	char **l = get(sizeof *l); int n = 0; jeat('[');
	while (jpeek() != ']') { l = more(l, (n + 2) * sizeof *l); l[n++] = jstr(); if (jpeek() == ',') J++; else if (*J != ']') jbad(); }
	J++; l[n] = 0; return l;
}
static double jnum(void) { double d; char *e; jpeek(); d = strtod(J, &e); if (e == J) jbad(); J = e; return d; }
static void jfiles(Pkg *p)
{
	int room = 0; jeat('{'); p->nf = 0; p->f = get(sizeof *p->f);
	while (jpeek() != '}') {
		if (p->nf == room) p->f = more(p->f, (room = room ? room * 2 : 64) * sizeof *p->f);
		p->f[p->nf].name = jstr(); jeat(':'); p->f[p->nf++].hash = jstr(); if (jpeek() == ',') J++; else if (*J != '}') jbad();
	}
	J++;
}
/* one package. head: only what stands before the list of files. Returns 0 if that is not all there */
static Pkg *jpkg(int head)
{
	Pkg *p = get(sizeof *p); char *k; memset(p, 0, sizeof *p); p->version = p->about = p->home = ""; jeat('{');
	while (jpeek() != '}') {
		k = jstr(); jeat(':');
		if (!strcmp(k, "files")) { if (head) return p; jfiles(p); }
		else if (!strcmp(k, "name")) p->name = jstr(); else if (!strcmp(k, "version")) p->version = jstr();
		else if (!strcmp(k, "about")) p->about = jstr(); else if (!strcmp(k, "home")) p->home = jstr();
		else if (!strcmp(k, "file")) p->file = jstr(); else if (!strcmp(k, "sha256")) p->sha = jstr();
		else if (!strcmp(k, "needs")) p->needs = jlist();
		else if (!strcmp(k, "size")) p->size = jnum(); else if (!strcmp(k, "installed")) p->installed = jnum();
		else if (!strcmp(k, "system") && jpeek() != 't' && *J != 'f') p->system = jnum();
		else if (!strcmp(k, "stays")) { p->stays = jpeek() == 't'; jskip(); } else jskip();
		if (jpeek() == ',') J++; else if (*J != '}') jbad();
	}
	J++; if (!p->name) jbad();
	return p;
}
static Pkg *find(Pkg *l, const char *n) { for (; l; l = l->next) if (!strcmp(l->name, n)) return l; return 0; }
static Pkg *parse(const char *what, char *text, int head) { jwhat = what; J = text; return jpkg(head); }

/* ---- what is installed ---- */
static int byname(const void *a, const void *b) { return strcmp(*(char **)a, *(char **)b); }
static void installed(void)
{
	DIR *d = opendir(DB); struct dirent *e; char **l = 0; int n = 0, i; Pkg **end = &have;
	if (!d) return;
	while ((e = readdir(d))) { int k = strlen(e->d_name); if (k > 5 && !strcmp(e->d_name + k - 5, ".json")) { l = more(l, (n + 1) * sizeof *l); l[n++] = fmt("%s/%s", DB, e->d_name); } }
	closedir(d); if (n) qsort(l, n, sizeof *l, byname);
	for (i = 0; i < n; i++) {
		char *t = slurp(l[i], 4096, 0), *q = t ? strstr(t, "\"files\"") : 0;	/* the list of files comes last */
		if (!q) { free(t); t = slurp(l[i], 0, 0); }
		if (!t) die("%s: %s", l[i], strerror(errno));
		*end = parse(l[i], t, 1); (*end)->have = 1; end = &(*end)->next;
	}
}
static void files(Pkg *p)	/* read the list of files too */
{
	char *f, *t; Pkg *q; if (p->f) return;
	f = fmt("%s/%s.json", DB, p->name); if (!(t = slurp(f, 0, 0))) die("%s: %s", f, strerror(errno));
	q = parse(f, t, 0); if (!q->f) jbad(); p->f = q->f; p->nf = q->nf;
}
/* who owns which file: a hash table, made when the first package goes in */
typedef struct { char *name, *hash; Pkg *p; } Own;
static Own *own; static unsigned room, used;
static unsigned hash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h ^ h >> 15; }
static Own *slot(const char *n) { unsigned i = hash(n) & (room - 1); while (own[i].name && strcmp(own[i].name, n)) i = (i + 1) & (room - 1); return own + i; }
static void owns(Pkg *p)
{
	int i; files(p);
	while ((used + p->nf) * 2 >= room) { Own *o = own; unsigned r = room, k; room = room ? room * 2 : 16384; own = get(room * sizeof *own); memset(own, 0, room * sizeof *own); for (k = 0; k < r; k++) if (o[k].name) *slot(o[k].name) = o[k]; free(o); }
	for (i = 0; i < p->nf; i++) { Own *o = slot(p->f[i].name); if (!o->name) { o->name = p->f[i].name; used++; } o->hash = p->f[i].hash; o->p = p; }
}

/* ---- files ---- */
static void folders(const char *d)	/* like mkdir -p, but remembers the new ones, to clean up after the last package that used them */
{
	char *u, *s; int fd, n;
	if (isdir(d)) return;
	u = fmt("%s", d); if ((s = strrchr(u, '/')) && s != u) { *s = 0; folders(u); }
	free(u); if (mkdir(d, 0755) && errno != EEXIST) die("%s: %s", d, strerror(errno));
	n = strlen(P); if (strncmp(d, P, n) || d[n] != '/' || !strncmp(d, DB, strlen(DB)) || !isdir(DB)) return;
	u = fmt("%s/folders", DB); if ((fd = open(u, O_WRONLY | O_CREAT | O_APPEND, 0644)) < 0) die("%s: %s", u, strerror(errno));
	free(u); u = fmt("%s\n", d + n + 1); all(fd, u, strlen(u), "folders", "it"); close(fd); free(u);
}
static void parent(const char *f) { char *u = fmt("%s", f), *s = strrchr(u, '/'); if (s && s != u) { *s = 0; folders(u); } free(u); }
/* the cheap sum of a file as the disk has it */
static int same(const char *f, uLong sum, double len)
{
	int fd = open(f, O_RDONLY); uLong a = adler32(0, 0, 0); ssize_t n; if (fd < 0) return 0;
	while ((n = read(fd, buf, sizeof buf)) > 0) { a = adler32(a, (Bytef *)buf, n); len -= n; breathe(); }
	close(fd); return !n && !len && a == sum;
}
static void stamp(const char *f, time_t t) { struct timeval v[2]; v[0].tv_sec = v[1].tv_sec = t; v[0].tv_usec = v[1].tv_usec = 0; utimes(f, v); }
static void copy(const char *a, const char *b)	/* to another disk maybe; b is whole or not there */
{
	char *n = fmt("%s.new~", b); struct stat s; must(lstat(a, &s), a); unlink(n);
	if (S_ISLNK(s.st_mode)) { char t[1024]; int k = readlink(a, t, sizeof t - 1); if (k < 0) die("%s: %s", a, strerror(errno)); t[k] = 0; must(symlink(t, n), n); }
	else {
		int i = open(a, O_RDONLY), o = open(n, O_WRONLY | O_CREAT | O_EXCL, 0600); uLong h = adler32(0, 0, 0); ssize_t k; double len = 0;
		if (i < 0 || o < 0) die("could not copy %s: %s", a, strerror(errno));
		while ((k = read(i, buf, sizeof buf)) > 0) { h = adler32(h, (Bytef *)buf, k); len += k; all(o, buf, k, n, a); breathe(); }
		close(i); if (close(o) || k || !same(n, h, len)) { unlink(n); die("could not copy %s", a); }
		if (!geteuid()) chown(n, s.st_uid, s.st_gid);
		chmod(n, s.st_mode & 07777); stamp(n, s.st_mtime);
	}
	must(rename(n, b), b); free(n);
}
static int lister(char *const *v, int quiet)	/* run a program */
{
	int p, s, fd; fflush(stdout);
	if (!(p = vfork())) { if (quiet && (fd = open("/dev/null", O_WRONLY)) >= 0) dup2(fd, 1); execvp(v[0], v); _exit(127); }
	if (p < 0) return -1;
	while (waitpid(p, &s, 0) < 0) if (errno != EINTR) return -1;
	return s;
}
static int longest(const void *a, const void *b) { const char *x = *(char **)a, *y = *(char **)b; int d = strlen(y) - strlen(x); return d ? d : strcmp(x, y); }
static void drop(Pkg *m, int keep)	/* remove its files; keep: but for those a package has now */
{
	char *f, *k, *t, *s, **l = 0; int i, n = 0; files(m);
	for (i = 0; i < m->nf; i++) {
		char *r = m->f[i].name; breathe();
		if (keep) { Own *o = slot(r); if (o->name && o->p && o->p != m) continue; }
		f = path(r); k = fmt("%s/%s", ORIG, r);
		if (there(k)) { copy(k, f); unlink(k); }
		else if (!strncmp(r, "local/etc/", 10) && isreg(f) && !is(f, m->f[i].hash)) printf("  kept %s, you changed it\n", f);
		else if (unlink(f) && errno != ENOENT && errno != ENOTDIR) die("%s: %s", f, strerror(errno));
		free(f); free(k);
	}
	f = fmt("%s/folders", DB); if (!(t = slurp(f, 0, 0))) return;
	for (s = strtok(t, "\n"); s; s = strtok(0, "\n")) { l = more(l, (n + 1) * sizeof *l); l[n++] = s; }
	qsort(l, n, sizeof *l, longest);
	for (i = 0; i < n; i++) { char *d = path(l[i]); if (!isdir(d) || !rmdir(d) || (i && !strcmp(l[i], l[i - 1]))) l[i] = 0, i = i; free(d); if (!l[i]) { memmove(l + i, l + i + 1, (n - i - 1) * sizeof *l); n--; i--; } }
	k = fmt("%s~", f); { FILE *o = fopen(k, "w"); if (!o) die("%s: %s", k, strerror(errno)); for (i = 0; i < n; i++) fprintf(o, "%s\n", l[i]); must(fclose(o), k); } must(rename(k, f), f);
}

/* ---- put one package in place: files are written under a new name and checked before the first one is swapped in ---- */
static gzFile gz; static const char *tgz;
static void want(void *b, unsigned n) { if (gzread(gz, b, n) != (int)n) die("%s is damaged", tgz); }
static double octal(const char *s, int n) { double v = 0; while (n && *s == ' ') s++, n--; while (n-- && *s >= '0' && *s <= '7') v = v * 8 + *s++ - '0'; return v; }
static int header(char *h, char *name, double *len)	/* 0 at the end */
{
	unsigned s = 256; int i; want(h, 512); if (!*h) return 0;
	for (i = 0; i < 512; i++) if (i < 148 || i > 155) s += (unsigned char)h[i];
	if (s != (unsigned)octal(h + 148, 8)) die("%s is damaged", tgz);
	if (h[345] && !memcmp(h + 257, "ustar", 5)) sprintf(name, "%.155s/%.100s", h + 345, h); else sprintf(name, "%.100s", h);
	*len = octal(h + 124, 12); return 1;
}
static void past(double n) { while (n > 0) { unsigned k = n > sizeof buf ? sizeof buf : (unsigned)n; want(buf, k); n -= k; breathe(); } }
static double pad(double n) { long k = (long)(n / 512); return n > k * 512.0 ? (k + 1) * 512.0 - n : 0; }
static void record(Pkg *m, const char *text, size_t n)
{
	char *f, *t; int fd; folders(DB); f = fmt("%s/%s.json", DB, m->name); t = fmt("%s~", f);
	if ((fd = open(t, O_WRONLY | O_CREAT | O_TRUNC, 0644)) < 0) die("%s: %s", t, strerror(errno));
	all(fd, text, n, t, m->name); must(close(fd), t); must(rename(t, f), f);
}
static void unpack(const char *file)
{
	char h[512], name[300], *text, *raw, *f, *n, *dir = 0; double len; Pkg *m, *old, *q, **e; int i, fd, todo = 0, seen = 0; size_t tl;
	struct Todo { char *n, *f, *r; } *t; static char empty[1];
	tgz = file; if (!(gz = gzopen(file, "rb"))) die("%s is not there", file);
	gzbuffer(gz, 65536);
	if (!header(h, name, &len) || strcmp(name, ".PKG.json")) die("%s is not a package", file);
	tl = (size_t)len; text = get(tl + 1); want(text, tl); text[tl] = 0; past(pad(len)); raw = get(tl); memcpy(raw, text, tl);
	m = parse(file, text, 0); m->have = 1; if (!m->f) jbad();
	old = find(have, m->name);
	if (old && !strcmp(old->version, m->version) && !force) { puts("  is already there"); gzclose(gz); return; }
	if (!own) for (q = have; q; q = q->next) owns(q); if (!room) { room = 16384; own = get(room * sizeof *own); memset(own, 0, room * sizeof *own); }
	for (i = 0; i < m->nf; i++) { Own *o = slot(m->f[i].name); if (o->name && o->p && o->p != old) die("%s and %s both have %s", m->name, o->p->name, m->f[i].name); }
	folders(DB); t = get((m->nf + 1) * sizeof *t); halfway = more(halfway, (m->nf + 1) * sizeof *halfway);
	/* the archive has the files in the order of the list */
	for (i = 0; header(h, name, &len); ) {
		char *hh; int k = i; Own *o; mode_t mode = (mode_t)octal(h + 100, 8) & 07755; time_t when = (time_t)octal(h + 136, 12);
		while (k < m->nf && strcmp(m->f[k].name, name)) k++;
		if (k == m->nf) for (k = 0; k < i && strcmp(m->f[k].name, name); k++) ;
		if (k == m->nf || (k == i && strcmp(m->f[k < m->nf ? k : 0].name, name))) die("%s is not in the list of the package", name);
		i = k + 1; seen++; hh = m->f[k].hash; f = path(name); breathe();
		/* an update changes a few files of many, the rest can stay */
		if (old && !force && (o = slot(name))->name && o->p == old && !strcmp(o->hash, hh)) {
			struct stat s; if (!lstat(f, &s) && (S_ISLNK(s.st_mode) ? is(f, hh) : *hh != '>' && (double)s.st_size == len)) { past(len + pad(len)); free(f); continue; } }
		{ char *s = strrchr(f, '/'); *s = 0; if (!dir || strcmp(dir, f)) { folders(f); free(dir); dir = fmt("%s", f); } *s = '/'; }
		n = fmt("%s.new~", f); unlink(n);
		t[todo].n = n; t[todo].f = f; t[todo++].r = m->f[k].name;
		if (h[156] == '2') { char to[101]; sprintf(to, "%.100s", h + 157); if (*hh != '>' || strcmp(hh + 1, to)) die("%s is damaged", name); must(symlink(to, n), n); halfway[nhalf++] = n; }
		else if (h[156] == '0' || !h[156]) {
			uLong a = adler32(0, 0, 0); double left = len;
			if (*hh == '>') die("%s is damaged", name);
			if ((fd = open(n, O_WRONLY | O_CREAT | O_EXCL, mode)) < 0) die("%s: %s", n, strerror(errno));
			halfway[nhalf++] = n;
			while (left > 0) { unsigned c = left > sizeof buf ? sizeof buf : (unsigned)left; want(buf, c); a = adler32(a, (Bytef *)buf, c); all(fd, buf, c, n, m->name); left -= c; breathe(); }
			if (close(fd)) die("%s: %s", n, strerror(errno)); if (!same(n, a, len)) die("%s arrived damaged on the disk", name);
			stamp(n, when); past(pad(len));
		} else die("%s: what kind of file is that", name);
	}
	while ((i = gzread(gz, buf, sizeof buf)) > 0) ;	/* to the end: there is the checksum */
	if (i < 0 || gzclose(gz) != Z_OK) die("%s is damaged", file);
	if (seen != m->nf) die("%d files are missing in %s", m->nf - seen, m->name);
	for (i = 0; i < todo; i++) {
		char *r = t[i].r; Own *o = slot(r); f = t[i].f; n = t[i].n; breathe();
		/* a settings file somebody changed stays, the new one goes next to it */
		if (o->name && o->p && !strncmp(r, "local/etc/", 10) && isreg(f)) { int k; for (k = 0; strcmp(m->f[k].name, r); k++) ;
			if (!is(f, o->hash) && !is(f, m->f[k].hash)) { char *x = fmt("%s.new", f); must(rename(n, x), x); printf("  %s was changed by you, the new one is %s\n", f, x); free(x); continue; } }
		if (!(o->name && o->p) && there(f)) {	/* it was here before us */
			char *k = fmt("%s/%s", ORIG, r);
			if (isdir(f) && !islink(f)) die("%s is a folder", f);
			if (!there(k)) { parent(k); copy(f, k); }
			free(k);
		}
		must(rename(n, f), f);
	}
	nhalf = 0; record(m, raw, tl); free(raw);
	owns(m); if (old) { drop(old, 1); for (i = 0; i < old->nf; i++) { Own *o = slot(old->f[i].name); if (o->p == old) o->p = 0, o->hash = empty; } for (e = &have; *e != old; e = &(*e)->next) ; *e = old->next; }
	m->next = have; have = m; for (i = 0; i < todo; i++) { free(t[i].n); free(t[i].f); } free(t); free(dir);
	sync();
}

/* ---- the network, and what to do ---- */
static void root(void) { if ((geteuid() && !strcmp(P, "/usr")) || access(L, W_OK)) die("only root can do this"); }
static void fetch(const char *name, const char *to, const char *sum, double total)
{
	char *c = fmt("%s/etc/packages.url", L), *s = slurp(c, 0, 0), *u, *part = fmt("%s.part", to), *v[16]; int n = 0, r;
	if (s) s[strcspn(s, " \t\r\n")] = 0; if (!s || !*s) s = URL;
	r = strlen(s); while (r && s[r - 1] == '/') r--;
	u = fmt("%.*s/%s", r, s, name); parent(to);
	c = fmt("%s/bin/curl", L); v[n++] = access(c, X_OK) ? "curl" : c; v[n++] = "-fL"; v[n++] = "-A"; v[n++] = "mihari/1"; v[n++] = "--connect-timeout"; v[n++] = "60";
	if (isatty(2) && total > 500000) { printf("%s\n", name); v[n++] = "-#"; } else v[n++] = "-sS";
	v[n++] = "-o"; v[n++] = part; v[n++] = u; v[n] = 0;
	if (lister(v, 0)) { unlink(part); die("could not get %s", u); }
	if (sum && !is(part, sum)) { unlink(part); die("%s arrived damaged, nothing changed. Try again", name); }
	must(rename(part, to), to);
}
static void index_(int new)
{
	char *f = fmt("%s/index.json", CACHE), *t; Pkg **end = &idx;
	if (new || !there(f)) { root(); fetch("index.json", f, 0, 0); }
	if (!(t = slurp(f, 0, 0))) die("%s: %s", f, strerror(errno));
	jwhat = f; J = t; jeat('{');
	while (jpeek() != '}') {
		if (strcmp(jstr(), "packages")) { jeat(':'); jskip(); }
		else { jeat(':'); jeat('{'); while (jpeek() != '}') { jstr(); jeat(':'); *end = jpkg(0); end = &(*end)->next; if (jpeek() == ',') J++; else if (*J != '}') jbad(); } J++; }
		if (jpeek() == ',') J++; else if (*J != '}') jbad();
	}
}
static int newer(const char *a, const char *b)	/* numbers count as numbers, and more than letters */
{
	for (;;) {
		while (*a && !isdigit(*a & 255) && !islower(*a & 255)) a++; while (*b && !isdigit(*b & 255) && !islower(*b & 255)) b++;
		if (!*a || !*b) return *a && !*b;
		if (isdigit(*a & 255) != isdigit(*b & 255)) return isdigit(*a & 255) != 0;
		if (isdigit(*a & 255)) { double x = strtod(a, 0), y; x = 0; while (isdigit(*a & 255)) x = x * 10 + *a++ - '0'; for (y = 0; isdigit(*b & 255); ) y = y * 10 + *b++ - '0'; if (x != y) return x > y; }
		else { while (islower(*a & 255) && *a == *b) a++, b++; if (islower(*a & 255) || islower(*b & 255)) return islower(*a & 255) && (!islower(*b & 255) || *a > *b); }
	}
}
static double room_in(const char *d)
{
#ifdef __linux__
	struct statvfs s; return statvfs(d, &s) ? -1 : (double)s.f_bavail * s.f_frsize;
#else
	struct statfs s; return statfs(d, &s) ? -1 : (double)s.f_bavail * s.f_bsize;
#endif
}
static void ask(const char *q)
{
	char a[64]; int n; if (yes) return; printf("%s [Y/n] ", q); fflush(stdout);
	if (!fgets(a, sizeof a, stdin)) exit(1);
	n = strcspn(a, "\r\n"); a[n] = 0; if (*a && strcasecmp(a, "y") && strcasecmp(a, "yes")) exit(1);
}
static Pkg **todo; static int ntodo;
static void plan(const char *n, const char *by)
{
	static char **seen; static int ns; int i; Pkg *p = find(idx, n);
	for (i = 0; i < ns; i++) if (!strcmp(seen[i], n)) return;
	seen = more(seen, (ns + 1) * sizeof *seen); seen[ns++] = (char *)n;
	if (!p) { if (by && find(have, n)) return; if (by) die("no package called %s, which %s needs", n, by); die("no package called %s. Try: mihari search", n); }
	if (p->needs) for (i = 0; p->needs[i]; i++) if (!find(have, p->needs[i])) plan(p->needs[i], n);
	todo = more(todo, (ntodo + 1) * sizeof *todo); todo[ntodo++] = p;
}
static double part(Pkg *p, int sys) { return p ? sys ? p->system : p->installed : 0; }
static void put(void)
{
	double bytes = 0, grow = 0, n, most, f; int i, k, j = 0; Pkg *h;
	for (i = 0; i < ntodo; i++) if (!(h = find(have, todo[i]->name)) || newer(todo[i]->version, h->version)) todo[j++] = todo[i];
	if (!(ntodo = j)) { puts("nothing to do"); return; }
	for (i = 0; i < ntodo; i++) { h = find(have, todo[i]->name); bytes += todo[i]->size; grow += disk(todo[i]) - disk(h); printf("  %s %s%s%s\n", todo[i]->name, h ? h->version : "", h ? " -> " : "", todo[i]->version); }
	for (k = 0; k < 2; k++) {	/* /usr/local is a disk of its own */
		for (n = k ? 0 : bytes, most = 0, i = 0; i < ntodo; i++) { h = find(have, todo[i]->name); n += part(todo[i], k) - part(h, k); if (!h && part(todo[i], k) > most) most = part(todo[i], k); }
		n += most; f = room_in(k ? P : L); if (f >= 0 && n > 0 && f < n) die("not enough room in %s: this needs %s, %s are free", k ? P : L, size(n), size(f));
	}
	ask(fmt("Download %s, %s %s on disk?", size(bytes), grow >= 0 ? "use" : "free", size(grow < 0 ? -grow : grow)));
	for (i = 0; i < ntodo; i++) { char *c = fmt("%s/%s", CACHE, todo[i]->file); fetch(todo[i]->file, c, todo[i]->sha, todo[i]->size); }
	for (i = 0; i < ntodo; i++) { char *c = fmt("%s/%s", CACHE, todo[i]->file); printf("%s %s\n", todo[i]->name, todo[i]->version); fflush(stdout); unpack(c); unlink(c); }
}
static Pkg *inst(const char *n) { Pkg *p = find(have, n); if (!p) die("%s is not installed", n); return p; }
static int has(const char *t, const char *w) { int n = strlen(w); for (; *t; t++) if (!strncasecmp(t, w, n)) return 1; return !n; }
static int byp(const void *a, const void *b) { return strcmp((*(Pkg **)a)->name, (*(Pkg **)b)->name); }
static int real(const char *f, char *out)	/* /usr/lib is a link to /usr/macppc/lib */
{
	char *u = fmt("%s", f), *s = strrchr(u, '/'), r[MAXPATHLEN + 1]; int ok;
	if (s) *s = 0; ok = realpath(s ? *u ? u : "/" : ".", r) != 0; if (ok) sprintf(out, "%.1000s/%.255s", r, s ? s + 1 : u);
	free(u); return ok;
}
static int is_tgz(const char *s) { int n = strlen(s); return n > 4 && !strcmp(s + n - 4, ".tgz"); }

int main(int argc, char **argv)
{
	char **a = get((argc + 1) * sizeof *a), *c, *s; int n = 0, i, k, left = 0; Pkg *p, *q;
	for (i = 1; i < argc; i++) if (!strcmp(argv[i], "-y")) yes = 1; else if (!strcmp(argv[i], "--anyway")) force = 1; else a[n++] = argv[i];
	a[n] = 0; c = n ? *a++ : "help"; if (n) n--;
	s = getenv("MIHARI_ROOT"); if (!s || !*s) s = "/usr"; if (strlen(s) > 500) die("MIHARI_ROOT is too long"); strcpy(P, s);
	sprintf(L, "%s/local", P); sprintf(DB, "%s/var/pkg", L); sprintf(CACHE, "%s/var/cache", L); sprintf(ORIG, "%s/var/original", L);
	umask(022); signal(SIGINT, stopped); signal(SIGTERM, stopped); signal(SIGHUP, stopped);
#define C(x) (!strcmp(c, x))
	if (C("install") || C("remove") || C("upgrade") || C("update")) {
		int fd; root(); s = fmt("%s/var", L); folders(s); s = fmt("%s/var/lock", L);
		if ((fd = open(s, O_RDWR | O_CREAT, 0644)) < 0) die("%s: %s", s, strerror(errno));
		fcntl(fd, F_SETFD, 1); if (flock(fd, LOCK_EX | LOCK_NB)) die("another mihari is running");
	}
	installed();
	if (C("update")) {
		for (index_(1), k = 0, p = idx; p; p = p->next) k++; printf("%d packages", k);
		for (k = 0, q = have; q; q = q->next) if ((p = find(idx, q->name)) && newer(p->version, q->version)) printf("%s%s", k++ ? " " : ", newer: ", q->name);
		puts("");
	} else if (C("search")) {
		Pkg **l = 0; for (index_(0), k = 0, p = idx; p; p = p->next) { l = more(l, (k + 1) * sizeof *l); l[k++] = p; }
		qsort(l, k, sizeof *l, byp);
		for (i = 0; i < k; i++) { int j, ok = 1; s = fmt("%s %s", l[i]->name, l[i]->about); for (j = 0; j < n; j++) ok &= has(s, a[j]); if (ok) printf("%s %-12s %-14s %s\n", find(have, l[i]->name) ? "*" : " ", l[i]->name, l[i]->version, l[i]->about); free(s); }
	} else if (C("install")) {
		if (!n) die("install what?");
		for (i = 0; i < n; i++) if (is_tgz(a[i])) { if (access(a[i], R_OK)) die("%s is not there", a[i]); s = strrchr(a[i], '/'); puts(s ? s + 1 : a[i]); fflush(stdout); unpack(a[i]); } else left++;
		if (left) { index_(0); if (left == 1 && n == 1 && !strcmp(*a, "all")) for (p = idx; p; p = p->next) plan(p->name, 0); else for (i = 0; i < n; i++) if (!is_tgz(a[i])) plan(a[i], 0); put(); }
	} else if (C("upgrade")) {
		index_(1);
		if (n) for (i = 0; i < n; i++) { q = inst(a[i]); if ((p = find(idx, q->name)) && newer(p->version, q->version)) plan(q->name, 0); }
		else for (q = have; q; q = q->next) if ((p = find(idx, q->name)) && newer(p->version, q->version)) plan(q->name, 0);
		put();
	} else if (C("remove")) {
		double b = 0; char *w;
		if (!n) die("remove what?");
		for (i = 0; i < n; i++) b += disk(inst(a[i]));
		if (!force) for (i = 0; i < n; i++) {
			for (w = 0, q = have; q; q = q->next) { int j, going = 0, dep = 0; for (j = 0; j < n; j++) going |= !strcmp(a[j], q->name); for (j = 0; q->needs && q->needs[j]; j++) dep |= !strcmp(q->needs[j], a[i]); if (dep && !going) w = w ? fmt("%s %s", w, q->name) : q->name; }
			if (w) die("%s still needs %s", w, a[i]);
			if (inst(a[i])->stays) die("%s has to stay, mihari needs it", a[i]);
		}
		for (w = a[0], i = 1; i < n; i++) w = fmt("%s %s", w, a[i]);
		ask(fmt("Remove %s, %s?", w, size(b)));
		for (i = 0; i < n; i++) { Pkg **e; p = inst(a[i]); drop(p, 0); s = fmt("%s/%s.json", DB, p->name); must(unlink(s), s); for (e = &have; *e != p; e = &(*e)->next) ; *e = p->next; printf("removed %s\n", p->name); }
		sync();
	} else if (C("list")) for (p = have; p; p = p->next) printf("%-12s %-14s %s\n", p->name, p->version, p->about);
	else if (C("info")) for (i = 0; i < n; i++) {
		if (!(p = find(have, a[i]))) { if (!idx) index_(0); if (!(p = find(idx, a[i]))) die("no package called %s", a[i]); }
		printf("%s %s%s\n%s\n%s\non disk %s", p->name, p->version, p->have ? " (installed)" : "", p->about, p->home, size(disk(p)));
		for (k = 0; p->needs && p->needs[k]; k++) printf("%s%s", k ? " " : ", needs ", p->needs[k]); puts("");
	} else if (C("files")) for (i = 0; i < n; i++) { p = inst(a[i]); files(p); for (k = 0; k < p->nf; k++) printf("%s/%s\n", P, p->f[k].name); }
	else if (C("owns")) for (i = 0; i < n; i++) {
		char w[1300], r[1300]; const char *who = "nobody", *b = strrchr(a[i], '/'); int bl; b = b ? b + 1 : a[i]; bl = strlen(b);
		if (real(a[i], w)) for (p = have; p; p = p->next) { files(p); for (k = 0; k < p->nf; k++) { int l = strlen(p->f[k].name); if (l > bl && p->f[k].name[l - bl - 1] == '/' && !strcmp(p->f[k].name + l - bl, b)) { s = path(p->f[k].name); if (real(s, r) && !strcmp(r, w)) { who = p->name; goto found; } free(s); } } }
found:		printf("%s: %s\n", a[i], who);
	} else if (C("check")) {
		int bad = 0;
		for (p = n ? inst(*a) : have, i = 0; p; p = n ? ++i < n ? inst(a[i]) : 0 : p->next) for (files(p), k = 0; k < p->nf; k++) { const char *w; s = path(p->f[k].name); w = !there(s) ? "missing" : !is(s, p->f[k].hash) ? "changed" : 0; if (w) { printf("%s: %s %s\n", p->name, s, w); bad++; } free(s); breathe(); }
		if (bad) printf("%d changed or missing\n", bad); else puts("everything is as it was"); return bad != 0;
	} else { fputs(help, stdout); return !(C("help") || C("-h") || C("--help")); }
	return 0;
}
