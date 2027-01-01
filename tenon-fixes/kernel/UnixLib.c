#include "kernel.h"
/* fifos: count the opens, so that one side sees the other came by even if it has left again */
struct fifo { void *readsock, *writesock; int readers, writers, ropens, wopens; };
extern int tsleep(void *, int, char *, int);
int fifo_wait_writer(struct fifo *f, char *msg) {
	int n = f->wopens, e;
	while (!f->writers && f->wopens == n) if ((e = tsleep(&f->readers, 26, msg, 0))) return e;
	return 0;
}
int fifo_wait_reader(struct fifo *f, char *msg) {
	int n = f->ropens, e;
	while (!f->readers && f->ropens == n) if ((e = tsleep(&f->writers, 26, msg, 0))) return e;
	return 0;
}

/* the master side of a pty closed: the foreground job gets SIGHUP, not only the shell */
struct tty { char a[60]; struct pgrp *pgrp; void *session; char b[20]; int cflag; };
extern void pgsignal(struct pgrp *, int, int);
int hangup(struct tty *t) {
	struct pgrp *p = t->pgrp;
	t->session = 0;
	if (p && !(t->cflag & 0x8000)) pgsignal(p, 1, 1);
	return 0;
}

/* /dev/random and /dev/urandom (the same thing), /dev/zero.
 * tick (UnixLib.s) stirs the clock into pool at every read and write. The seed
 * kept over a restart comes in through a write. Output: ChaCha20, and the key moves on before use. */
struct rng { u32 key[8], pool[32], next, count, up; };
#define G ((struct rng *)(toc + RNG))
extern int uiomove(void *, int, struct uio *);
#define ROT(x, n) ((x) << (n) | (x) >> (32 - (n)))
#define Q(a, b, c, d) a += b, d ^= a, d = ROT(d, 16), c += d, b ^= c, b = ROT(b, 12), a += b, d ^= a, d = ROT(d, 8), c += d, b ^= c, b = ROT(b, 7)
static inline u32 clock(void) { u32 t; __asm__ volatile ("mftb %0" : "=r" (t)); return t; }
static void __attribute__((noinline)) chacha(const u32 *key, u32 n, u32 what, u32 *o) {
	u32 x[16]; int i;
	for (i = 0; i < 8; i++) x[4 + i] = key[i];
	x[0] = 0x61707865; x[1] = 0x3320646e; x[2] = 0x79622d32; x[3] = 0x6b206574;
	x[12] = n; x[13] = what; x[14] = 0; x[15] = 0;
	for (i = 0; i < 10; i++) {
		Q(x[0], x[4], x[8], x[12]); Q(x[1], x[5], x[9], x[13]); Q(x[2], x[6], x[10], x[14]); Q(x[3], x[7], x[11], x[15]);
		Q(x[0], x[5], x[10], x[15]); Q(x[1], x[6], x[11], x[12]); Q(x[2], x[7], x[8], x[13]); Q(x[3], x[4], x[9], x[14]);
	}
	for (i = 0; i < 8; i++) x[4 + i] += key[i];
	x[0] += 0x61707865; x[1] += 0x3320646e; x[2] += 0x79622d32; x[3] += 0x6b206574; x[12] += n; x[13] += what;
	for (i = 0; i < 16; i++) { o[i] = x[i]; ((volatile u32 *)x)[i] = 0; }
}
static void __attribute__((noinline)) wipe(volatile u32 *p, int n) { while (n--) *p++ = 0; }
static void __attribute__((noinline)) absorb(const u32 *in) {
	struct rng *g = G; u32 o[16]; int i;
	for (i = 0; i < 8; i++) g->key[i] ^= in[i];
	chacha(g->key, ++g->count, clock(), o);
	for (i = 0; i < 8; i++) g->key[i] = o[i];
	wipe(o, 16);
}
int mmdev(int minor, struct uio *u, int rw) {
	struct rng *g = G; u32 o[16], k[16]; int i, n, e = 0, left = 1 << 20; u32 c = 0;
	if (minor == 12) {
		if (rw) { u->offset += u->resid; u->iov->base += u->iov->len; u->iov->len = 0; u->resid = 0; return 0; }
		wipe(o, 16);
		while (u->resid > 0 && left > 0 && !e) { n = u->resid < 64 ? u->resid : 64; e = uiomove(o, n, u); left -= n; }
		return e;
	}
	if (minor != 3 && minor != 4) return 6;
	if (!g->up) {	/* first use: some rounds against the clock, in case no seed ever comes */
		for (i = 0; i < 256; i++) { k[i & 7] = clock(); if ((i & 7) == 7) absorb(k); }
		g->up = 1;
	}
	if (rw) {
		while (u->resid > 0 && left > 0 && !e) {
			n = u->resid < 32 ? u->resid : 32; wipe(k, 8); e = uiomove(k, n, u); absorb(k); left -= n;
		}
		wipe(k, 16); return e;
	}
	for (i = 0; i < 4; i++) absorb(g->pool + 8 * i);
	chacha(g->key, ++g->count, clock(), o);
	for (i = 0; i < 8; i++) { g->key[i] = o[i]; k[i] = o[8 + i]; }
	while (u->resid > 0 && left > 0 && !e) {
		chacha(k, c++, 1, o); n = u->resid < 64 ? u->resid : 64; e = uiomove(o, n, u); left -= n;
	}
	wipe(o, 16); wipe(k, 16); return e;
}

/* The window of an X server that the window manager didn't start: pid is the server's process number, negative (see MachTen.fix) */
struct term { char a[2]; struct tty *tty; int pid; char b[20], window[164], kind; } __attribute__((packed));
extern struct proc *pfind(int);
extern void psignal(struct proc *, int), closeTerminal(void *);
void x_gone(struct tty *t) {
	struct term *volatile *w = (struct term *volatile *)(toc + TERMS); int i;
	for (i = 0; i < 16; i++) if (w[i] && w[i]->tty == t && w[i]->kind == 11 && w[i]->pid < 0) {
		w[i]->pid = -0x7fff; closeTerminal(w[i]->window); return;
	}
}
void x_closing(struct term *w) { struct proc *p = pfind(-w->pid); if (p) psignal(p, 15); }
