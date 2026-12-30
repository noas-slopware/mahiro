#!/bin/sh
. "$(dirname "$0")/../common.sh"; src libpng-1.6.50
./configure $HOST --prefix=$PREFIX --disable-shared --disable-powerpc-vsx > conf.log 2>&1 || { tail -8 conf.log; exit 1; }
make $J libpng16.la > make.log 2>&1 || { grep -E 'rror:|\*\*\*' make.log | head; exit 1; }
cp .libs/libpng16.a $DEP/lib/libpng.a && cp png.h pngconf.h pnglibconf.h $DEP/include/ && ls -la $DEP/lib/libpng.a
