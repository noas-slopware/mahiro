#!/bin/sh
# mtop: top for both halves of the Mac
. "$(dirname "$0")/../common.sh"; mkdir -p $DEP/bin && $CC $CFLAGS -Wall -Wno-misleading-indentation $CPPFLAGS -o $DEP/bin/mtop $HERE/mtop.c $LDFLAGS -lncursesw
