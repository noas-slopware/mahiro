#!/bin/sh
. "$(dirname "$0")/../common.sh"; src nano-9.4
CPPFLAGS="$CPPFLAGS" LIBS="-lncursesw" ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --infodir=$PREFIX/info --disable-nls --disable-libmagic --enable-utf8 --disable-dependency-tracking > conf.log 2>&1 || { tail -5 conf.log; exit 1; }
make $J > make.log 2>&1 && make install DESTDIR=$STAGE >> make.log 2>&1 || { grep -E 'error:|undefined|\*\*\*' make.log | head -20; exit 1; }; ls -la $DEP/bin/nano*
