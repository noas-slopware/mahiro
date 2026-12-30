#!/bin/sh
. "$(dirname "$0")/../common.sh"; src zlib-1.4
CHOST=powerpc-apple-machten4 ./configure --static --prefix=$PREFIX && make $J libz.a minigzip example && make install DESTDIR=$STAGE
