#!/bin/sh
# macfile: types, creators and resource forks. unstuff's StuffIt decoders with checks for broken archives, everything else is ours
. "$(dirname "$0")/../common.sh"; src unstuff-019c02e
mkdir -p $DEP/bin $DEP/man/man1 && $CC $CFLAGS -std=gnu17 -I. -o $DEP/bin/macfile $HERE/macfile.c -Wl,--stack,524288 && cp -f $HERE/macfile.1 $DEP/man/man1/
