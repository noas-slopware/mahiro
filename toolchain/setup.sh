#!/bin/sh
# setup.sh: the cross compiler in $W/xc, from Retro68's GCC 16.1 and binutils (they know PowerPC Mac code) and patches/.
# Needs MachTen's own headers and libraries in $W/cross/sysroot, see the README. Skips what is already built.
W=${MT_WORK:-$HOME/.cache/g4-machten}; cd "$(dirname "$0")" || exit 1; S=$W/gccwork/src; X=$W/xc/bin/powerpc-apple-machten4
if [ ! -f "$S/.patched" ]; then
	mkdir -p "$S" && tar -C "$S" --strip-components=1 -xzf "$W/src/retro68-195f854.tar.gz" --wildcards --exclude='*/gcc/gcc/testsuite/*' '*/gcc' '*/binutils' || exit 1
	cat patches/binutils.patch patches/gcc.patch | patch -s -p1 -d "$S" && touch "$S/gcc/gcc/config/rs6000/machten.opt.urls" "$S/.patched" || exit 1
fi
[ -x "$X-ld" ] || sh gcc/cross.sh binutils || exit 1
[ -f "$W/lib/libc.a" ] || ./mklibs.py || exit 1  # link libraries out of MachTen's own ones
[ -x "$X-g++" ] || sh gcc/cross.sh sysroot compiler || exit 1
[ -f "$W/xc/powerpc-apple-machten4/lib/libstdc++.a" ] || { CC= sh ../compat/build.sh && sh gcc/cross.sh libs; }
