#!/bin/sh
# all of coreutils, knowing about Mac files (macfork.h): cp, mv and install keep type, creator, Finder flags and both forks, for
# folders too, and what reads a file (cat, wc, sort, md5sum...) gets its data fork.
. "$(dirname "$0")/../common.sh"; src coreutils-9.13
sed -i "s,^#include <errno.h>,&\n#include <string.h>," lib/renameatu.c
sed -i "s,HAVE_LCHOWN$,0," src/copy.c  # no lchown: links belong to whoever makes them
sed -i "s,^#include <config.h>,&\n#include <sys/mount.h>," src/stat.c src/df.c
sed -i '/static_assert (alignof (STRUCT_STATVFS)/d' src/stat.c  # structs are packed to 2 bytes here, and the 750 reads words anywhere
sed -i 's/^#if LC_MESSAGES == 1729/#if 0/' lib/getlocalename_l-unsafe.c
cp $HERE/macfork.h src/; python3 -I $HERE/macfork.py && $CC $CFLAGS -c $HERE/macfork.c -o macfork.o || exit 1
fu_cv_sys_mounted_getmntinfo=yes FORCE_UNSAFE_CONFIGURE=1 ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --disable-nls --disable-threads --without-selinux --disable-acl --disable-xattr --disable-libcap --without-gmp --without-openssl --disable-year2038 --enable-no-install-program=stdbuf > conf.log 2>&1 || { tail -8 conf.log; exit 1; }
make $J SUBDIRS=. LIBS="$PWD/macfork.o" all > make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*|mtcc:' make.log | head -20; exit 1; }
mkdir -p $DEP/bin $DEP/man/man1
for p in $(make -s -f - show <<'M'
include Makefile
show: ; @echo $(bin_PROGRAMS)
M
); do
	n=${p##*/}; case $n in ginstall|stdbuf|coreutils) continue ;; esac
	cp src/$n "$DEP/bin/$n"; [ -f man/$n.1 ] && cp -f man/$n.1 $DEP/man/man1/$n.1
done
cp src/ginstall $DEP/bin/install; cp -f man/install.1 $DEP/man/man1/install.1; ls $DEP/bin | wc -l
