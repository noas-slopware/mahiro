#!/bin/sh
# OpenSSL 3.5 (long-term support): static, no threads, no assembler. Random numbers come from the seed file, through getentropy.
. "$(dirname "$0")/../common.sh"; src openssl-3.5.10
sed -i 's/^#if !defined(__DragonFly__) && !defined(__NetBSD__)/& \&\& !defined(__MACHTEN__)/; s/^#elif defined(__wasi__)/#elif defined(__MACHTEN__) || defined(__wasi__)/' providers/implementations/rands/seeding/rand_unix.c
unset CPPFLAGS CXX; LDFLAGS="-Wl,--stack,524288" CFLAGS="-O2 -w -DB_ENDIAN" ./Configure BSD-generic32 --prefix=/usr --openssldir=$PREFIX/etc/ssl --libdir=lib no-shared no-threads no-dso no-module no-engine no-async no-tests no-docs no-ui-console no-secure-memory no-quic no-legacy no-afalgeng --with-rand-seed=getrandom > conf.log 2>&1 || { tail -n 8 conf.log; exit 1; }
make $J > make.log 2>&1 && make install_sw DESTDIR=$STAGE > inst.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*|mtcc:' make.log | head -20; exit 1; }
mkdir -p $DEP/etc/ssl; ln -sf ../cacert.pem $DEP/etc/ssl/cert.pem
"$REPO/toolchain/tenonar.py" $UDEP/lib/libssl.a $UDEP/lib/libcrypto.a
