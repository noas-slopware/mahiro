#!/bin/sh
. "$(dirname "$0")/../common.sh"; src jpeg-9f
./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --disable-shared > conf.log 2>&1 || { tail -8 conf.log; exit 1; }
make $J libjpeg.la > make.log 2>&1 || { grep -E 'rror:|\*\*\*' make.log | head; exit 1; }
cp .libs/libjpeg.a $DEP/lib/ && cp jpeglib.h jconfig.h jmorecfg.h jerror.h $DEP/include/ && ls -la $DEP/lib/libjpeg.a
