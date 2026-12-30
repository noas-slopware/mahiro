#!/bin/sh
. "$(dirname "$0")/../common.sh"; src bzip2-1.0.8
make $J CC="$CC" AR="$AR" RANLIB="$RANLIB" CFLAGS="$CFLAGS -DBZ_UNIX" libbz2.a bzip2 bzip2recover > make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*' make.log | head; exit 1; }
mkdir -p $DEP/bin $DEP/lib $DEP/include $DEP/man/man1; cp bzlib.h $DEP/include/; cp libbz2.a $DEP/lib/; cp bzip2 bzip2recover $DEP/bin/; cp bzip2.1 $DEP/man/man1/
cd $DEP/bin && ln -f bzip2 bunzip2 && ln -f bzip2 bzcat; ls -la bzip2
