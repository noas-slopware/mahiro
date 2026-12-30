#!/bin/sh
# compat library, then every package, into $W/stage. Stops at the first failure.
cd "$(dirname "$0")" || exit 1; sh fetch.sh && sh toolchain/setup.sh && sh compat/build.sh || exit 1
W=${MT_WORK:-$HOME/.cache/g4-machten}; mkdir -p "$W/build"; for p in ${*:-dash zlib ncurses mbedtls less tcsh nano vim curl carl sftp dropbear perl git xterm locale jpeg png mosaic}; do echo "== $p"; t=$(date +%s); L="$W/build/$p.log"; sh pkgs/$p/build.sh > "$L" 2>&1 || { tail -30 "$L"; echo "FAILED: $p"; exit 1; }; echo "   ok, $(($(date +%s) - t)) s"; done
