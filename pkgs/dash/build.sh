#!/bin/sh
# MachTen's /bin/sh hands "sh -c cmd name args" its name as $1, which breaks git (ssh, hooks, aliases, editors)
. "$(dirname "$0")/../common.sh"; src dash-0.5.13.6
CC_FOR_BUILD=gcc ./configure $HOST --build=x86_64-pc-linux-gnu --prefix=$PREFIX --mandir=$PREFIX/man --enable-static=no > conf.log 2>&1 || { tail -8 conf.log; exit 1; }
sed -i "s,^#define HAVE_ALIAS_ATTRIBUTE.*,," config.h  # XCOFF has no aliases
make $J CC_FOR_BUILD=gcc CFLAGS_FOR_BUILD=-O1 CPPFLAGS_FOR_BUILD= LDFLAGS_FOR_BUILD= > make.log 2>&1 && make install DESTDIR=$STAGE >> make.log 2>&1 || { grep -nE 'rror:|undefined|\*\*\*|mtcc:' make.log | head -20; exit 1; }
ls -la $DEP/bin/dash
