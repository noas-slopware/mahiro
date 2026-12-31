/* macfile: the Mac side of files. Copied from another machine a file has no type, no creator and no resource fork, so Mac OS doesn't
   know what to open it with. This gives them back, and packs and unpacks the formats that carry them.
   The StuffIt part is unstuff.c (LGPL 2.1 or later), which ports The Unarchiver's decoders. */
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <sys/time.h>

static void die(const char *f, ...)
{
	va_list a; va_start(a, f); fflush(stdout); fputs("macfile: ", stderr); vfprintf(stderr, f, a); fputc('\n', stderr); exit(1);
}
/* no memory protection on this machine: a null pointer has to stop here */
static void *need(void *p, size_t n) { if (!p && n) die("not enough memory for %lu bytes", (unsigned long)n); return p; }
static void *xmalloc(size_t n) { return need(malloc(n ? n : 1), n); }
static void *xcalloc(size_t n, size_t s) { return need(calloc(n ? n : 1, s), n * s); }
static void *xrealloc(void *p, size_t n) { return need(realloc(p, n ? n : 1), n); }
static char *xstrdup(const char *s) { return strcpy(xmalloc(strlen(s) + 1), s); }
#define malloc xmalloc
#define calloc xcalloc
#define realloc xrealloc
#undef strdup
#define strdup xstrdup
static char *mac_name(const uint8_t *s, int n);
#include "unstuff.c"
#include <sys/mac_stat.h>
extern int chfndr(const char *, struct mac_stat *);

#define FOUR(s) ((uint32_t)(s)[0] << 24 | (s)[1] << 16 | (s)[2] << 8 | (s)[3])
#define EPOCH 2082844800u	/* 1904 to 1970 */
#define MAXFORK 0x20000000u
typedef struct {
	char name[256];			/* as MachTen spells it */
	uint8_t info[32];		/* FInfo, FXInfo */
	uint8_t *data, *rsrc; uint32_t dlen, rlen;
	uint32_t made, changed;		/* Mac dates, 0: not known */
} File;
static int force, bad;

static void put32(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void put16(uint8_t *p, unsigned v) { p[0] = v >> 8; p[1] = v; }
static void oops(const char *f, ...)
{
	va_list a; va_start(a, f); fflush(stdout); fputs("macfile: ", stderr); vfprintf(stderr, f, a); fputc('\n', stderr); va_end(a); bad = 1;
}

/* A Mac name the way MachTen writes it: % and two digits for everything a Unix name can't have */
static char *mac_name(const uint8_t *s, int n)
{
	char *o = xmalloc(n * 3 + 4), *p = o;
	for (int i = 0; i < n; i++)
		if (s[i] < 32 || s[i] > 126 || s[i] == '/' || s[i] == '%' || s[i] == ':') p += sprintf(p, "%%%02x", s[i] == ':' ? '/' : s[i]); else *p++ = s[i];
	*p = 0;
	if (!*o) strcpy(o, "_"); else if (*o == '.' && (!o[1] || (o[1] == '.' && !o[2]))) *o = '_';
	return o;
}
/* and back, for a header */
static int unix_name(const char *f, uint8_t *o, int max)
{
	const char *s = strrchr(f, '/'); int n = 0; unsigned x; s = s ? s + 1 : f;
	for (; *s && n < max; s++) if (*s == '%' && sscanf(s + 1, "%2x", &x) == 1 && x) { o[n++] = x; s += 2; } else o[n++] = *s == ':' ? '/' : *s;
	return n;
}
/* Mac dates are local time */
static time_t unixdate(uint32_t m) { time_t t = (time_t)(m - EPOCH); struct tm b = *gmtime(&t); b.tm_isdst = -1; return mktime(&b); }
static uint32_t macdate(time_t t) { struct tm b = *localtime(&t); return (uint32_t)t + (uint32_t)b.tm_gmtoff + EPOCH; }

static uint8_t *fork_of(const char *f, int cmd, uint32_t want)
{
	int fd = open(f, O_RDONLY), r; uint32_t n = 0; uint8_t *b = xmalloc((size_t)want + 1);
	if (fd < 0 || fcntl(fd, cmd, 1) < 0) die("%s: %s", f, strerror(errno));
	while (n < want && (r = read(fd, b + n, want - n)) > 0) n += r;
	close(fd); if (n != want) die("%s: read %lu of %lu bytes", f, (unsigned long)n, (unsigned long)want);
	return b;
}
static bool get_info(const char *f, struct mac_stat *m)
{
	if (mac_stat(f, m)) { oops("%s: %s", f, strerror(errno)); return false; }
	if (!S_ISREG(m->st_unix.st_mode)) { oops("%s: not a file", f); return false; }
	return true;
}
static bool load(const char *f, File *o)
{
	struct mac_stat m; memset(o, 0, sizeof *o);
	if (!get_info(f, &m)) return false;
	/* a file without a resource fork says 286 bytes, an empty map that the kernel makes up */
	o->dlen = m.st_dsize; o->rlen = m.st_rsize;
	if (o->dlen > MAXFORK || o->rlen > MAXFORK) { oops("%s: too big", f); return false; }
	o->data = fork_of(f, F_RAW_DATAIO, o->dlen);
	if (o->rlen && !(o->rlen == 286)) o->rsrc = fork_of(f, F_RAW_RSRCIO, o->rlen);
	else if (o->rlen) {
		int fd = open(f, O_RDONLY), r = -1; o->rsrc = xmalloc(286);
		if (fd >= 0 && fcntl(fd, F_RAW_RSRCIO, 1) >= 0) r = read(fd, o->rsrc, 286);
		if (fd >= 0) close(fd);
		if (r != 286 || (be32(o->rsrc + 8) == 0 && be16(o->rsrc + 284) == 0xffff)) o->rlen = 0;  /* no data, no types */
	}
	memcpy(o->info, &m.st_FndrInfo, 16); memcpy(o->info + 16, &m.st_XFndrInfo, 16);
	if (!m.st_name[0] && m.st_mac_creator == FOUR("MUMM")) put32(o->info, FOUR("BINA"));
	int n = unix_name(f, (uint8_t *)o->name, 63); o->name[n] = 0;
	o->made = o->changed = macdate(m.st_unix.st_mtime);
	return true;
}
static void drop(File *f) { free(f->data); free(f->rsrc); f->data = f->rsrc = 0; }

/* The kernel makes both forks out of an AppleSingle stream. The header has to come in one write and not be too small (94 bytes were),
   so this is the layout MachTen has itself */
static bool store(const char *to, const File *f, bool replace)
{
	uint8_t h[512]; char tmp[1100]; const char *s = strrchr(to, '/'); struct mac_stat m; struct stat st; int fd, dir = s ? s - to + 1 : 0;
	if (strlen(to) > 1000) { oops("%s: name too long", to); return false; }
	if (!replace && !force && !lstat(to, &st)) { oops("%s is already there, -f replaces it", to); return false; }
	bool old = !stat(to, &st); int mode = old ? st.st_mode & 0777 : 0666;
	sprintf(tmp, "%.*s.macfile%d", dir, to, (int)getpid());
	memset(h, 0, sizeof h); put32(h, 0x51600); put32(h + 4, 0x20000); put16(h + 24, 4);
	const uint32_t part[4][3] = { { 9, 146, 32 }, { 3, 178, 2 }, { 2, 512, f->rlen }, { 1, 512 + f->rlen, f->dlen } };
	for (int i = 0; i < 12; i++) put32(h + 26 + 4 * i, part[i / 3][i % 3]);
	memcpy(h + 146, f->info, 16);  /* the rest is MachTen's: owner and mode */
	unlink(tmp);
	errno = 0;
	if ((fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, mode)) < 0) { oops("%s: %s", to, strerror(errno)); return false; }
	bool ok = write(fd, h, sizeof h) == sizeof h && (!f->rlen || write(fd, f->rsrc, f->rlen) == (ssize_t)f->rlen) && (!f->dlen || write(fd, f->data, f->dlen) == (ssize_t)f->dlen);
	if (close(fd)) ok = false;
	memset(&m, 0, sizeof m); if (ok) ok = !mac_stat(tmp, &m);
	if (ok && m.st_name[0]) {  /* the kernel remembers the type of a new file for 15 seconds, but doesn't always write it to the disk. This does */
		memcpy(&m.st_FndrInfo, f->info, 16); ok = !chfndr(tmp, &m) && !mac_stat(tmp, &m) && !memcmp(&m.st_FndrInfo, f->info, 8);
	}
	ok = ok && (uint32_t)m.st_dsize == f->dlen && (f->rlen ? (uint32_t)m.st_rsize == f->rlen : m.st_rsize == 0 || m.st_rsize == 286);
	if (old) { chown(tmp, st.st_uid, st.st_gid); chmod(tmp, mode); }
	if (!ok || rename(tmp, to)) { oops("%s: could not write it%s%s", to, errno ? ": " : "", errno ? strerror(errno) : ""); unlink(tmp); return false; }
	if (f->changed) { struct timeval t[2] = {{ 0 }}; t[0].tv_sec = t[1].tv_sec = unixdate(f->changed); utimes(to, t); }
	return true;
}

/* what a file is, by looking into it */
static const struct { const char *type, *creator, *about; } kinds[] = {
	{ "SIT!", "SITx", "StuffIt archive" }, { "SITD", "SITx", "StuffIt 2 to 4 archive" }, { "SIT5", "SITx", "StuffIt 5 archive" }, { "SITX", "SITx", "StuffIt X archive" },
	{ "TEXT", "SITx", "BinHex" }, { "BINA", "SITx", "MacBinary" }, { "PACT", "SITx", "Compact Pro archive" }, { "ZIP ", "SITx", "zip archive" },
	{ "Gzip", "SITx", "gzip" }, { "ZIVU", "SITx", "compress" }, { "Bzp2", "SITx", "bzip2" }, { "TARF", "SITx", "tar archive" },
	{ "dImg", "ddsk", "Disk Copy 4.2 image" }, { "PDF ", "CARO", "PDF" }, { "GIFf", "ogle", "GIF" }, { "JPEG", "ogle", "JPEG" }, { "PNGf", "ogle", "PNG" },
	{ "TIFF", "ogle", "TIFF" }, { "8BPS", "ogle", "Photoshop" }, { "BMPf", "ogle", "BMP" }, { "MooV", "TVOD", "QuickTime movie" }, { "MPG3", "TVOD", "MP3" }, { "AIFF", "TVOD", "AIFF" },
	{ "WAVE", "TVOD", "WAV" }, { "Midi", "TVOD", "MIDI" }, { "TEXT", "ttxt", "text" } };
enum { SIT1, SITD, SIT5, SITX, HQX, MACBIN, CPT, ZIP, GZ, ZZ, BZ, TARX, DC42, PDF, GIF, JPG, PNG, TIF, PSD, BMP, MOV, MP3, AIF, WAV, MID, TXT, NONE = -1 };

static unsigned ccitt(unsigned c, const uint8_t *p, size_t n) { while (n--) { c ^= *p++ << 8; for (int k = 0; k < 8; k++) c = (c & 0x8000 ? c << 1 ^ 0x1021 : c << 1) & 0xffff; } return c; }
static bool is_macbinary(const uint8_t *d, size_t n)
{
	if (n < 128 || d[0] || d[74] || !d[1] || d[1] > 63) return false;
	uint32_t dl = be32(d + 83), rl = be32(d + 87); uint64_t need = 128 + (((uint64_t)be16(d + 120) + 127) & ~127ull) + (((uint64_t)dl + 127) & ~127ull) + rl;
	if (dl > MAXFORK || rl > MAXFORK || need > n) return false;
	if (ccitt(0, d, 124) == be16(d + 124)) return true;
	if (d[82] || !(dl | rl)) return false;  /* MacBinary I has no checksum */
	for (int i = 99; i < 128; i++) if (d[i]) return false;
	for (int i = 0; i < d[1]; i++) if (d[2 + i] < 32) return false;
	return true;
}
static const uint8_t *find_hqx(const uint8_t *d, size_t n)
{
	static const char w[] = "(This file must be converted with BinHex"; size_t k = sizeof w - 1, top = n < 65536 ? n : 65536;
	for (size_t i = 0; i + k <= top; i++) if (d[i] == '(' && !memcmp(d + i, w, k)) return d + i + k;
	return 0;
}
static int kind_of(const uint8_t *d, size_t n, const char *name)
{
	const char *x = strrchr(name, '.'); x = x ? x + 1 : "";
#define IS(at, s) (n >= (at) + sizeof(s) - 1 && !memcmp(d + (at), s, sizeof(s) - 1))
	if (IS(10, "rLau") && (IS(0, "SIT!") || IS(0, "ST"))) return n > 14 && d[14] > 1 ? SITD : SIT1;
	if (IS(0, "StuffIt (c)1997-")) return SIT5;
	if (IS(0, "StuffIt!") || IS(0, "StuffIt?")) return SITX;
	if (find_hqx(d, n)) return HQX;
	if (IS(0, "PK\3\4") || IS(0, "PK\5\6")) return ZIP;
	if (IS(0, "\x1f\x8b\x08")) return GZ;
	if (IS(0, "\x1f\x9d")) return ZZ;
	if (IS(0, "BZh")) return BZ;
	if (IS(257, "ustar")) return TARX;
	if (IS(0, "%PDF-")) return PDF;
	if (IS(0, "GIF87a") || IS(0, "GIF89a")) return GIF;
	if (IS(0, "\xff\xd8\xff")) return JPG;
	if (IS(0, "\x89PNG\r\n")) return PNG;
	if (IS(0, "MM\0*") || IS(0, "II*\0")) return TIF;
	if (IS(0, "8BPS")) return PSD;
	if (IS(0, "BM") && !strcasecmp(x, "bmp")) return BMP;
	if (IS(4, "moov") || IS(4, "mdat") || IS(4, "ftyp")) return MOV;
	if (IS(0, "FORM") && (IS(8, "AIFF") || IS(8, "AIFC"))) return AIF;
	if (IS(0, "RIFF") && IS(8, "WAVE")) return WAV;
	if (IS(0, "MThd")) return MID;
	if (IS(0, "ID3") || (n > 1 && d[0] == 0xff && (d[1] & 0xe6) == 0xe2 && !strcasecmp(x, "mp3"))) return MP3;
	if (n >= 84 && d[0] < 64 && d[82] == 1 && d[83] == 0 && (uint64_t)be32(d + 64) + be32(d + 68) + 84 == n) return DC42;
	if (is_macbinary(d, n)) return MACBIN;
	if (n > 8 && d[0] == 1 && !strcasecmp(x, "cpt")) return CPT;
	if (!n) return NONE;
	for (size_t i = 0; i < n && i < 4096; i++) if (d[i] < 32 && !strchr("\t\n\r\f\b\033", d[i])) return NONE;
	for (size_t i = 0; i < n && i < 4096; i++) if (!d[i] || d[i] == 127) return NONE;
	return TXT;
#undef IS
}

static void show_type(const uint8_t *p, char *o) { for (int i = 0; i < 4; i++) o[i] = p[i] >= 32 && p[i] < 127 ? p[i] : '?'; o[4] = 0; }
static void line(const char *name, const uint8_t *info, uint32_t dl, uint32_t rl, const char *about)
{
	char t[5], c[5]; show_type(info, t); show_type(info + 4, c);
	printf("%s %s %10lu %10lu  %s%s%s%s\n", t, c, (unsigned long)dl, (unsigned long)rl, name, about ? "  (" : "", about ? about : "", about ? ")" : "");
}

/* ---- unpacking. Every function takes a whole file in memory */
static bool hqx_open(const uint8_t *d, size_t n, File *o)
{
	static const char abc[] = "!\"#$%&'()*+,-012345689@ABCDEFGHIJKLMNPQRSTUVXYZ[`abcdefhijklmpqr"; int8_t val[256]; const uint8_t *p = find_hqx(d, n), *e = d + n;
	memset(val, -1, sizeof val); for (int i = 0; i < 64; i++) val[(uint8_t)abc[i]] = i;
	while (p < e && *p != '\r' && *p != '\n') p++;
	while (p < e && *p != ':') p++;
	if (p++ >= e) { oops("BinHex: nothing after the first line"); return false; }
	/* six bits a character, then 0x90 n repeats the byte before */
	size_t cap = (size_t)(e - p) + 256, k = 0; uint8_t *b = xmalloc(cap); uint32_t acc = 0; int bits = 0, last = 0, run = 0; bool end = false;
	for (; p < e && !end; p++) {
		if (*p == ':') { end = true; break; }
		if (*p == '\r' || *p == '\n' || *p == ' ' || *p == '\t') continue;
		if (val[*p] < 0) { oops("BinHex: a character that doesn't belong there, at %lu", (unsigned long)(p - d)); free(b); return false; }
		acc = acc << 6 | val[*p]; bits += 6; if (bits < 8) continue;
		bits -= 8; int c = acc >> bits & 255;
		if (k + 256 > cap) { if (cap > MAXFORK) die("BinHex: too big"); b = xrealloc(b, cap *= 2); }
		if (run) { run = 0; if (!c) b[k++] = last = 0x90; else while (--c > 0) b[k++] = last; }
		else if (c == 0x90) run = 1; else b[k++] = last = c;
	}
	bool ok = false; size_t h = k ? 1 + b[0] : 0;
	memset(o, 0, sizeof *o);
	if (!k || !b[0] || b[0] > 63 || h + 21 > k) oops("BinHex: broken header");
	else if (ccitt(0, b, h + 19) != be16(b + h + 19)) oops("BinHex: broken header (checksum)");
	else {
		const uint8_t *q = b + h + 1; uint32_t dl = be32(q + 10), rl = be32(q + 14); uint64_t all = (uint64_t)h + 21 + dl + 2 + rl + 2;
		if (dl > MAXFORK || rl > MAXFORK || all > k) oops("BinHex: the end is missing%s", end ? "" : " (no closing colon)");
		else {
			char *nm = mac_name(b + 1, b[0]); strcpy(o->name, nm); free(nm); memcpy(o->info, q, 10);
			q = b + h + 21; o->dlen = dl; o->data = xmalloc(dl); memcpy(o->data, q, dl); ok = ccitt(0, q, dl) == be16(q + dl);
			q += dl + 2; o->rlen = rl; o->rsrc = xmalloc(rl); memcpy(o->rsrc, q, rl); ok = ok && ccitt(0, q, rl) == be16(q + rl);
			if (!ok) { oops("BinHex: %s is damaged (checksum)", o->name); drop(o); }
		}
	}
	free(b); return ok;
}
static bool bin_open(const uint8_t *d, size_t n, File *o)
{
	memset(o, 0, sizeof *o); if (!is_macbinary(d, n)) { oops("not MacBinary"); return false; }
	char *nm = mac_name(d + 2, d[1]); strcpy(o->name, nm); free(nm);
	memcpy(o->info, d + 65, 8); o->info[8] = d[73]; if (ccitt(0, d, 124) == be16(d + 124)) o->info[9] = d[101];
	size_t at = 128 + ((be16(d + 120) + 127u) & ~127u); o->dlen = be32(d + 83); o->rlen = be32(d + 87); o->made = be32(d + 91); o->changed = be32(d + 95);
	o->data = xmalloc(o->dlen); memcpy(o->data, d + at, o->dlen); at += (o->dlen + 127) & ~127u; o->rsrc = xmalloc(o->rlen); memcpy(o->rsrc, d + at, o->rlen);
	return true;
}
static bool as_open(const uint8_t *d, size_t n, File *o)
{
	if (n < 26) return false;
	int k = be16(d + 24); if (k > 32 || 26 + 12 * (size_t)k > n) { oops("AppleSingle: broken header"); return false; }
	for (int i = 0; i < k; i++) {
		const uint8_t *e = d + 26 + 12 * i; uint32_t id = be32(e), at = be32(e + 4), l = be32(e + 8);
		if ((uint64_t)at + l > n) { oops("AppleSingle: the end is missing"); return false; }
		if (id == 1) { free(o->data); o->data = xmalloc(l); memcpy(o->data, d + at, o->dlen = l); }
		if (id == 2) { free(o->rsrc); o->rsrc = xmalloc(l); memcpy(o->rsrc, d + at, o->rlen = l); }
		if (id == 3 && l && l < 64) { char *nm = mac_name(d + at, l); strcpy(o->name, nm); free(nm); }
		if (id == 9 && l >= 10) memcpy(o->info, d + at, l < 16 ? l : 16);
		if (id == 8 && l >= 8) { time_t t = (int32_t)be32(d + at + 4) + 946684800; if (be32(d + at + 4) != 0x80000000u) o->changed = macdate(t); }
	}
	return true;
}

/* Mac disks have 31 characters; keep the ending */
static char *place(const char *dir, const char *path)
{
	char *r = xmalloc(strlen(dir) + strlen(path) + 2); sprintf(r, "%s%s%s", strcmp(dir, ".") ? dir : "", strcmp(dir, ".") ? "/" : "", path); return r;
}
static bool put(const char *dir, const char *name, File *f, bool list)
{
	/* where it was in a window of another Mac, and "the Finder has seen it", mean nothing here */
	uint16_t fl = be16(f->info + 8) & ~0x0101; put16(f->info + 8, fl); memset(f->info + 10, 0, 6);
	if (!list) { char *to = place(dir, name); bool ok = store(to, f, false); free(to); if (!ok) return false; }
	line(name, f->info, f->dlen, f->rlen, 0); return true;
}
static void unpack(const uint8_t *d, size_t n, const char *name, const char *dir, bool list, int depth);
static void got(File *f, const char *dir, bool list, int depth)
{
	int k = depth < 4 ? kind_of(f->data, f->dlen, f->name) : NONE;
	if (memcmp(f->info, "APPL", 4) && (k == SIT1 || k == SITD || k == SIT5 || k == HQX || k == MACBIN)) unpack(f->data, f->dlen, f->name, dir, list, depth + 1);
	else put(dir, f->name, f, list);
	drop(f);
}
static void sit(const uint8_t *d, size_t n, const char *name, const char *dir, bool list)
{
	EntryList l = { 0 }; int nfork = 0; init_crc_tables();
	int r = !memcmp(d, "StuffIt (", 9) ? parse_sit5(d, n, &l) : parse_classic(d, n, &l);
	if (r < 0) { oops("%s: broken archive", name); return; }
	if (!l.n) { oops("%s: nothing in it", name); return; }
	for (int i = 0; i < l.n; i++) {
		Entry *e = &l.v[i]; char *to = place(dir, e->path);
		if (e->isdir) {
			if (list) printf("                                %s/\n", e->path); else if (mkdir_p(to) < 0) oops("%s: %s", to, strerror(errno));
			free(to); continue;
		}
		File f; bool b1 = false, b2 = false; memset(&f, 0, sizeof f); put32(f.info, e->type); put32(f.info + 4, e->creator); put16(f.info + 8, e->finderflags);
		f.dlen = e->data.len; f.rlen = e->rsrc.len; f.made = e->cdate; f.changed = e->mdate;
		if (list) { line(e->path, f.info, f.dlen, f.rlen, e->data.encrypted || e->rsrc.encrypted ? "encrypted" : 0); free(to); continue; }
		fflush(stdout);
		if (f.dlen && !(f.data = extract_fork(d, n, &e->data, e->path, &b1))) nfork++, b1 = true;
		if (!b1 && f.rlen && !(f.rsrc = extract_fork(d, n, &e->rsrc, e->path, &b2))) nfork++, b2 = true;
		if (b1 || b2) oops("%s: damaged or not supported, left out", e->path);
		else {
			char *s = strrchr(to, '/'); if (s && s != to) { *s = 0; mkdir_p(to); }
			put(dir, e->path, &f, false);
		}
		drop(&f); free(to);
	}
	if (r) oops("%s: damaged, there was more in it", name);
}
static void unpack(const uint8_t *d, size_t n, const char *name, const char *dir, bool list, int depth)
{
	File f; int k = kind_of(d, n, name);
	switch (k) {
	case SIT1: case SITD: case SIT5:
		if (n < 100) { oops("%s: broken archive", name); return; }
		sit(d, n, name, dir, list); return;
	case HQX: if (hqx_open(d, n, &f)) got(&f, dir, list, depth); return;
	case MACBIN: if (bin_open(d, n, &f)) got(&f, dir, list, depth); return;
	}
	oops("%s: %s%s", name, k == NONE ? "don't know this kind of file" : kinds[k].about, k == NONE ? "" : ", can't unpack that");
}

/* ---- packing */
static void hqx_write(FILE *o, const File *f, const uint8_t *name, int n)
{
	static const char abc[] = "!\"#$%&'()*+,-012345689@ABCDEFGHIJKLMNPQRSTUVXYZ[`abcdefhijklmpqr";
	uint8_t h[96]; h[0] = n; memcpy(h + 1, name, n); uint8_t *q = h + 1 + n; *q++ = 0; memcpy(q, f->info, 8); put16(q + 8, be16(f->info + 8) & ~0x0101); put32(q + 10, f->dlen); put32(q + 14, f->rlen); put16(q + 18, ccitt(0, h, n + 20));
	uint8_t c1[2], c2[2]; put16(c1, ccitt(0, f->data, f->dlen)); put16(c2, ccitt(0, f->rsrc, f->rlen));
	const struct { const uint8_t *p; size_t n; } part[] = { { h, n + 22 }, { f->data, f->dlen }, { c1, 2 }, { f->rsrc, f->rlen }, { c2, 2 } };
	uint32_t acc = 0; int bits = 0, col = 1; fputs("(This file must be converted with BinHex 4.0)\r\r:", o);
#define SIX(v) do { if (col == 64) { fputc('\r', o); col = 0; } fputc(abc[(v) & 63], o); col++; } while (0)
#define OUT(v) do { acc = acc << 8 | (uint8_t)(v); bits += 8; while (bits >= 6) { bits -= 6; SIX(acc >> bits); } } while (0)
	int last = -1, run = 0;
	for (int k = 0; k <= 5; k++) for (size_t i = 0; i < (k < 5 ? part[k].n : 1); i++) {
		int c = k < 5 ? part[k].p[i] : -1;
		if (c == last && run < 255) { run++; continue; }
		if (last >= 0) {
			if (run > 3 || (last == 0x90 && run > 2)) { OUT(last); if (last == 0x90) OUT(0); OUT(0x90); OUT(run); } else while (run--) { OUT(last); if (last == 0x90) OUT(0); }
		}
		last = c; run = 1;
	}
	if (bits) SIX(acc << (6 - bits));
	if (col == 64) fputc('\r', o);
	fputs(":\r", o);
}
static void bin_write(FILE *o, const File *f, const uint8_t *name, int n)
{
	uint8_t h[128] = { 0 }; static const uint8_t z[128];
	h[1] = n; memcpy(h + 2, name, n); memcpy(h + 65, f->info, 8); h[73] = f->info[8] & ~1; h[101] = f->info[9] & ~1; put32(h + 83, f->dlen); put32(h + 87, f->rlen); put32(h + 91, f->made); put32(h + 95, f->changed);
	memcpy(h + 102, "mBIN", 4); h[122] = 130; h[123] = 129; put16(h + 124, ccitt(0, h, 124));
	fwrite(h, 1, 128, o); fwrite(f->data, 1, f->dlen, o); fwrite(z, 1, -f->dlen & 127, o); fwrite(f->rsrc, 1, f->rlen, o); fwrite(z, 1, -f->rlen & 127, o);
}

static void usage(void)
{
	fputs("usage:	macfile FILE...				type, creator, data and resource fork, and what it is\n"
	      "	macfile fix FILE...			look inside and set type and creator, so Mac OS knows what to open it with\n"
	      "	macfile set [-t TYPE] [-c CREATOR] [-r FORK] FILE...\n"
	      "						set them yourself; -r makes the contents of file FORK the resource fork\n"
	      "	macfile hqx|bin [-f] FILE...		pack both forks into FILE.hqx (BinHex) or FILE.bin (MacBinary)\n"
	      "	macfile x [-f] [-d FOLDER] FILE...	unpack .hqx, .bin, .sit and .sea, also inside each other, and ._NAME next to NAME\n"
	      "	macfile l FILE...			list what x would unpack\n", stderr);
	exit(2);
}
static void code(const char *s, uint8_t *o) { size_t n = strlen(s); if (n > 4) die("%s: a type or creator has 4 characters", s); memset(o, ' ', 4); memcpy(o, s, n); }

/* only the Finder info changes. On a Unix disk that means writing the file again, with a header */
static bool set_info(const char *f, const uint8_t *info8)
{
	struct mac_stat m; if (!get_info(f, &m)) return false;
	if (m.st_name[0]) {
		struct timeval t[2] = {{ 0 }}; t[0].tv_sec = m.st_unix.st_atime; t[1].tv_sec = m.st_unix.st_mtime;
		if (!memcmp(&m.st_FndrInfo, info8, 8)) return true;
		memcpy(&m.st_FndrInfo, info8, 8); m.st_FndrInfo.fdFlags &= ~0x0100;  /* so the Finder looks at it again */
		if (chfndr(f, &m)) { oops("%s: %s", f, strerror(errno)); return false; }
		utimes(f, t); return true;
	}
	File o; if (!load(f, &o)) return false;
	bool ok = true; if (memcmp(o.info, info8, 8)) { memcpy(o.info, info8, 8); ok = store(f, &o, true); }
	drop(&o); return ok;
}

int main(int c, char **v)
{
	static const char *const cmds[] = { "fix", "set", "hqx", "bin", "x", "l", 0 }; int cmd = -1, o; const char *dir = ".", *type = 0, *creator = 0, *rfile = 0;
	setvbuf(stdout, 0, _IOLBF, 0);
	if (c < 2) usage();
	for (int i = 0; cmds[i]; i++) if (!strcmp(v[1], cmds[i])) cmd = i;
	if (cmd >= 0) { v++; c--; } else if (v[1][0] == '-' && v[1][1]) usage();
	static const char *const opts[] = { "", "t:c:r:", "f", "f", "fd:", "" };
	while (cmd >= 0 && (o = getopt(c, v, opts[cmd])) != -1)
		switch (o) { case 'f': force = 1; break; case 'd': dir = optarg; break; case 't': type = optarg; break; case 'c': creator = optarg; break; case 'r': rfile = optarg; break; default: usage(); }
	if (cmd < 0) optind = 1;
	if (optind >= c || (cmd == 1 && !type && !creator && !rfile)) usage();
	uint8_t t4[4], c4[4]; if (type) code(type, t4); if (creator) code(creator, c4);
	struct stat st; if (strcmp(dir, ".") && (stat(dir, &st) ? mkdir_p(dir) : !S_ISDIR(st.st_mode))) die("%s: not a folder", dir);
	for (int i = optind; i < c; i++) {
		const char *f = v[i]; File a;
		if (cmd == 1 && !rfile) {
			struct mac_stat m; uint8_t n8[8]; if (!get_info(f, &m)) continue;
			memcpy(n8, &m.st_FndrInfo, 8); if (type) memcpy(n8, t4, 4); if (creator) memcpy(n8 + 4, c4, 4);
			set_info(f, n8); continue;
		}
		if (!load(f, &a)) continue;
		int k = kind_of(a.data, a.dlen, f);
		switch (cmd) {
		case -1: line(f, a.info, a.dlen, a.rlen, k == NONE ? 0 : kinds[k].about); break;
		case 0:
			/* MUMM is MachTen's own creator, for files that came without one. Everything else already has what it needs */
			if (memcmp(a.info + 4, "MUMM", 4) && memcmp(a.info + 4, "????", 4) && be32(a.info + 4)) { line(f, a.info, a.dlen, a.rlen, "has a type already, left alone"); break; }
			if (k == NONE) { oops("%s: can't tell what it is, macfile set -t TYPE -c CREATOR sets it", f); break; }
			memcpy(a.info, kinds[k].type, 4); memcpy(a.info + 4, kinds[k].creator, 4);
			if (set_info(f, a.info)) line(f, a.info, a.dlen, a.rlen, kinds[k].about);
			break;
		case 1: {
			File r; if (!load(rfile, &r)) break;
			/* a resource fork starts with where its data and its map are */
			if (r.dlen < 286 || be32(r.data) < 256 - 240 || (uint64_t)be32(r.data) + be32(r.data + 8) > r.dlen || (uint64_t)be32(r.data + 4) + be32(r.data + 12) > r.dlen || be32(r.data + 12) < 30) { oops("%s: not a resource fork", rfile); drop(&r); break; }
			free(a.rsrc); a.rsrc = r.data; a.rlen = r.dlen; r.data = 0; drop(&r);
			if (type) memcpy(a.info, t4, 4); if (creator) memcpy(a.info + 4, c4, 4);
			store(f, &a, true); break;
		}
		case 2: case 3: {
			uint8_t nm[64]; int n = unix_name(f, nm, 63); char *to = xmalloc(strlen(f) + 5); sprintf(to, "%s.%s", f, cmds[cmd]);
			struct stat s2; if (!force && !lstat(to, &s2)) { oops("%s is already there, -f replaces it", to); free(to); break; }
			/* stays without a type: with one, scp and everything else would read an AppleSingle header in front of it */
			FILE *w = fopen(to, "w"); if (!w) { oops("%s: %s", to, strerror(errno)); free(to); break; }
			(cmd == 2 ? hqx_write : bin_write)(w, &a, nm, n); int e = ferror(w); if (fclose(w) || e) { oops("%s: write error", to); unlink(to); }
			free(to); break;
		}
		case 4: case 5: {
			const char *b = strrchr(f, '/'); b = b ? b + 1 : f;
			if (!strncmp(b, "._", 2) && a.dlen >= 26 && be32(a.data) == 0x51607) {  /* what macOS puts next to a file on other disks */
				char *real = xstrdup(f); strcpy(real + (b - f), b + 2); File t; struct stat s3;
				if (stat(real, &s3)) oops("%s: %s is not there", f, real);
				else if (load(real, &t)) { if (as_open(a.data, a.dlen, &t)) { if (cmd == 5 || store(real, &t, true)) line(real, t.info, t.dlen, t.rlen, 0); } drop(&t); }
				free(real);
			}
			else unpack(a.data, a.dlen, f, dir, cmd == 5, 0);
			break;
		}
		}
		drop(&a);
	}
	return bad;
}
