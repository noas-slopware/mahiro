#!/bin/sh
# fetch.sh: every source in pkgs/sources.txt, checksum checked, unpacked into $W/w. What is there already stays.
cd "$(dirname "$0")" || exit 1; W=${MT_WORK:-$HOME/.cache/g4-machten}; mkdir -p "$W/src" "$W/w"; T=$(printf '\t')
grep -v '^#' pkgs/sources.txt | while IFS=$T read -r d sum url; do
	case $d in cacert.pem) f=$W/src/$d ;; retro68*|bash53-*) f=$W/src/$d; [ $d = ${d#retro} ] || f=$f.tar.gz ;; *) f=$W/src/${url##*/}; [ -d "$W/w/$d" ] && continue ;; esac
	ok() { echo "$sum  $f" | sha256sum -c --status 2>/dev/null; }
	ok || { curl -fsSL -o "$f" "$url" && ok; } || { echo "$d: download failed or wrong checksum"; exit 1; }
	case $d in cacert.pem|retro68*|bash53-*) ;; *) false ;; esac || { mkdir "$W/w/$d" && case $f in *.whl) python3 -m zipfile -e "$f" "$W/w/$d" ;; *) tar -C "$W/w/$d" --strip-components=1 -xf "$f" ;; esac; } || exit 1
	echo "$d"
done || exit 1
# runs on this machine, makes xterm's fonts
[ -x "$W/w/bdftopcf/bdftopcf" ] || (cd "$W/w/bdftopcf" && ./configure > b.log 2>&1 && make >> b.log 2>&1) || { tail "$W/w/bdftopcf/b.log"; exit 1; }
