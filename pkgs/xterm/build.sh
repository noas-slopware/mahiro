#!/bin/sh
. "$(dirname "$0")/../common.sh"; src xterm-415
export CPPFLAGS="$CPPFLAGS -I$W/cross/sysroot/usr/X11R6/include" LDFLAGS="$LDFLAGS -Wl,--stack,524288" CFLAGS="-O2 -w -fpermissive -DCSRG_BASED -DUSE_POSIX_TERMIOS"
./configure $HOST --with-pkg-config=no --prefix=$PREFIX --mandir=$PREFIX/man --x-includes=$W/cross/sysroot/usr/X11R6/include --x-libraries=$W/cross/sysroot/usr/X11R6/lib --with-app-defaults=$PREFIX/share/app-defaults --enable-wide-chars --enable-256-color --enable-luit=no --disable-freetype --disable-setuid --disable-setgid --with-tty-group=no --disable-tek4014 --disable-sixel-graphics --disable-regis-graphics --disable-imake --without-xinerama --without-xpm --enable-doublechars --disable-session-mgt --with-terminal-type=xterm > conf.log 2>&1 || { tail -8 conf.log; exit 1; }
# --enable-luit=no only leaves it undefined, and then ptyx.h turns it on: UTF-8 would need a UTF-8 locale
sed -i 's|^/\* #undef OPT_LUIT_PROG \*/.*|#define OPT_LUIT_PROG 0|' xtermcfg.h; grep -q '^#define OPT_LUIT_PROG 0' xtermcfg.h || exit 1
make $J xterm resize > make.log 2>&1 || { grep -nE 'rror:|undefined|\*\*\*|mtcc' make.log | head -30; exit 1; }
ls -la xterm resize
make install-bin install-man DESTDIR=$STAGE > inst.log 2>&1 || { tail inst.log; exit 1; }
A=$DEP/share/app-defaults; mkdir -p $A; cp XTerm.ad $A/XTerm; cat "$HERE/XTerm.light" >> $A/XTerm
# "*customization: -color" (Tenon's .Xresources) asks for this one
{ echo '#include "XTerm"'; } > $A/XTerm-color; cp $A/XTerm-color $A/XTerm-mono
# fonts: Tenon has Latin and KS C 5601 ones, but nothing in Unicode
F=$DEP/share/fonts; mkdir -p $F; : > names
for f in 9x18 9x18B 18x18ko 18x18ja 6x13 6x13B 12x13ja 8x13 7x13 10x20; do $W/w/bdftopcf/bdftopcf -M -m -o $F/u$f.pcf $W/w/fontsrc/$f.bdf; echo "u$f.pcf $(sed -n 's/^FONT //p' $W/w/fontsrc/$f.bdf | head -1)" >> names; done
{ wc -l < names; cat names; } > $F/fonts.dir; ls -la $F | awk '{print $5,$9}'; ls $DEP/bin/*xterm* $DEP/bin/resize
