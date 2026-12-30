#!/bin/sh
# only sftp-server out of OpenSSH: Dropbear runs it for sftp and for scp without -O
. "$(dirname "$0")/../common.sh"; src openssh-10.7p1
CFLAGS="$CFLAGS -fpermissive" ./configure $HOST --prefix=$PREFIX --without-openssl --without-zlib-version-check --with-zlib=$UDEP --without-pam --without-shadow --disable-lastlog --disable-utmp --disable-utmpx --disable-wtmp --disable-wtmpx --without-hardening --without-stackprotect --without-pie --without-rpath --disable-security-key --disable-pkcs11 --with-sandbox=no --with-privsep-path=/var/empty > conf.log 2>&1 || { tail -8 conf.log; exit 1; }
make $J sftp-server > make.log 2>&1 || { grep -v mtcc make.log | grep -E 'rror:|undefined|\*\*\*' | head -20; exit 1; }
mkdir -p $DEP/libexec; cp sftp-server $DEP/libexec/; ls -la $DEP/libexec/sftp-server
