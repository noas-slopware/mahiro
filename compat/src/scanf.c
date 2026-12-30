/* The scanf family. Tenon's stops at C89 plus %q: %llu and %zu write 4 bytes, %hhd writes 2, %Lf is unknown. */
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

struct in { FILE *f; const unsigned char *s; long n; };
static int get(struct in *i) { int c = i->f ? getc(i->f) : *i->s ? *i->s++ : EOF; if (c != EOF) i->n++; return c; }
static void back(struct in *i, int c) { if (c == EOF) return; i->n--; if (i->f) ungetc(c, i->f); else i->s--; }
static int blank(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
static int digit(int c, int base) { int d = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'z' ? (c | 32) - 'a' + 10 : 99; return d < base; }

/* the longest beginning that can still become a number goes into b (what doesn't fit is only read) */
struct num { char *b; int n, max; };
static void put(struct num *t, int c) { if (t->n < t->max) t->b[t->n++] = c; }

static int readint(struct in *i, struct num *t, int w, int *base) {
	int c = get(i), any = 0;
	if (w && (c == '+' || c == '-')) { put(t, c); w--; c = w ? get(i) : EOF; if (!w) goto out; }
	if (w && c == '0' && (*base == 0 || *base == 16)) {
		put(t, c); any = 1; c = --w ? get(i) : 256;
		if (w && (c | 32) == 'x') { put(t, c); any = 0; *base = 16; c = --w ? get(i) : 256; }
		else if (*base == 0) *base = 8;
	}
	if (*base == 0) *base = 10;
	while (w && digit(c, *base)) { put(t, c); any = 1; c = --w ? get(i) : 256; }
	if (c < 256) back(i, c);
out:
	t->b[t->n] = 0; return any;
}

static int readfloat(struct in *i, struct num *t, int w) {
	int c = get(i), any = 0, base = 10, k;
#define NEXT (c = --w ? get(i) : 256)
	if (c == '+' || c == '-') { put(t, c); NEXT; }
	if ((c | 32) == 'i' || (c | 32) == 'n') {
		const char *m = (c | 32) == 'i' ? "infinity" : "nan";
		for (k = 0; m[k] && c < 256 && (c | 32) == m[k]; k++) { put(t, c); NEXT; }
		if (c < 256) back(i, c);
		t->b[t->n] = 0; return k == 3 || k == 8;
	}
	if (c == '0') { put(t, c); any = 1; NEXT; if ((c | 32) == 'x') { put(t, c); base = 16; any = 0; NEXT; } }
	while (digit(c, base)) { put(t, c); any = 1; NEXT; }
	if (c == '.') { put(t, c); NEXT; while (digit(c, base)) { put(t, c); any = 1; NEXT; } }
	if (any && c < 256 && (c | 32) == (base == 16 ? 'p' : 'e')) {
		put(t, c); NEXT; any = 0;
		if (c == '+' || c == '-') { put(t, c); NEXT; }
		while (digit(c, 10)) { put(t, c); any = 1; NEXT; }
	}
	if (c < 256) back(i, c);
	t->b[t->n] = 0; return any;
}

static int scan(struct in *i, const char *fmt, va_list ap) {
	const unsigned char *p = (const void *)fmt; int done = 0, c; char buf[1200]; unsigned char set[256];
	for (; *p; p++) {
		int skip = 0, w = 0, size = 0, alloc = 0, wide, conv, base; void *d = 0;
		if (blank(*p)) { while (blank(p[1])) p++; while (blank(c = get(i))); back(i, c); continue; }
		if (*p != '%' || p[1] == '%') {
			if (*p == '%') { p++; while (blank(c = get(i))); } else c = get(i);
			if (c == *p) continue;
			back(i, c); return c == EOF && !done ? EOF : done;
		}
		p++;
		if (*p == '*') { skip = 1; p++; }
		while (*p >= '0' && *p <= '9') w = w * 10 + *p++ - '0';
		if (*p == 'm') { alloc = 1; p++; }
		switch (*p) {  /* size: bytes of an integer; 'L' long double */
		case 'h': size = p[1] == 'h' ? (p++, 1) : 2; p++; break;
		case 'l': size = p[1] == 'l' ? (p++, 8) : -1; p++; break;
		case 'q': case 'j': size = 8; p++; break;
		case 'z': case 't': size = sizeof(size_t); p++; break;
		case 'L': size = 8; p++; break;
		}
		conv = *p; if (!conv) return done;
		wide = size == -1 || conv == 'S' || conv == 'C';
		if (conv == 'S') conv = 's'; if (conv == 'C') conv = 'c';
		if (conv == 'D' || conv == 'O') { size = sizeof(long); conv |= 32; }  /* BSD */
		if (!skip) d = va_arg(ap, void *);
		if (conv == 'n') {
			if (skip) continue;
			switch (size) { case 1: *(signed char *)d = i->n; break; case 2: *(short *)d = i->n; break; case 8: *(long long *)d = i->n; break; case -1: *(long *)d = i->n; break; default: *(int *)d = i->n; }
			continue;
		}
		if (conv != 'c' && conv != '[') { while (blank(c = get(i))); } else c = get(i);
		if (c == EOF) return done ? done : EOF;
		back(i, c);
		base = 10;
		switch (conv) {
		case 'p': size = sizeof(void *); /* fall through */
		case 'x': case 'X': base = 16; goto integer;
		case 'o': base = 8; goto integer;
		case 'i': base = 0; goto integer;
		case 'd': case 'u': integer: {
			struct num t = { buf, 0, sizeof buf - 1 }; unsigned long long v;
			if (!readint(i, &t, w ? w : INT_MAX, &base)) return done;
			if (skip) break;
			v = conv == 'd' || conv == 'i' ? (unsigned long long)strtoll(buf, 0, base) : strtoull(buf, 0, base);
			switch (size) { case 1: *(char *)d = v; break; case 2: *(short *)d = v; break; case 8: *(long long *)d = v; break; case -1: *(long *)d = v; break; default: *(int *)d = v; }
			done++; break; }
		case 'a': case 'A': case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': {
			struct num t = { buf, 0, sizeof buf - 1 };
			if (!readfloat(i, &t, w ? w : INT_MAX)) return done;
			if (skip) break;
			if (size == 8) *(long double *)d = strtold(buf, 0); else if (size == -1) *(double *)d = strtod(buf, 0); else *(float *)d = strtof(buf, 0);
			done++; break; }
		case 'c': case 's': case '[': {
			size_t n = 0, cap = 0; char *o = 0; mbstate_t st; char mb[1]; wchar_t wc; int one = wide ? sizeof(wchar_t) : 1;
			if (conv == 'c') { memset(set, 1, sizeof set); if (!w) w = 1; }
			else if (conv == 's') { for (c = 0; c < 256; c++) set[c] = !blank(c); }
			else {
				int no = p[1] == '^'; if (no) p++;
				memset(set, no, sizeof set); p++;
				if (*p == ']' || *p == '-') set[*p++] = !no;
				for (; *p != ']'; p++) {
					if (!*p) return done;
					if (*p == '-' && p[1] && p[1] != ']') { for (c = p[-1]; c <= p[1]; c++) set[c] = !no; p++; }
					else set[*p] = !no;
				}
			}
			if (!w) w = INT_MAX;
			memset(&st, 0, sizeof st);
			if (!skip) { if (alloc) { cap = conv == 'c' ? w : 32; if (!(o = malloc(cap * one))) return done ? done : EOF; } else o = d; }
			while (w && (c = get(i)) != EOF) {
				if (!set[c]) { back(i, c); break; }
				if (wide) {
					size_t r; mb[0] = c; r = mbrtowc(&wc, mb, 1, &st);
					if (r == (size_t)-2) continue;
					if (r == (size_t)-1) { if (alloc) free(o); return done ? done : EOF; }
				}
				w--;
				if (o) {
					if (alloc && n + 2 > cap && conv != 'c') { char *q = realloc(o, (cap *= 2) * one); if (!q) { free(o); return done ? done : EOF; } o = q; }
					if (wide) ((wchar_t *)o)[n] = wc; else o[n] = c;
				}
				n++;
			}
			if (!n || (conv == 'c' && w)) { if (alloc) free(o); return done; }
			if (skip) break;
			if (conv != 'c') { if (wide) ((wchar_t *)o)[n] = 0; else o[n] = 0; }
			if (alloc) *(char **)d = o;
			done++; break; }
		default: return done;
		}
	}
	return done;
}

#undef vfscanf
int vfscanf(FILE *f, const char *s, va_list a) { struct in i = { f }; return scan(&i, s, a); }
int vsscanf(const char *b, const char *s, va_list a) { struct in i = { 0, (const void *)b }; return scan(&i, s, a); }
int vscanf(const char *s, va_list a) { return vfscanf(stdin, s, a); }
int fscanf(FILE *f, const char *s, ...) { va_list a; int r; va_start(a, s); r = vfscanf(f, s, a); va_end(a); return r; }
int sscanf(const char *b, const char *s, ...) { va_list a; int r; va_start(a, s); r = vsscanf(b, s, a); va_end(a); return r; }
int scanf(const char *s, ...) { va_list a; int r; va_start(a, s); r = vfscanf(stdin, s, a); va_end(a); return r; }
