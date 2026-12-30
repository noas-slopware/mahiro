#!/bin/sh
. "$(dirname "$0")/../common.sh"; src lynx2.9.3
LIBS="-lssl -lcrypto -lz -lbz2" LDFLAGS="$LDFLAGS -Wl,--stack,1048576" ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --sysconfdir=$PREFIX/etc --with-screen=ncursesw --with-curses-dir=$DEP --with-ssl=$UDEP --with-zlib=$UDEP --with-bzlib=$DEP --enable-widec --disable-nls --disable-idna --disable-ipv6 --enable-default-colors --enable-color-style --with-build-cc=gcc > conf.log 2>&1 || { tail -n 8 conf.log; exit 1; }
sed -i "s,^#SSL_CERT_FILE.*,SSL_CERT_FILE:$PREFIX/etc/cacert.pem," lynx.cfg
make $J > make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*' make.log | head -20; exit 1; }
make install DESTDIR=$STAGE > inst.log 2>&1 || { tail inst.log; exit 1; }; ls -la $DEP/bin/lynx
