#!/bin/sh
# build.sh [name...]: the GNU tools a configure script and a make expect
. "$(dirname "$0")/../common.sh"
one() {
	src $1; shift; q=$PREFIX; case $PWD in *make-*) q=/usr ;; esac
	find . -name getlocalename_l-unsafe.c -exec sed -i 's/^#if LC_MESSAGES == 1729/#if 0/' {} +
	# without pselect make wants to sleep in read, but its fifo was opened O_NONBLOCK, so it would spin
	case $PWD in *make-*) sed -i 's/^          js_type = js_fifo;/          fcntl (job_fds[0], F_SETFL, 0);\n&/' src/posixos.c; grep -q F_SETFL,\ 0 src/posixos.c || return 1 ;; esac
	case $PWD in *tar-*) sed -i 's/sigwait (&sigs, &n)/FATAL_ERROR ((0, 0, "no sigwait on MachTen"))/' src/checkpoint.c
		cp $HERE/../mactype.h src/ && sed -i -e '0,/^#include "common.h"$/s//&\n#include "mactype.h"/' \
			-e '/^extract_file (/,/^}/{s/^  int fd;$/&\n  unsigned char mac[16]; bool typed = false;/;s/^\tcount = blocking_write (fd, data_block->buffer, written);$/\tif (size == current_stat_info.stat.st_size) typed = mactype_of (data_block->buffer, written, mac);\n&/;s/^    close_error (file_name);$/&\n  if (typed \&\& ! to_command_option) mactype (file_name, mac, touch_option ? 0 : current_stat_info.mtime.tv_sec);/}' src/extract.c
		[ $(grep -cw typed src/extract.c) = 3 ] || return 1 ;; esac
	gl_cv_func_strcasecmp_works=yes gl_cv_func_fnmatch_posix=no gl_cv_func_fnmatch_gnu=no gl_cv_func_malloc_0_nonnull=1 gl_cv_func_realloc_0_nonnull=1 fu_cv_sys_mounted_getmntinfo=yes FORCE_UNSAFE_CONFIGURE=1 ./configure $HOST --prefix=$q --mandir=$q/man --infodir=$q/info --disable-nls --disable-threads --disable-year2038 --without-selinux --disable-dependency-tracking "$@" > conf.log 2>&1 || { echo "== $PWD"; tail -n 8 conf.log; return 1; }
	sed -i 's/^\(SUBDIRS = .*\) gnulib-tests/\1/' Makefile
	make $J MAKEINFO=true > make.log 2>&1 && make install MAKEINFO=true DESTDIR=$STAGE > inst.log 2>&1 || { echo "== $PWD"; grep -E 'rror:|undefined|\*\*\*|mtcc:' make.log inst.log | head -12; return 1; }
	echo "$PWD ok"
}
b() { case $1 in
	make) one make-4.4.1 --without-guile --disable-load ;;
	sed) one sed-4.10 --disable-acl ;;
	grep) one grep-3.12 --disable-perl-regexp ;;
	gawk) one gawk-5.4.2 --disable-extensions --disable-mpfr --disable-pma ;;
	findutils) one findutils-4.11.0 ;;
	diffutils) one diffutils-3.12 ;;
	patch) one patch-2.8 --disable-xattr ;;
	tar) one tar-1.35 --disable-acl --without-posix-acls --without-xattrs ;;
	gzip) one gzip-1.15 ;;
	xz) one xz-5.8.5 --disable-shared --enable-threads=no --disable-lzmadec --disable-lzmainfo ;;
	esac; }
for p in ${*:-make sed grep gawk findutils diffutils patch tar gzip xz}; do b $p; done
