#include "kernel.h"
/* descriptors passed over unix sockets: Tenon's sbappendcontrol() was empty */
int appendcontrol(struct sockbuf *sb, struct mbuf *m0, struct mbuf *c) {
	struct mbuf *m, *n; int len = 0, a = sb->hiwat - sb->cc, b = sb->mbmax - sb->mbcnt;
	for (n = c;; n = n->next) { len += n->len; if (!n->next) break; }
	for (m = m0; m; m = m->next) len += m->len;
	if (len > (a < b ? a : b)) return 0;
	n->next = m0;
	for (m = c; m; m = m->next) { sb->cc += m->len; sb->mbcnt += 256; if (m->flags & 1) sb->mbcnt += m->extsize; }
	if ((n = sb->mb)) { while (n->nextpkt) n = n->nextpkt; n->nextpkt = c; } else sb->mb = c;
	return 1;
}
/* nobody asked for what came with the data: close passed descriptors instead of losing them */
void unwanted(struct mbuf *m, void (**dom)(struct mbuf *)) {
	struct mbuf *n = m->nextpkt;
	if (m->type != 14 || !dom[4] || ((int *)m->data)[2] != 1) return;
	m->nextpkt = 0; dom[4](m); m->nextpkt = n;
}
/* unp_externalize() in UnixLib stops the kernel, unless fix-kernel has been there: then an error is better */
int externalize(struct mbuf *m, void (**dom)(struct mbuf *)) {
	u32 *code = *(u32 **)dom[3];
	if (code[0x88 / 4] == 0x90610038) return ((int (*)(struct mbuf *))dom[3])(m);
	unwanted(m, dom); m->len = 0;
	return 45;
}
