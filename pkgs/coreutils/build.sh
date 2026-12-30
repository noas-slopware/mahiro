#!/bin/sh
# all of coreutils. GNU's cp, mv and install drop the Mac half of a file (its resource fork), so they are gcp, gmv and
# ginstall, and Tenon's stay cp, mv and install.
. "$(dirname "$0")/../common.sh"; src coreutils-9.13
sed -i "s,^#include <errno.h>,&\n#include <string.h>," lib/renameatu.c
sed -i "s,HAVE_LCHOWN$,0," src/copy.c  # no lchown: links belong to whoever makes them
sed -i "s,^#include <config.h>,&\n#include <sys/mount.h>," src/stat.c src/df.c
sed -i '/static_assert (alignof (STRUCT_STATVFS)/d' src/stat.c  # structs are packed to 2 bytes here, and the 750 reads words anywhere
sed -i 's/^#if LC_MESSAGES == 1729/#if 0/' lib/getlocalename_l-unsafe.c
fu_cv_sys_mounted_getmntinfo=yes FORCE_UNSAFE_CONFIGURE=1 ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --disable-nls --disable-threads --without-selinux --disable-acl --disable-xattr --disable-libcap --without-gmp --without-openssl --disable-year2038 --enable-no-install-program=stdbuf > conf.log 2>&1 || { tail -8 conf.log; exit 1; }
make $J SUBDIRS=. all > make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*|mtcc:' make.log | head -20; exit 1; }
mkdir -p $DEP/bin $DEP/man/man1
for p in $(make -s -f - show <<'M'
include Makefile
show: ; @echo $(bin_PROGRAMS)
M
); do
	n=${p##*/}; case $n in ginstall|stdbuf|coreutils) continue ;; cp|mv) t=g$n ;; *) t=$n ;; esac
	cp src/$n "$DEP/bin/$t"; [ -f man/$n.1 ] && cp man/$n.1 $DEP/man/man1/$t.1
done
cp src/ginstall $DEP/bin/ginstall; cp man/install.1 $DEP/man/man1/ginstall.1; ls $DEP/bin | wc -l
