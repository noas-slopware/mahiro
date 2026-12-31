/* saner-random : at the start of MachTen, make /dev/random, /dev/urandom and /dev/zero and hand the kernel the
 * seed kept in /etc/dropbear/seed (the next one is in the file before this one is used).
 * Only a kernel with our fixes has these devices. Tenon's own runs wild when one of them is read, so without the
 * fixes they are removed again. saner-random -t : does the processor have a time base register? */
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
extern int mt_devrandom_kernel(void); int getentropy(void *, size_t);
static const struct { const char *name; int minor; } dev[] = { { "/dev/zero", 12 }, { "/dev/random", 3 }, { "/dev/urandom", 4 } };
int main(int c, char **v) {
	struct stat st; unsigned char seed[64]; int i, fd, bad = 0, ok = mt_devrandom_kernel(), entropy;
	if (c > 1 && !strcmp(v[1], "-t")) { unsigned t; __asm__ volatile ("mftb %0" : "=r" (t)); return 0; }
	if (geteuid()) { fprintf(stderr, "saner-random: only root can do this\n"); return 1; }
	/* first without the old nodes, so that the seed comes from the file and not from the unseeded device */
	for (i = 0; i < 3; i++) if (!lstat(dev[i].name, &st) && (!ok || i || !S_ISCHR(st.st_mode) || st.st_rdev != makedev(1, 12)) && unlink(dev[i].name)) { perror(dev[i].name); bad = 1; }
	if (!ok) { printf("no random device: this kernel does not have the fixes\n"); return 1; }
	if ((entropy = getentropy(seed, sizeof seed))) fprintf(stderr, "saner-random: no seed in /etc/dropbear/seed, so no /dev/random\n");
	umask(0);
	for (i = 0; i < (entropy ? 1 : 3); i++) if (lstat(dev[i].name, &st)) {
		/* root's alone until the seed is in */
		if (mknod(dev[i].name, S_IFCHR | (i ? 0600 : 0666), makedev(1, dev[i].minor))) { perror(dev[i].name); bad = 1; continue; }
		if (i && ((fd = open(dev[i].name, O_WRONLY)) < 0 || write(fd, seed + 32 * (i - 1), 32) != 32 || close(fd) || chmod(dev[i].name, 0666))) {
			perror(dev[i].name); unlink(dev[i].name); bad = 1;
		}
	}
	explicit_bzero(seed, sizeof seed);
	sync();
	return bad || entropy;
}
