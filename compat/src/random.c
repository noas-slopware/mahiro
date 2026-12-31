/* arc4random for a system without a random device. The strength comes from the secret seed
 * file the SSH port already uses: first made on a machine with a real random source, read
 * and replaced by every run before any output. No seed means no random numbers: abort (getentropy: EIO).
 * root uses the SSH server's file, everybody else ~/.saner-seed (kit/newseed makes one).
 * With our kernel fixes there is a real /dev/urandom, which got that seed at the start: then only that is used. */
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static char SEED[1100];
typedef struct { uint32_t h[8]; unsigned char b[64]; uint32_t n; } S;
static const uint32_t K[64] = {
0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
#define R(x, n) ((x) >> (n) | (x) << (32 - (n)))
static void blk(S *s) {
	uint32_t w[64], v[8], a, b; int i;
	for (i = 0; i < 16; i++) w[i] = (uint32_t)s->b[4*i] << 24 | s->b[4*i+1] << 16 | s->b[4*i+2] << 8 | s->b[4*i+3];
	for (; i < 64; i++) w[i] = w[i-16] + w[i-7] + (R(w[i-15],7) ^ R(w[i-15],18) ^ w[i-15] >> 3) + (R(w[i-2],17) ^ R(w[i-2],19) ^ w[i-2] >> 10);
	memcpy(v, s->h, 32);
	for (i = 0; i < 64; i++) {
		a = v[7] + (R(v[4],6) ^ R(v[4],11) ^ R(v[4],25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
		b = (R(v[0],2) ^ R(v[0],13) ^ R(v[0],22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
		memmove(v + 1, v, 28); v[4] += a; v[0] = a + b;
	}
	for (i = 0; i < 8; i++) s->h[i] += v[i];
}
static void init(S *s) { static const uint32_t i[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 }; memcpy(s->h, i, 32); s->n = 0; }
static void add(S *s, const void *p, size_t n) { const unsigned char *q = p; while (n--) { s->b[s->n++ & 63] = *q++; if (!(s->n & 63)) blk(s); } }
static void fin(S *s, unsigned char *o) {
	uint32_t n = s->n; int i; unsigned char z = 0x80, l[8] = {0};
	add(s, &z, 1); z = 0; while ((s->n & 63) != 56) add(s, &z, 1);
	l[3] = n >> 29; l[4] = n >> 21; l[5] = n >> 13; l[6] = n >> 5; l[7] = n << 3; add(s, l, 8);
	for (i = 0; i < 32; i++) o[i] = s->h[i / 4] >> (24 - 8 * (i % 4));
}
void mt_sha256(const void *p, size_t n, unsigned char *o) { S s; init(&s); add(&s, p, n); fin(&s, o); }
static unsigned char key[32]; static uint32_t ctr; static pid_t who;
static const char *why;
static int die(const char *m) { why = m; return -1; }
/* does the running kernel have the fixes? read() on a closed descriptor gives the wrong error without them */
int mt_devrandom_kernel(void) { char c; int e = errno, fd = getdtablesize() - 1, r; while (fd > 2 && fcntl(fd, F_GETFD, 0) >= 0) fd--; r = read(fd, &c, 1) < 0 && errno == EBADF; errno = e; return r; }
int mt_devrandom(void *p, size_t n) {
	struct stat st; int fd, r;
	if (stat("/dev/urandom", &st) || !S_ISCHR(st.st_mode) || st.st_rdev != makedev(1, 4) || !mt_devrandom_kernel()) return -1;
	if ((fd = open("/dev/urandom", O_RDONLY)) < 0) return -1;
	r = read(fd, p, n); close(fd); return r == (int)n ? 0 : -1;
}
static int seed(void) {
	struct { unsigned char seed[32]; uint32_t tb[256]; struct rusage ru; struct timeval tv; pid_t pid; } m;
	struct stat st; unsigned char pool[32], next[41]; char tmp[1120]; int fd, i;
	if (!mt_devrandom(key, 32)) { ctr = 0; who = getpid(); return 0; }
	if (geteuid()) {
		struct passwd *pw = getpwuid(geteuid());
		if (!pw) { strcpy(SEED, "(no such user)"); return die("can't use"); }
		snprintf(SEED, sizeof SEED, "%.1000s/.saner-seed", pw->pw_dir);
	} else strcpy(SEED, "/etc/dropbear/seed");
	memset(&m, 0, sizeof m);
	fd = open(SEED, O_RDONLY);
	if (fd < 0 || fstat(fd, &st) || st.st_mode & 077 || st.st_uid != geteuid() || read(fd, m.seed, 32) != 32) { if (fd >= 0) close(fd); return die("can't use"); }
	close(fd);
	for (i = 0; i < 256; i++) { struct timeval z = { 0, 0 }; select(0, 0, 0, 0, &z); __asm__ volatile ("mftb %0" : "=r" (m.tb[i])); }
	getrusage(RUSAGE_SELF, &m.ru); gettimeofday(&m.tv, 0); m.pid = getpid();
	mt_sha256(&m, sizeof m, pool);
	memcpy(next, pool, 32); memcpy(next + 32, "next seed", 9); mt_sha256(next, 41, m.seed);
	snprintf(tmp, sizeof tmp, "%s.%d", SEED, (int)m.pid);
	unlink(tmp);
	fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (fd < 0 || write(fd, m.seed, 32) != 32 || fsync(fd) || close(fd) || rename(tmp, SEED)) { unlink(tmp); return die("can't replace"); }
	memcpy(next, pool, 32); memcpy(next + 32, "this run!", 9); mt_sha256(next, 41, key);
	explicit_bzero(&m, sizeof m); explicit_bzero(pool, 32); explicit_bzero(next, 41);
	ctr = 0; who = getpid(); return 0;
}
void arc4random_buf(void *p, size_t n) {
	unsigned char in[37], o[32], *q = p;
	if (who != getpid() && seed()) { fprintf(stderr, "no random numbers: %s %s\n", why, SEED); abort(); }
	while (n) {
		size_t k = n < 32 ? n : 32;
		memcpy(in, key, 32); memcpy(in + 32, &ctr, 4); in[36] = 1; ctr++; mt_sha256(in, 37, o);
		memcpy(q, o, k); q += k; n -= k;
	}
	/* move the key on, so an old state can't be worked out from a later one */
	in[36] = 2; mt_sha256(in, 37, key); explicit_bzero(in, 37); explicit_bzero(o, 32);
}
unsigned arc4random(void) { unsigned r; arc4random_buf(&r, sizeof r); return r; }
unsigned arc4random_uniform(unsigned n) { unsigned r, m = n < 2 ? 0 : -n % n; if (n < 2) return 0; do r = arc4random(); while (r < m); return r % n; }
int getentropy(void *p, size_t n) { if (who != getpid() && seed()) { errno = EIO; return -1; } arc4random_buf(p, n); return 0; }
ssize_t getrandom(void *p, size_t n, unsigned flags) { return getentropy(p, n) ? -1 : (ssize_t)n; }
