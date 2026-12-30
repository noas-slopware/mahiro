#!/bin/sh
# mkpatch.sh: after editing $W/gccwork/src, write what differs from Retro68's GCC and binutils to patches/
W=${MT_WORK:-$HOME/.cache/g4-machten}; P=$(cd "$(dirname "$0")" && pwd)/patches; cd "$W/gccwork" || exit 1
[ -d pristine/gcc ] || { mkdir -p pristine; tar -C pristine --strip-components=1 -xzf "$W/src/retro68-195f854.tar.gz" --wildcards '*/gcc' '*/binutils'; } || exit 1
for d in gcc binutils; do (cd src && diff -ruaP -x testsuite -x '*~' -x '*.orig' ../pristine/$d $d) | grep -avE '^(diff|Only in) ' | sed -E 's/^(---|\+\+\+) ([^\t]*)\t.*/\1 \2/; s#^--- \.\./pristine/#--- a/#; s#^\+\+\+ #+++ b/#' > "$P/$d.patch"; done
wc -l "$P"/*.patch
