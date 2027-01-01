/* mtop: what the Mac is doing, MachTen's processes and Mac OS's applications in one list.
 *
 * Everything comes from memory: the process list with one sysctl, names and times from where the kernel keeps them (nothing is
 * protected from anybody here), the rest from the Process Manager. Nothing is started and no file is read, and between two looks
 * it sleeps in select. */
#include <curses.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <langinfo.h>
#include <locale.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/mount.h>
#include <sys/sysctl.h>
#include <sys/time.h>

typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8; typedef unsigned long long u64;
#define L(p) (*(u32 *)(p))

/* Mac OS */
extern short Gestalt(u32, u32 *), GetNextProcess(u32 *), GetProcessInformation(const u32 *, void *);
extern int TempFreeMem(void);
#define FOUR(a, b, c, d) ((u32)(a) << 24 | (b) << 16 | (c) << 8 | (d))
struct app { u32 len; u8 *name; u32 psn[2], type, sig, mode; void *loc; u32 size, free, from[2], date, ticks; void *spec; };

struct row { u32 id[2]; int pid, ppid, pri, uid, mac; char name[40]; u64 us; double cpu; u32 mem; };
enum { CPU, MEM, PID, NAME, SORTS };
static struct row *now, *old, **list; static int nnow, nold, nlist, room, sort = CPU, up, top, sel, every = 2, tall; static char only[24];
static double busy, lapse; static u64 then; static u32 ram, ramfree, heap, heapfree;
static float hist[512]; static int nh;
static char macos[32], host[64]; static const char *cpuname = "PowerPC"; static u32 mhz;

static void die(const char *s) { endwin(); fprintf(stderr, "mtop: %s\n", s); exit(1); }
static u64 clock_us(void) { struct timeval t; gettimeofday(&t, 0); return (u64)t.tv_sec * 1000000 + t.tv_usec; }

static struct row *new(void)
{
	struct row *r;
	if (nnow == room) {
		room += 64; now = realloc(now, room * sizeof *now); old = realloc(old, room * sizeof *old); list = realloc(list, room * sizeof *list);
		if (!now || !old || !list) die("no memory left");
	}
	r = now + nnow++; memset(r, 0, sizeof *r); return r;
}

/* One entry of KERN_PROC: struct proc, 192 bytes here, and struct eproc, 182. The headers that came with MachTen are older than its
 * kernel, so these are offsets. */
#define ENTRY 374
static u64 timer(const u8 *t) { u32 a, b; do { a = L(t + 4); b = L(t); } while (a != L(t + 4)); return (u64)a * 1000000 + b; }
static void processes(void)
{
	static u8 *buf; static size_t size; int mib[3] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL }, i, k; size_t n; u8 *p, *t; struct row *r; const char *s;
	for (;;) {
		n = size; if (buf && !sysctl(mib, 3, buf, &n, 0, 0)) break;
		if (buf && errno != ENOMEM) die("the kernel doesn't show its processes");
		free(buf); size += 16384; if (!(buf = malloc(size))) die("no memory left");
	}
	for (i = 0; i + ENTRY <= (int)n; i += ENTRY) {	/* no system call in here: nobody else runs, and nothing we look at goes away */
		p = buf + i; t = (u8 *)L(p + 150); if (p[19] == 5 || !t) continue;
		r = new(); r->pid = *(short *)(p + 50); r->ppid = *(short *)(p + 52); r->id[1] = r->pid; r->uid = *(u16 *)(p + 48);
		r->us = timer(t + 228) + timer(t + 244); s = (char *)L(p + 146); if (!s) { strcpy(r->name, "(idle)"); continue; }
		r->mem = L(p + 192 + 88) + L(p + 192 + 92) + L(p + 192 + 96); s += 4; for (k = 0; k < 16 && s[k]; k++) r->name[k] = isprint((u8)s[k]) ? s[k] : '?';
	}
}

/* Mac Roman would need a table; the few names that aren't ASCII get a dot where the letter is */
static void applications(void)
{
	u32 psn[2] = { 0, 0 }; struct app a; u8 name[64]; struct row *r; int k;
	while (!GetNextProcess(psn)) {
		memset(&a, 0, sizeof a); a.len = sizeof a; a.name = name; *name = 0;
		if (GetProcessInformation(psn, &a)) break;
		if (a.sig == FOUR('M','U','M','M') && a.type == FOUR('A','P','P','L')) { heap = a.size; heapfree = a.free; continue; }
		r = new(); r->mac = 1; r->pid = -1; r->id[0] = psn[0] + 1; r->id[1] = psn[1]; r->uid = -1; r->us = (u64)a.ticks * 1000000 / 60; r->mem = a.size;
		for (k = 0; k < *name && k < 31; k++) r->name[k] = isprint(name[k + 1]) ? name[k + 1] : '.';
	}
}

static int order(const void *x, const void *y)
{
	const struct row *a = *(struct row *const *)x, *b = *(struct row *const *)y; double d = 0;
	if (sort == CPU) d = b->cpu - a->cpu; else if (sort == MEM) d = (double)b->mem - a->mem; else if (sort == NAME) d = strcasecmp(a->name, b->name);
	if (!d) d = a->mac != b->mac ? a->mac - b->mac : a->mac ? strcasecmp(a->name, b->name) : a->pid - b->pid;
	return up ? (d > 0 ? -1 : d < 0) : (d > 0 ? 1 : d < 0 ? -1 : 0);
}
static int byid(const void *x, const void *y) { const struct row *a = x, *b = y; return a->id[0] != b->id[0] ? (a->id[0] > b->id[0] ? 1 : -1) : a->id[1] != b->id[1] ? (a->id[1] > b->id[1] ? 1 : -1) : 0; }
static int has(const char *s, const char *w) { int n = strlen(w); for (; *s; s++) if (!strncasecmp(s, w, n)) return 1; return !n; }

static void arrange(void)
{
	int i;
	for (nlist = i = 0; i < nnow; i++) if (now[i].id[0] || now[i].id[1]) if (has(now[i].name, only)) list[nlist++] = now + i;
	qsort(list, nlist, sizeof *list, order);
}

static void look(void)
{
	struct row *t; int i; u64 c = clock_us();
	lapse = then ? (c - then) / 1e6 : 0; then = c;
	t = old; old = now; now = t; nold = nnow; nnow = 0;
	processes(); applications(); qsort(now, nnow, sizeof *now, byid);
	for (busy = i = 0; i < nnow; i++) {
		t = nold ? bsearch(now + i, old, nold, sizeof *old, byid) : 0;
		if (nold && lapse > 0 && (!t || now[i].us >= t->us)) now[i].cpu = (now[i].us - (t ? t->us : 0)) / lapse / 1e4;	/* a new one: all of it */
		if (now[i].cpu > 100) now[i].cpu = 100;
		if (now[i].id[0] || now[i].id[1]) busy += now[i].cpu;	/* the kernel counts what nobody wanted as number 0 */
	}
	if (busy > 100) busy = 100;
	if (lapse > 0) { if (nh == 512) memmove(hist, hist + 1, --nh * sizeof *hist); hist[nh++] = busy; }
	ramfree = TempFreeMem(); arrange();
}

static const char *size(double b)
{
	static char s[4][16]; static int i; char *r = s[i++ & 3]; const char *u = "BKMGT"; while (b >= 1000 && u[1]) b /= 1024, u++;
	sprintf(r, *u == 'B' || b >= 99.95 ? "%.0f%c" : "%.1f%c", b, *u); return r;
}
static int level(double p) { return COLOR_PAIR(p < 50 ? 1 : p < 80 ? 2 : 3); }
static int utf;

static void bar(int y, int x, int w, double p)
{
	int i, n = p * w / 100 + .5; if (n > w) n = w;
	move(y, x); for (i = 0; i < w; i++) { attrset(i < n ? level((i + 1) * 100. / w) : COLOR_PAIR(5)); if (utf) addstr(i < n ? "\xe2\x96\xa0" : "\xc2\xb7"); else addch(i < n ? '|' : '.'); }
	attrset(0);
}
static void graph(int y, int x, int w, int h)
{
	static const char *b[] = { " ", "\xe2\x96\x81", "\xe2\x96\x82", "\xe2\x96\x83", "\xe2\x96\x84", "\xe2\x96\x85", "\xe2\x96\x86", "\xe2\x96\x87", "\xe2\x96\x88" }; static const char a[] = " ..::||##"; int i, j, v;
	for (i = 0; i < w; i++) for (j = 0; j < h; j++) {
		v = nh - w + i < 0 ? 0 : hist[nh - w + i] * h * 8 / 100 + .5; if (!v && !(nh - w + i < 0)) v = 1;
		v -= 8 * (h - 1 - j); if (v < 0) v = 0; if (v > 8) v = 8;
		attrset(level((h - j) * 100. / h - 1)); if (utf) mvaddstr(y + j, x + i, b[v]); else mvaddch(y + j, x + i, a[v]);
	}
	attrset(0);
}
static void label(int y, int x, const char *s) { attrset(COLOR_PAIR(4) | A_BOLD); mvaddstr(y, x, s); attrset(0); }

static void disks(int y, int x, int w, int h)
{
	struct statfs *m; int n = getmntinfo(&m, MNT_NOWAIT), i, k = 0; char a[24];
	for (i = 0; i < n && k < h; i++) {
		double all = (double)m[i].f_blocks * m[i].f_bsize, free = (double)m[i].f_bfree * m[i].f_bsize; const char *d = m[i].f_mntonname;
		if (all <= 0) continue;
		sprintf(a, "%.10s", strcmp(d, "//") ? d : "Mac disk"); label(y + k, x, a);
		bar(y + k, x + 11, w - 11 - 16, (all - free) * 100 / all); mvprintw(y + k, x + w - 15, "%6s / %-6s", size(all - free), size(all)); k++;
	}
}

static const char *user(int uid)
{
	static struct { int uid; char n[9]; } c[16]; static int k; int i; struct passwd *p;
	if (uid < 0) return "Mac OS";
	for (i = 0; i < 16; i++) if (c[i].n[0] && c[i].uid == uid) return c[i].n;
	i = k++ & 15; c[i].uid = uid; if ((p = getpwuid(uid))) sprintf(c[i].n, "%.8s", p->pw_name); else sprintf(c[i].n, "%d", uid); return c[i].n;
}

static void draw(const char *ask)
{
	struct timeval b; int mib[2] = { CTL_KERN, KERN_BOOTTIME }, w = COLS, half = w / 2, y, i, t; size_t n = sizeof b; char s[200]; struct row *r; static const char *const by[] = { "cpu", "memory", "pid", "name" };
	erase(); t = sysctl(mib, 2, &b, &n, 0, 0) ? 0 : time(0) - b.tv_sec;
	attrset(COLOR_PAIR(4) | A_BOLD); mvaddstr(0, 0, "mtop "); attrset(A_BOLD); addstr(host); attrset(0);
	sprintf(s, "%s, %s %u MHz, up %d:%02d", macos, cpuname, mhz, t / 3600, t / 60 % 60); if (w > (int)(strlen(host) + strlen(s) + 8)) mvaddstr(0, w - strlen(s), s);
	tall = LINES >= 30 ? 6 : 4;
	label(1, 0, "cpu"); bar(1, 7, half - 7 - 7, busy); attrset(level(busy)); mvprintw(1, half - 6, "%4.0f%%", busy); attrset(0); graph(2, 0, half - 1, tall - 1);
	for (i = t = 0; i < nnow; i++) t += now[i].mac;
	mvprintw(tall + 1, 0, "%d processes, %d applications", nnow - t, t);
	i = half + 1; label(1, i, "memory"); bar(1, i + 11, w - i - 11 - 16, ram ? (ram - ramfree) * 100. / ram : 0); mvprintw(1, w - 15, "%6s / %-6s", size(ram - ramfree), size(ram));
	label(2, i, "MachTen"); bar(2, i + 11, w - i - 11 - 16, heap ? (heap - heapfree) * 100. / heap : 0); mvprintw(2, w - 15, "%6s / %-6s", size(heap - heapfree), size(heap));
	disks(3, i, w - i, tall - 1);
	y = tall + 2; attrset(A_REVERSE); mvhline(y, 0, ' ', w);
	mvprintw(y, 0, "%5s %-8s %6s %7s %8s  %s", "PID", "USER", sort == CPU ? "CPU%*" : "CPU%", sort == MEM ? "MEM*" : "MEM", "TIME", sort == NAME ? "NAME*" : "NAME"); attrset(0);
	tall = LINES - y - 2; if (sel >= nlist) sel = nlist - 1; if (sel < 0) sel = 0;
	if (sel < top) top = sel; if (sel >= top + tall) top = sel - tall + 1; if (top > nlist - tall) top = nlist - tall; if (top < 0) top = 0;
	for (i = 0; i < tall && top + i < nlist; i++) {
		r = list[top + i]; t = r->us / 1000000; move(y + 1 + i, 0); if (top + i == sel) { attrset(A_BOLD | COLOR_PAIR(6)); hline(' ', w); }
		if (r->mac) sprintf(s, "%5s", "-"); else sprintf(s, "%5d", r->pid);
		printw("%s %-8s ", s, user(r->uid)); if (top + i != sel && r->cpu >= 1) attrset(level(r->cpu)); printw("%6.1f", r->cpu); if (top + i != sel) attrset(0);
		if (t >= 360000) sprintf(s, "%dh", t / 3600); else sprintf(s, "%d:%02d.%02d", t / 60, t % 60, (int)(r->us / 10000 % 100));
		printw(" %7s %8s  ", size(r->mem), s); addnstr(r->name, w - 40 > 0 ? w - 40 : 0); attrset(0);
	}
	if (ask) { attrset(COLOR_PAIR(3) | A_BOLD); mvaddnstr(LINES - 1, 0, ask, w - 1); attrset(0); }
	else {
		static const char *const k[] = { "q", " quit  ", "c m p n", " sort  ", "r", " reverse  ", "k", " kill  ", "/", " filter  ", "+ -", " speed  " };
		move(LINES - 1, 0); for (i = 0; i < 12; i++) { attrset(i & 1 ? 0 : COLOR_PAIR(4) | A_BOLD); addnstr(k[i], w - 1 - getcurx(stdscr)); }
		attrset(0); sprintf(s, "by %s, every %d s%s%.12s", by[sort], every, *only ? ", only " : "", only); if (w - (int)strlen(s) > getcurx(stdscr) + 1) mvaddstr(LINES - 1, w - 1 - strlen(s), s);
	}
	refresh();
}

static void ask_kill(void)
{
	char s[100]; int c, sig, pid; struct row *r = sel < nlist ? list[sel] : 0;
	if (!r) return;
	if (r->mac) { draw("That one belongs to Mac OS: quit it there"); timeout(every * 1000); getch(); return; }
	pid = r->pid; sprintf(s, "%.20s (%d): t stop it (TERM), k kill it (KILL), anything else: no", r->name, pid); draw(s);
	timeout(-1); c = getch(); sig = c == 't' || c == 'T' ? SIGTERM : c == 'k' || c == 'K' ? SIGKILL : 0;
	if (sig && kill(pid, sig)) { sprintf(s, "%d: %s", pid, strerror(errno)); draw(s); timeout(every * 1000); getch(); }
}
static void ask_filter(void)
{
	char s[60]; int c, n = strlen(only); timeout(-1);
	for (;;) {
		sprintf(s, "only names with: %s_", only); arrange(); draw(s); c = getch();
		if (c == '\n' || c == '\r' || c == KEY_ENTER) break;
		if (c == 27) { *only = 0; break; }
		if (c == KEY_BACKSPACE || c == 8 || c == 127) { if (n) only[--n] = 0; } else if (c < 256 && isprint(c) && n < (int)sizeof only - 1) { only[n++] = c; only[n] = 0; }
		else if (c == ERR) break;
	}
	arrange();
}

int main(int argc, char **argv)
{
	static const struct { u32 id; const char *n; } cpus[] = { { 0x101, "601" }, { 0x103, "603" }, { 0x104, "604" }, { 0x106, "603e" }, { 0x107, "603ev" }, { 0x108, "G3" }, { 0x109, "604e" }, { 0x10a, "604ev" }, { 0x10c, "G4" }, { 0x110, "G4" }, { 0x111, "G4" }, { 0x112, "G4" }, { 0x120, "G3" } };
	u32 v; int c, i, rounds = -1, show = 0; u64 due;
	while ((c = getopt(argc, argv, "d:n:b")) != -1) {
		if (c == 'd' && (i = atoi(optarg)) > 0) every = i; else if (c == 'n') rounds = atoi(optarg); else if (c == 'b') show = 1;
		else { fputs("usage: mtop [-d seconds] [-b]\n  -d  how long between two looks (2)\n  -b  no screen: print the list once and quit\n", stderr); return 1; }
	}
	if (every > 60) every = 60;
	if (!Gestalt(FOUR('r','a','m',' '), &v)) ram = v;
	if (!Gestalt(FOUR('p','c','l','k'), &v)) mhz = (v + 500000) / 1000000;
	if (!Gestalt(FOUR('c','p','u','t'), &v)) for (i = 0; i < (int)(sizeof cpus / sizeof *cpus); i++) if (cpus[i].id == v) cpuname = cpus[i].n;
	strcpy(macos, "Mac OS"); if (!Gestalt(FOUR('s','y','s','v'), &v)) sprintf(macos, "Mac OS %x.%x.%x", v >> 8 & 255, v >> 4 & 15, v & 15);
	gethostname(host, sizeof host - 1); setlocale(LC_CTYPE, ""); utf = MB_CUR_MAX > 1;
	if (show) {
		look(); sleep(every > 2 ? every : 1); look(); printf("cpu %.0f%%, memory %s of %s, MachTen %s of %s\n  PID  PPID USER       CPU%%     MEM     TIME  NAME\n", busy, size(ram - ramfree), size(ram), size(heap - heapfree), size(heap));
		for (i = 0; i < nlist; i++) printf("%5d %5d %-8s %6.1f %7s %5u.%02u  %s\n", list[i]->pid, list[i]->ppid, user(list[i]->uid), list[i]->cpu, size(list[i]->mem), (u32)(list[i]->us / 1000000), (u32)(list[i]->us / 10000 % 100), list[i]->name);
		return 0;
	}
	if (!initscr()) return 1;
	cbreak(); noecho(); keypad(stdscr, 1); curs_set(0); set_escdelay(50);
	if (has_colors()) {	/* the terminal's own background, and colours that can be read on white and on black */
		start_color(); use_default_colors(); init_pair(1, COLOR_GREEN, -1); init_pair(2, COLOR_YELLOW, -1); init_pair(3, COLOR_RED, -1); init_pair(4, COLOR_MAGENTA, -1); init_pair(5, COLORS > 8 ? 8 : -1, -1); init_pair(6, COLOR_WHITE, COLOR_MAGENTA);
	}
	look(); draw(0); timeout(300); c = getch();	/* the first numbers need two looks */
	for (;;) {
		if (c == ERR) { look(); if (rounds > 0 && !--rounds) break; }
		else switch (c) {
		case 'q': case 'Q': case 3: endwin(); return 0;
		case 'c': sort = CPU; up = 0; arrange(); break; case 'm': sort = MEM; up = 0; arrange(); break;
		case 'p': sort = PID; up = 0; arrange(); break; case 'n': sort = NAME; up = 0; arrange(); break;
		case KEY_RIGHT: sort = (sort + 1) % SORTS; arrange(); break; case KEY_LEFT: sort = (sort + SORTS - 1) % SORTS; arrange(); break;
		case 'r': up = !up; arrange(); break;
		case KEY_DOWN: case 'j': sel++; break; case KEY_UP: sel--; break;
		case KEY_NPAGE: case ' ': sel += tall; break; case KEY_PPAGE: sel -= tall; break; case KEY_HOME: case 'g': sel = 0; break; case KEY_END: case 'G': sel = nlist; break;
		case '+': if (every < 60) every++; break; case '-': if (every > 1) every--; break;
		case '/': ask_filter(); break; case 'k': case KEY_DC: ask_kill(); break;
		}
		draw(0); due = then + (u64)every * 1000000; { u64 t = clock_us(); timeout(t < due && due - t < 61000000 ? (int)((due - t) / 1000) + 1 : 1); } c = getch();
	}
	endwin(); return 0;
}
