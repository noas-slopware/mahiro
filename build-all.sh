#!/bin/sh
# compat library, then every package, into $W/stage. Stops at the first failure.
cd "$(dirname "$0")" || exit 1; W=${MT_WORK:-$HOME/.cache/g4-machten}; mkdir -p "$W/build"
one() { t=$(date +%s); L="$W/build/$1.log"; sh pkgs/$1/build.sh > "$L" 2>&1 && echo "$1 ok, $(($(date +%s) - t)) s" || { tail -n 12 "$L" | cut -c1-300; echo "FAILED: $1"; return 1; }; }
if [ "$1" ]; then for p; do one $p || exit 1; done; exit; fi
sh fetch.sh && sh toolchain/setup.sh && sh compat/build.sh || exit 1
# what a line needs is built by the lines above it
while read l; do P=; for p in $l; do one $p & P="$P $!"; done < /dev/null; for i in $P; do wait $i || exit 1; done; done <<'L'
zlib ncurses mbedtls bzip2 jpeg openssl locale
png dash less tcsh nano curl infozip
vim carl dropbear sftp bash perl sqlite macfile startx mtop
git xterm mosaic lynx tcltk
gnu coreutils
more rsync screen
python httpi nethack
hyfetch
L
# GCC and binutils for the Mac itself
L="$W/build/native.log"; sh toolchain/gcc/native.sh math binutils compiler libs > "$L" 2>&1 && echo "gcc ok" || { tail -n 12 "$L" | cut -c1-300; echo "FAILED: gcc"; exit 1; }
