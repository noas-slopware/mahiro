/* same output expected on MachTen and on a modern Linux (host: cc -funsigned-char no; run both, diff) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <wchar.h>
#include <wctype.h>
#include <locale.h>
#include <time.h>
#include <limits.h>
#include <math.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <getopt.h>
#include <netdb.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <search.h>
#include <libgen.h>
static int cmp(const void *a, const void *b) { return strcmp(a, b); }
int main(int argc, char **argv) {
	char b[200], *p, *q; wchar_t w[50]; int i, n; struct tm tm; time_t t; FILE *f; size_t z = 0; int fd[2]; struct pollfd pf[2]; void *root = 0; struct addrinfo h = {0}, *r;
	double d[] = { 0, -0.0, 1, 1.0/3, 1e100, 1e-300, 123456789.125, 0.1, 5e-324, 1.7976931348623157e308, 2.5, 1.0/0.0, -1.0/0.0 };
	printf("%lld %llu %zu %zd %jd %td %hhd %hd\n", LLONG_MIN, ULLONG_MAX, (size_t)77, (ssize_t)-5, (intmax_t)-9, &b[7] - b, 300, 70000);
	printf("[%5d][%-5d][%05d][%+d][% d][%x][%#X][%o][%#o][%.3d][%5.3d][%c][%s][%.3s][%10.3s][%-8s][%*d][%%][%-*d]\n", 42, 42, 42, 42, 42, 255, 255, 8, 8, 5, 5, 'x', "str", "abcdef", "abcdef", "ab", 7, 1, 7, 1);
	printf("[%2$s %1$s]\n", "world", "hello"); printf("%" PRIx64 " %" PRIu32 " %#llx\n", UINT64_C(0xdeadbeefcafe), 4000000000U, 0x123456789abcdefULL);
	for (i = 0; i < (int)(sizeof d / sizeof *d); i++) printf("%f|%.0f|%e|%g|%.17g|%10.2f|%G\n", d[i], d[i], d[i], d[i], d[i], d[i], d[i]);
	n = snprintf(b, 5, "%s", "truncated"); printf("%d %s\n", n, b); asprintf(&p, "%d-%s", 5, "as"); puts(p); free(p);
	setlocale(LC_ALL, ""); printf("mb %d\n", MB_CUR_MAX > 1);
	n = mbstowcs(w, "한국어 G4 é 日本 🎀", 50); printf("%d:", n); for (i = 0; i < n; i++) printf(" %x/%d/%d%d%d", (unsigned)w[i], wcwidth(w[i]), !!iswalpha(w[i]), !!iswprint(w[i]), !!iswspace(w[i])); puts("");
	n = wcstombs(b, w, sizeof b); printf("%d %s %x %x\n", n, b, towupper(0xe9), towlower(0x410)); printf("%ls|%lc|%.4ls\n", w, w[1], w);
	n = mbtowc(w, "\xff\xfe", 2); printf("%d\n", n);
	memset(&tm, 0, sizeof tm); p = strptime("2026-12-30 17:05:09", "%Y-%m-%d %H:%M:%S", &tm); t = timegm(&tm); printf("%ld %d %s\n", (long)t, tm.tm_wday, *p ? "rest" : "all"); gmtime_r(&t, &tm); strftime(b, 99, "%a %b %d %Y %j", &tm); puts(b);
	strcpy(b, "a,b;c"); p = strtok_r(b, ",;", &q); while (p) { printf("<%s>", p); p = strtok_r(0, ",;", &q); } printf(" %s %s %s\n", strcasestr("Hello World", "WORLD"), (char *)memmem("xxabcxx", 7, "abc", 3), strndup("abcdef", 3));
	printf("%g %g %ld %g %g %g\n", round(2.5), trunc(-2.7), lrint(3.6), fmin(1, 2), fmax(1, 2), scalbn(1, 10));
	f = fopen("ct.tmp", "w+"); fputs("line one\nsecond\nno newline", f); rewind(f); p = 0; while ((n = getline(&p, &z, f)) > 0) printf("%d", n); fseeko(f, -5, SEEK_END); printf(" %ld ", (long)ftello(f)); fgets(b, 9, f); puts(b); pwrite(fileno(f), "LINE", 4, 0); pread(fileno(f), b, 8, 0); b[8] = 0; puts(b); fclose(f); unlink("ct.tmp");
	pipe(fd); pf[0].fd = fd[0]; pf[0].events = POLLIN; pf[1].fd = fd[1]; pf[1].events = POLLOUT; printf("poll %d", poll(pf, 1, 10)); printf(" %d", poll(pf, 2, 10)); write(fd[1], "x", 1); n = poll(pf, 1, 1000); printf(" %d %d\n", n, pf[0].revents);
	h.ai_socktype = SOCK_STREAM; h.ai_family = AF_INET; n = getaddrinfo("127.0.0.1", "80", &h, &r); printf("gai %d %d ", n, ntohs(((struct sockaddr_in *)r->ai_addr)->sin_port)); getnameinfo(r->ai_addr, r->ai_addrlen, b, 99, 0, 0, NI_NUMERICHOST); puts(b);
	inet_pton(AF_INET, "10.1.2.3", &i); puts(inet_ntop(AF_INET, &i, b, 99)); tsearch("b", &root, cmp); tsearch("a", &root, cmp); printf("%s %s\n", tfind("a", &root, cmp) ? "found" : "no", tfind("c", &root, cmp) ? "found" : "no");
	strcpy(b, "/usr/lib/x.c"); printf("%s ", basename(b)); puts(dirname(b)); printf("%" PRIdMAX " %llx\n", strtoimax("-9223372036854775807", 0, 10), strtoull("ffffffffffffffff", 0, 16));
	{ static struct option lo[] = { { "alpha", 0, 0, 'a' }, { "beta", 1, 0, 'b' }, { 0 } }; char *av[] = { "x", "file", "--beta=7", "-a", "--alp", "z", 0 }; while ((n = getopt_long(6, av, "ab:", lo, 0)) != -1) printf("%c%s ", n, optarg && n == 'b' ? optarg : ""); printf("%d %s\n", optind, av[optind]); }
	{ unsigned long long a = 0; intmax_t j = 0; long long q = 0; signed char h[2] = {7, 7}; char s[9]; double x = 0; float y = 0; long double L = 0; wchar_t v[9]; unsigned hx; long l; short sh;
	n = sscanf("1828 12345678901 77 5 -9876543210", "%llu %jd %zu %hhd %lld", &a, &j, &z, h, &q); printf("%d %llu %jd %zu %d %d %lld\n", n, a, j, z, h[0], h[1], q);
	n = sscanf("ab,cd 0x1f 1.5 2.5 3.25e1x", "%[a-z],%s %i %lf %f %Lf%n", s, s + 4, &i, &x, &y, &L, &n); printf("%s %s %d %g %g %g %d\n", s, s + 4, i, x, y, (double)L, n);
	n = sscanf("hello 12345 -7 0777", "%ms %2d%3x %hd %li", &p, &i, &hx, &sh, &l); printf("%d %s %d %x %d %ld\n", n, p, i, hx, sh, l); free(p);
	printf("%d %d %d %d %d", sscanf("", "%d", &i), sscanf("x", "%d", &i), sscanf("5 x", "%d %d", &i, &n), sscanf("  ", " %c", b), sscanf("50% off", "%d%% %3c", &i, b)); printf(" %.3s\n", b);
	n = sscanf("inf nan 0x1p4 -.5e-2 a]b-", "%lf %f %lf %lf %[]a]%[^-]%*c", &x, &y, d, d + 1, s, s + 4); printf("%d %g %d %g %g %s %s\n", n, x, y != y, d[0], d[1], s, s + 4);
	n = sscanf("한국 é", "%ls %lc", v, v + 5); printf("%d %x %x %x %x\n", n, (unsigned)v[0], (unsigned)v[1], (unsigned)v[2], (unsigned)v[5]);
	f = fopen("ct.tmp", "w+"); fputs("7 8:9\nrest", f); rewind(f); n = fscanf(f, "%d%d:%lld", &i, &fd[0], &a); fgets(b, 9, f); fgets(b, 9, f); printf("%d %d %d %llu %s\n", n, i, fd[0], a, b); fclose(f); unlink("ct.tmp"); }
	{ static const char *const t[] = { "0.1", "1e400", "4.9406564584124654e-324", "123456789012345678901234567890", "0x1.8p3", "-inf", "infinityx", "nan", ".", "1e", "2.2250738585072011e-308", "9007199254740993", " +7.5z" }; for (i = 0; i < 13; i++) { double x = strtod(t[i], &p); printf("%.17g %d,", x, (int)(p - t[i])); } printf("%.9g\n", strtof("16777217.5", 0)); }
	return 0;
}
