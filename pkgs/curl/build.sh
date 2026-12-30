#!/bin/sh
. "$(dirname "$0")/../common.sh"; src curl-8.24.0
LDFLAGS="$LDFLAGS -Wl,--stack,524288" ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --disable-shared --with-mbedtls=$DEP --with-zlib=$UDEP --with-ca-bundle=$PREFIX/etc/cacert.pem --without-ca-path --without-libpsl --without-brotli --without-zstd --without-nghttp2 --without-libidn2 --without-libssh2 \
 --disable-ipv6 --disable-threaded-resolver --disable-ldap --disable-ldaps --disable-rtsp --disable-dict --disable-telnet --disable-tftp --disable-pop3 --disable-imap --disable-smtp --disable-mqtt --disable-manual --disable-docs --disable-ntlm --disable-unix-sockets --disable-socketpair --enable-optimize > conf.log 2>&1 || { tail -8 conf.log; exit 1; }
make $J > make.log 2>&1 && make install DESTDIR=$STAGE >> make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*|mtcc' make.log | head -20; exit 1; }
mkdir -p $DEP/etc; cp $W/src/cacert.pem $DEP/etc/; tail -30 conf.log | grep -E 'SSL|zlib|Protocols|Features|CA|resolver'; ls -la $DEP/bin/curl
