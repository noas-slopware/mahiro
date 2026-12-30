# sourced by every pkgs/*/build.sh: cross environment for configure scripts
REPO=$(cd "$(dirname "$0")/../.." && pwd); W=${MT_WORK:-$HOME/.cache/g4-machten}; HERE=$(cd "$(dirname "$0")" && pwd)
PREFIX=/opt/saner; STAGE=$W/stage; B=$W/build; DEP=$STAGE$PREFIX; mkdir -p "$B" "$STAGE"
export CC="$REPO/toolchain/mtcc" CXX="$REPO/toolchain/mtc++" AR="$W/tc/bin/powerpc-apple-macos-ar" RANLIB="$W/tc/bin/powerpc-apple-macos-ranlib" NM="$W/tc/bin/powerpc-apple-macos-nm" LD="$W/tc/bin/powerpc-apple-macos-ld" STRIP=true
export CFLAGS="-O2 -w" CONFIG_SITE="$REPO/pkgs/config.site" CPPFLAGS="-I$DEP/include" LDFLAGS="-L$DEP/lib" PKG_CONFIG=false
HOST=--host=powerpc-apple-machten4; J=-j14
# unpack SRC(dir name in $W/w) fresh into $B and apply our patches
src() { S=$B/$1; mkdir -p "$S"; rsync -a --delete "$W/w/$1/" "$S/"; cd "$S" || exit 1; for p in "$HERE"/*.patch; do [ -f "$p" ] && { patch -s -p1 < "$p" || exit 1; }; done; :; }
