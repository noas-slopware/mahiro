#!/bin/sh
# UTF-8 for programs that use MachTen's own libc. Ours have it built in (compat/).
. "$(dirname "$0")/../common.sh"; mkdir -p $B/locale
python3 "$HERE/mkutf8.py" $B/locale/utf8.src $B/locale/utf8.bin || exit 1
for l in en_US ko_KR ja_JP; do mkdir -p $DEP/share/locale/$l.UTF-8; cp $B/locale/utf8.bin $DEP/share/locale/$l.UTF-8/LC_CTYPE; done
