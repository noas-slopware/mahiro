#!/bin/sh
# zip and unzip, with Debian's security fixes
. "$(dirname "$0")/../common.sh"
deb() { while read p; do case $p in ''|\#*) ;; *) patch -s -p1 < "$W/w/$1/patches/$p" || exit 1 ;; esac; done < "$W/w/$1/patches/series"; }
src zip-3.0; deb zip-debian
F="-DUNIX -DNO_LCHOWN -DNO_LCHMOD -DHAVE_DIRENT_H -DHAVE_TERMIOS_H -DUIDGID_NOT_16BIT -DBZIP2_SUPPORT $CPPFLAGS"
make $J -f unix/Makefile CC="$CC" BIND="$CC" AS="$CC -c" CPP="$CC -E" CFLAGS="$CFLAGS -std=gnu89 -I. $F" LFLAGS1="$LDFLAGS" LFLAGS2=-lbz2 LN=ln zips > make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*' make.log | head; exit 1; }
mkdir -p $DEP/bin $DEP/man/man1; cp zip zipcloak zipnote zipsplit $DEP/bin/; cp man/zip.1 man/zipcloak.1 man/zipnote.1 man/zipsplit.1 $DEP/man/man1/
src unzip-6.0; deb unzip-debian
F="-DUNIX -DNO_LCHOWN -DNO_LCHMOD -DHAVE_DIRENT_H -DHAVE_TERMIOS_H -DBSD4_4 -DUSE_BZIP2 -DUNICODE_SUPPORT -DUNICODE_WCHAR -DUTF8_MAYBE_NATIVE $CPPFLAGS"
make $J -f unix/Makefile CC="$CC" LD="$CC" AS="$CC -c" CF="$CFLAGS -std=gnu89 -Wno-incompatible-pointer-types -I. $F" LF2="$LDFLAGS" L_BZ2=-lbz2 LN=ln unzips > make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*' make.log | head; exit 1; }
cp unzip funzip unzipsfx $DEP/bin/; ln -f $DEP/bin/unzip $DEP/bin/zipinfo; cp man/unzip.1 man/funzip.1 man/zipinfo.1 $DEP/man/man1/; ls -la $DEP/bin/*zip*
