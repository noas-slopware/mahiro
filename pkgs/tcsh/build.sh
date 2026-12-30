#!/bin/sh
. "$(dirname "$0")/../common.sh"; src tcsh-6.24.16
sed -i 's/^  \*-\*-darwin\*) *:/  *-*-machten*) :\n        tcsh_config_file=bsd4.4\n        ;; #(\n&/' configure
# our ncurses instead of Tenon's libterm: it knows the terminals of this century
ac_cv_search_tgetent=-lncursesw LIBS=-lncursesw ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --disable-nls-catalogs --disable-nls > conf.log 2>&1 || { tail -5 conf.log; exit 1; }
make $J CC_FOR_GETHOST="gcc -w" > make.log 2>&1 && make install DESTDIR=$STAGE >> make.log 2>&1 || { grep -E 'error:|undefined|\*\*\*' make.log | head -20; exit 1; }; ls -la $DEP/bin/tcsh*
