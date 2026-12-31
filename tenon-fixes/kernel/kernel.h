/* What the fixes need to know of MachTen's kernel. Code here is appended to one of Tenon's libraries,
 * runs with that library's r2, and has no data section: constants go into the instructions. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
register char *toc __asm__("r2");
struct proc; struct pgrp;
struct iovec { char *base; int len; };
struct uio { struct iovec *iov; int iovcnt, offset, resid, seg, rw; };
struct mbuf { struct mbuf *next, *nextpkt; int len; char *data; short type, flags; char pad[20]; int extsize; };
struct sockbuf { int cc, hiwat, mbcnt, mbmax, lowat; struct mbuf *mb; };
