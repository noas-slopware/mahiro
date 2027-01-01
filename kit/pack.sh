#!/bin/sh
# pack.sh: cut the packages, and put what goes to the Mac in $W/dist (copy that folder over, then run "sh setup" in it as root)
cd "$(dirname "$0")" || exit 1; W=${MT_WORK:-$HOME/.cache/g4-machten}; D=$W/dist; U=$W/stage/usr; S=$U/local; R=$W/repo
mkdir -p "$D/packages" "$S/sbin" "$S/etc" "$S/share/doc/saner"
../toolchain/mtcc -O2 -w newseed.c -o "$S/sbin/newseed" && ../toolchain/mtcc -O2 -w saner-random.c -o "$S/sbin/saner-random" && cp ../tenon-fixes/fix-* "$S/sbin/" && chmod 755 "$S"/sbin/fix-* || exit 1
cp home/saner.csh home/saner.sh home/light.sed home/xinitrc.sed home/Xresources.light home/Xmodmap "$S/etc/"; cp ../README.md "$S/share/doc/saner/README"
cp ../pkgman/mihari "$S/bin/mihari"; chmod 755 "$S/bin/mihari"
# Tenon's /bin/sh doesn't know ${0##*/}, so scripts run with dash. And egrep and fgrep don't need to complain
find "$S/bin" "$S/sbin" "$S/libexec" -type f -size -200k -exec grep -IlE -m1 '^#! ?/bin/sh' {} + | while read f; do sed -i '1s,^#! */bin/sh,#!/usr/local/bin/dash,' "$f"; done
sed -i '/obsolescent/d; /^cmd=/d' "$S/bin/egrep" "$S/bin/fgrep"
../toolchain/selfloop.py "$U" && ../pkgs/mkrepo.py "$@" || exit 1; [ "$1" = -n ] && exit
s() { sum "$1" | awk '{print $1+0, $2+0}'; }
# the packages in the order they go in, with checksums. Python and mihari come a second time as a plain tar, to begin with
python3 -I - "$R/index.json" > "$D/list" <<'P'
import json, sys
i = json.load(open(sys.argv[1]))["packages"]; done = []
def add(n):
	for d in i[n].get("needs", []): add(d)
	if n not in done: done.append(n)
for n in ["mihari", *i]: add(n)  # what a package needs goes in before it
print("\n".join(i[n]["file"] for n in done))
P
rsync -a --delete --delete-excluded --include-from="$D/list" --exclude="*" "$R/" "$D/packages/"
tar czf "$D/start.tgz" -C "$U" --format=ustar --owner=0 --group=0 --mode=go-w local/bin/python3.15 local/bin/mihari local/lib/python3.15; s "$D/start.tgz" > "$D/start.sum"
s "$S/bin/python3.15" >> "$D/start.sum"
for f in $(cat "$D/list"); do echo "$(s "$D/packages/$f") $f"; done > "$D/packages.sum"
cp setup ../tenon-fixes/fix-otsocketlib "$D/"; find "$U" -name '* *' | head; du -sh "$D"; ls -la "$D"
