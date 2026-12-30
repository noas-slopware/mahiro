#!/bin/sh
# compat library, then every package, into $W/stage. Stops at the first failure.
cd "$(dirname "$0")" || exit 1; sh fetch.sh && sh toolchain/setup.sh && sh compat/build.sh || exit 1
for p in ${*:-dash zlib ncurses mbedtls less tcsh nano vim curl carl sftp dropbear perl git xterm locale jpeg png mosaic}; do echo "== $p"; t=$(date +%s); sh pkgs/$p/build.sh > /tmp/mt-$p.log 2>&1 || { tail -30 /tmp/mt-$p.log; echo "FAILED: $p"; exit 1; }; echo "   ok, $(($(date +%s) - t)) s"; done
