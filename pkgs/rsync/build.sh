#!/bin/sh
. "$(dirname "$0")/../common.sh"; src rsync-3.5.3; export LDFLAGS="$LDFLAGS -Wl,--stack,1048576"; CFLAGS="$CFLAGS -DO_NOFOLLOW=0 -DAT_REMOVEDIR=0x200"  # neither exists, nor openat
python3 -I - "$HERE/../mactype.h" <<'P' || exit 1
import sys
def r(p, *prs):
	s = open(p).read()
	for a, b in prs: assert s.count(a) == 1, (p, a, s.count(a)); s = s.replace(a, b)
	open(p, 'w').write(s)
# without fstatat the folder's descriptor is no use
r('flist.c', ('#ifdef HAVE_DIRFD\n\t/* Let the per-entry', '#if defined HAVE_DIRFD && defined AT_FDCWD\n\t/* Let the per-entry'))
# The receiver waits for SIGUSR2 at the end. When that comes between the check for it and the poll, the poll sleeps for a
# minute. MachTen changes processes in system calls, so that's nearly every time. The signal writes to a pipe now, and poll sees that.
r('main.c', ('	got_sigusr2 = 1;\n', '	int e = errno;\n	got_sigusr2 = 1;\n	if (sigusr2_pipe[1] >= 0) write(sigusr2_pipe[1], "", 1);\n	errno = e;\n'),
 ('extern volatile sig_atomic_t got_sigusr2;\n', 'extern volatile sig_atomic_t got_sigusr2;\nextern int sigusr2_pipe[2];\n'),
 ('	if (pid == 0) {\n		am_receiver = 1;\n', '	if (pid == 0) {\n		if (pipe(sigusr2_pipe) < 0) sigusr2_pipe[0] = sigusr2_pipe[1] = -1;\n		else { set_nonblocking(sigusr2_pipe[0]); set_nonblocking(sigusr2_pipe[1]); }\n		am_receiver = 1;\n'))
r('io.c', ('volatile sig_atomic_t got_sigusr2 = 0;', 'int sigusr2_pipe[2] = { -1, -1 };\nvolatile sig_atomic_t got_sigusr2 = 0;'),
 ('	struct pollfd pfds[4];', '	struct pollfd pfds[5];'),
 ('		cnt = poll(pfds, npfds, timeout);\n', '		if (sigusr2_pipe[0] >= 0) { pfds[npfds].fd = sigusr2_pipe[0]; pfds[npfds].events = POLLIN; pfds[npfds].revents = 0; }\n		cnt = poll(pfds, npfds + (sigusr2_pipe[0] >= 0), timeout);\n'))
# Both sides of a fork free the file list. Tenon's libc gives a big block back to the system each time, the second time out of the
# hands of whoever has it now, and the Mac freezes. tenon-fixes/fix-libc is the cure; this keeps rsync safe on a libc without it.
r('main.c', ('	raise_fd_limit();\n\n#ifdef HAVE_SIGACTION', '	{ extern unsigned malloc_icb[]; malloc_icb[28] = 0x7fffffff; }  /* no block is big */\n	raise_fd_limit();\n\n#ifdef HAVE_SIGACTION'))
# Mac files: the type has to get onto the disk, and there can be no holes in the stream
open('mactype.h', 'w').write(open(sys.argv[1]).read())
r('fileio.c', ('int write_file(int f, int use_seek, OFF_T offset, const char *buf, int len)\n{\n\tint ret = 0;\n', '#include "mactype.h"\nstatic int mac_typed; static unsigned char mac_info[16];\nvoid mac_finish(const char *file) { if (mac_typed) mactype(file, mac_info, 0); }\nint write_file(int f, int use_seek, OFF_T offset, const char *buf, int len)\n{\n\tint ret = 0;\n\tif (offset == 0) mac_typed = mactype_of(buf, len, mac_info);\n'),
 ('\t\tif (sparse_files > 0) {\n\t\t\t/* write_sparse', '\t\tif (sparse_files > 0 && !mac_typed) {\n\t\t\t/* write_sparse'))
r('receiver.c', ('\t\t\t\tgoto report_write_error;\n\t\t} else if (flush_write_file(fd) < 0) {', '\t\t\t\tgoto report_write_error;\n\t\t}\n\t\tif (flush_write_file(fd) < 0) {'))
r('rsync.c', ('int finish_transfer(', 'extern void mac_finish(const char *);\nint finish_transfer('), ('\toperator_path_resolve = 1;\n\tret = set_file_attrs(fnametmp, file, NULL, fnamecmp, attr_flags);', '\tif (!dry_run && file->len32) mac_finish(fnametmp);\n\toperator_path_resolve = 1;\n\tret = set_file_attrs(fnametmp, file, NULL, fnamecmp, attr_flags);'),
 ('  do_set_file_attrs:\n', '  do_set_file_attrs:\n\tif (!dry_run && file->len32) mac_finish(fnametmp);\n'))
P
ac_cv_func_innetgr=no rsync_cv_HAVE_SOCKETPAIR=yes rsync_cv_can_hardlink_special=no rsync_cv_can_hardlink_symlink=no rsync_cv_MKNOD_CREATES_FIFOS=no rsync_cv_MKNOD_CREATES_SOCKETS=no ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --with-included-popt --with-included-zlib=no --disable-xxhash --disable-lz4 --disable-zstd --disable-openssl --disable-ipv6 --disable-idn --disable-md2man --disable-acl-support --disable-xattr-support --disable-roll-simd --disable-locale > conf.log 2>&1 || { tail -n 8 conf.log; exit 1; }
make $J > make.log 2>&1 && make install DESTDIR=$STAGE > inst.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*|mtcc:' make.log inst.log | head -20; exit 1; }; sed -i '1s,.*,#!/usr/local/bin/bash,' $DEP/bin/rsync-ssl; ls -l $DEP/bin/rsync
