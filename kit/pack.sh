#!/bin/sh
# pack.sh: what goes to the Mac, out of the stage, into $W/dist (copy that folder over, then run "sh setup" in it as root)
cd "$(dirname "$0")" || exit 1; W=${MT_WORK:-$HOME/.cache/g4-machten}; D=$W/dist; S=$W/stage/opt/saner; mkdir -p "$D"
../toolchain/mtcc -O2 -w newseed.c -o "$S/sbin/newseed" || exit 1
cp ../tenon-fixes/fix-otsocketlib "$S/sbin/"; chmod 755 "$S/sbin/fix-otsocketlib"
cp home/env.csh home/env.sh home/light.sed home/xinitrc.sed home/Xresources.light home/Xmodmap "$S/etc/"; cp ../README.md "$S/README" 2>/dev/null
tar cf "$D/saner.tar" -C "$W/stage/opt" --format=ustar --owner=0 --group=0 --mode=go-w --exclude='saner/lib/*.a' --exclude='saner/lib/*.la' --exclude=saner/lib/pkgconfig --exclude=saner/lib/cmake --exclude=saner/include --exclude='saner/bin/*-config' --exclude=saner/share/perl5 --exclude=saner/share/gitweb --exclude=saner/share/aclocal --exclude=saner/share/applications --exclude=saner/share/icons --exclude=saner/share/bash-completion saner || exit 1
gzip -9n < "$D/saner.tar" > "$D/saner.tgz"; s() { sum "$1" | awk '{print $1+0, $2+0}'; }; s "$D/saner.tgz" > "$D/saner.sum"
(cd "$S" && find bin sbin libexec -type f -links -9 | sort | while read f; do [ "$(head -c4 "$f")" = 'Joy!' ] && echo "$(s "$f") $f"; done) > "$D/files.sum"
cp setup "$D/setup"; rm -f "$D/saner.tar"; find "$S" -name '* *' | head; ls -la "$D"; wc -l < "$D/files.sum"
