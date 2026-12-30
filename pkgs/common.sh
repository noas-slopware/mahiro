# sourced by every pkgs/*/build.sh: cross environment for configure scripts
REPO=$(cd "$(dirname "$0")/../.." && pwd); W=${MT_WORK:-$HOME/.cache/g4-machten}; HERE=$(cd "$(dirname "$0")" && pwd)
XT=$W/xc/bin/powerpc-apple-machten4
# like Floodgap does it: what replaces a part of the system (perl, zlib, OpenSSL, make) goes to /usr, the rest to /usr/local
PREFIX=/usr/local; STAGE=$W/stage; B=$W/build; DEP=$STAGE$PREFIX; UDEP=$STAGE/usr; mkdir -p "$B" "$STAGE"
export CC="$REPO/toolchain/mtcc" CXX="$REPO/toolchain/mtc++" AR="$XT-ar" RANLIB="$XT-ranlib" NM="$XT-nm" LD="$XT-ld" STRIP=true
export CFLAGS="-O2 -w" CONFIG_SITE="$REPO/pkgs/config.site" CPPFLAGS="-I$DEP/include -I$DEP/include/ncursesw -I$UDEP/include" LDFLAGS="-L$DEP/lib -L$UDEP/lib" PKG_CONFIG=false
HOST=--host=powerpc-apple-machten4; J=-j14
# unpack SRC(dir name in $W/w) fresh into $B and apply our patches
src() { S=$B/$1; mkdir -p "$S"; rsync -a --delete "$W/w/$1/" "$S/"; cd "$S" || exit 1; for p in "$HERE"/*.patch; do [ -f "$p" ] && { patch -s -p1 < "$p" || exit 1; }; done; :; }
