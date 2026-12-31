#!/bin/sh
# SQLite: the sqlite3 program, the library, and what Python's sqlite3 is built with
. "$(dirname "$0")/../common.sh"; src sqlite-3.55.0
# //folder is a folder on the Mac disk
sed -i '/^static void appendAllPathElements($/,/^}/s/^  int j = 0;$/&\n  if( zPath[0]==47 \&\& zPath[1]==47 \&\& zPath[2]!=47 \&\& pPath->nUsed==0 ) pPath->zOut[pPath->nUsed++] = 47;/' sqlite3.c; grep -q 'zPath\[2\]!=47' sqlite3.c || exit 1
export LDFLAGS="$LDFLAGS -Wl,--stack,1048576"
F="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -D_BSD_SOURCE -include $HERE/nommap.h -DSQLITE_MAX_MMAP_SIZE=0 -DSQLITE_ENABLE_FTS5 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_MATH_FUNCTIONS -DSQLITE_ENABLE_COLUMN_METADATA -DSQLITE_DEFAULT_CACHE_SIZE=-1000 -DHAVE_USLEEP=1 -DHAVE_READLINK=1 -DHAVE_LSTAT=1 -DHAVE_LOCALTIME_R=0 -DHAVE_GMTIME_R=0"
$CC $CFLAGS $F -c sqlite3.c && "$AR" rcs libsqlite3.a sqlite3.o && $CC $CFLAGS $F $CPPFLAGS -I. -o sqlite3 shell.c libsqlite3.a $LDFLAGS -lz -lm || exit 1
mkdir -p $DEP/bin $DEP/lib $DEP/include $DEP/man/man1; cp -f sqlite3 $DEP/bin/; cp -f libsqlite3.a $DEP/lib/; cp -f sqlite3.h sqlite3ext.h $DEP/include/; cp -f sqlite3.1 $DEP/man/man1/; ls -l $DEP/bin/sqlite3
