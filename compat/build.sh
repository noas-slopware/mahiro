#!/bin/sh
# libmtcompat.a
cd "$(dirname "$0")" || exit 1; W=${MT_WORK:-$HOME/.cache/g4-machten}; O=$W/build/compat; mkdir -p "$O" "$W/lib"; S="sh ../toolchain/gcc/cross.sh sysroot"; $S
ls musl/*.c src/*.c | xargs -P 12 -I{} sh -c 'f={}; o='"$O"'/$(basename $f .c).o; ../toolchain/mtcc -std=gnu17 -w -include shim/features.h -Ishim -Imusl -c $f -o $o 2> $o.err || { echo "== $f"; grep error $o.err | head -3; exit 1; }' || exit 1
[ -f "$W/lib/libmtcompat.a" ] && mv "$W/lib/libmtcompat.a" "$W/lib/libmtcompat.old"
(cd "$O" && "$W/xc/bin/powerpc-apple-machten4-ar" crs "$W/lib/libmtcompat.a" *.o) && { [ -f "$W/lib/libatomic.a" ] || printf '!<arch>\n' > "$W/lib/libatomic.a"; }; $S; ls "$O"/*.o | wc -l
