#include "kernel.h"
/* Setting a Mac file's end further out leaves whatever was on the disk in between. Write zeros there. */
#pragma pack(2)
struct pb { char a[12]; void *done; short result; char *name; short vol, ref; char b, perm; int misc; char *buf; int want, got; short mode; int pos; char c[40]; };
#pragma pack()
extern short PBSetFPosSync(struct pb *), PBSetEOFSync(struct pb *), PBWriteSync(struct pb *);
int seteof(struct pb *p, char *zeros) {
	struct pb q; int i, old = p->misc, end = p->misc, n;
	for (i = 0; i < (int)sizeof q; i++) ((volatile char *)&q)[i] = 0;
	q.ref = p->ref; q.mode = 2;	/* counted from the end: where is that? */
	if (!PBSetFPosSync(&q)) old = q.pos;
	if (PBSetEOFSync(p) || old >= end) return 0;
	while (old < end) {
		n = ZEROS - (old & 511); if (n > end - old) n = end - old;
		q.buf = zeros; q.want = n; q.mode = 33; q.pos = old;
		if (PBWriteSync(&q)) { p->misc = old; PBSetEOFSync(p); p->result = q.result; break; }
		old += n;
	}
	return 0;
}
