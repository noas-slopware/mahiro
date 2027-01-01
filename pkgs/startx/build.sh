#!/bin/sh
# startx: X, which gets Tenon's server a window of its own first. mihari keeps the link of that name, and X looks there for the server
. "$(dirname "$0")/../common.sh"; D=$UDEP/X11R6/bin; mkdir -p $D && $CC $CFLAGS -Wall -o $D/X $HERE/X.c && ln -sf X $D/startx
