#!/bin/sh
# Tcl and Tk 8.6, static (no dlopen). Tk's fonts are the X server's own: there is no Xft for MachTen's X11R6.
. "$(dirname "$0")/../common.sh"
src tcl8.6.19; sed -i 's/^#ifndef NEED_FAKE_RFC2553/#if !defined(NEED_FAKE_RFC2553) \&\& defined(IN6_IS_ADDR_V4MAPPED)/' unix/tclUnixSock.c; cd unix; LDFLAGS="$LDFLAGS -Wl,--stack,1048576" tcl_cv_strtod_buggy=ok tcl_cv_strstr_unbroken=ok tcl_cv_strtoul_unbroken=ok ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --disable-shared --disable-threads --disable-load --without-tzdata > conf.log 2>&1 || { tail -n 8 conf.log; exit 1; }
make $J binaries libraries > make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*' make.log | head -20; exit 1; }
make install-binaries install-libraries DESTDIR=$STAGE > inst.log 2>&1 || { tail inst.log; exit 1; }; ln -f $DEP/bin/tclsh8.6 $DEP/bin/tclsh
src tk8.6.19  # X's library has XSetIMValues but its header forgot it, and there is no Xkb
patch -s -p1 < "$HERE/tk-fonts.diff" || exit 1
sed -i 's/^#include "tkUnixInt.h"/&\nextern char *XSetIMValues(XIM, ...);/; s/InstantiateIMCallback, (XPointer) dispPtr/InstantiateIMCallback, (void *) dispPtr/; s/^#  define XkbOpenDisplay/#  define XkbSetDetectableAutoRepeat(D,B,S) 0\n&/' unix/tkUnixEvent.c
sed -i 's/^#  define XkbKeycodeToKeysym/#  define XkbKeysymToModifiers(D,S) 0\n&/' unix/tkUnixKey.c
cd unix; LDFLAGS="$LDFLAGS -Wl,--stack,1048576" ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --disable-shared --with-tcl=$B/tcl8.6.19/unix --disable-xft --disable-xss --x-includes=$W/cross/sysroot/usr/X11R6/include --x-libraries=$W/cross/sysroot/usr/X11R6/lib > conf.log 2>&1 || { tail -n 8 conf.log; exit 1; }
make $J binaries libraries > make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*' make.log | head -20; exit 1; }
make install-binaries install-libraries DESTDIR=$STAGE > inst.log 2>&1 || { tail inst.log; exit 1; }; ln -f $DEP/bin/wish8.6 $DEP/bin/wish; ls -la $DEP/bin/*sh8.6
