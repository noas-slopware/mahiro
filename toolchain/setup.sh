#!/bin/sh
# setup.sh: finish an unpacked compiler. $W/tc is /Retro68-build/toolchain from the image ghcr.io/autc04/retro68 (GCC 16.1):
#   c=$(docker create ghcr.io/autc04/retro68); docker cp $c:/Retro68-build/toolchain $W/tc; docker rm $c
W=${MT_WORK:-$HOME/.cache/g4-machten}; cd "$(dirname "$0")" || exit 1
g++ -O1 -w -fPIC -shared -fno-rtti -I"$W/tc/lib/gcc/powerpc-apple-macos/16.1.0/plugin/include" wchar.cc -o "$W/tc/wchar.so"
[ -f "$W/lib/libc.a" ] || ./mklibs.py  # link libraries out of MachTen's own ones
