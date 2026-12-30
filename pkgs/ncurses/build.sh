#!/bin/sh
. "$(dirname "$0")/../common.sh"; src ncurses-6.6
./configure $HOST --build=x86_64-pc-linux-gnu --prefix=$PREFIX --enable-widec --without-shared --without-debug --without-ada --without-cxx --without-cxx-binding --without-tests --without-manpages \
 --with-default-terminfo-dir=$PREFIX/share/terminfo --with-terminfo-dirs=$PREFIX/share/terminfo --with-fallbacks=xterm,xterm-256color,xterm-color,vt100,vt220,screen,ansi,linux --enable-overwrite --disable-stripping --with-build-cc=gcc --disable-db-install --without-pthread --disable-home-terminfo > conf.log 2>&1 || { tail -5 conf.log; exit 1; }
make $J > make.log 2>&1 && make install DESTDIR=$STAGE >> make.log 2>&1 || { grep -E 'rror' make.log | head; exit 1; }
for l in form menu panel ncurses; do ln -sf lib${l}w.a $DEP/lib/lib$l.a; done; ln -sf libncursesw.a $DEP/lib/libcurses.a; ls $DEP/lib $DEP/bin
