#!/bin/sh
# NetHack 5: its data files are made by a NetHack for this machine, then the game itself for MachTen
. "$(dirname "$0")/../common.sh"; src nethack-5.0.0
mkdir -p lib && cp -r $W/w/lua-5.4.8 lib/
sed -i 's|^extern char \*tparm();|extern char *tparm(const char *, ...);|' win/tty/termcap.c
D=$PREFIX/lib/nethack
# BSD instead of SYSV, and nothing of the game's own in the shared folder: the script below gives everybody a playground
sed -i -e 's,^/\* #define BSD 1 \*/.*,#define BSD 1,' -e '/^#define SYSV /d' -e '/^#define SVR4 /d' -e '/^#define NETWORK /d' -e '/^#define mem[a-z]*(.*bcopy\|^#define mem[a-z]*(.*bcmp\|^#define str[r]*chr r*index/d' -e 's,^/\* #define TIMED_DELAY \*/.*,#define TIMED_DELAY,' -e 's,/usr/ucb/Mail,/usr/bin/mail,' include/unixconf.h
sed -i -e "s,^#define SYSCF_FILE \"sysconf\",#define SYSCF_FILE \"$D/sysconf\"," -e 's,^#define COMPRESS "/usr/bin/compress",#define COMPRESS "/usr/local/bin/gzip",' -e 's,^#define COMPRESS_EXTENSION ".Z",#define COMPRESS_EXTENSION ".gz",' include/config.h  # Tenon's compress asks "overwrite /dev/stdout?"
# When a connection drops, MachTen sends a hangup to the shell only. The game just reads the end of the file, takes it for Escape and asks again for ever
sed -i 's,iflags.term_gone = 1;,iflags.term_gone = 1; if (!program_state.done_hup) hangup(0);,' win/tty/wintty.c
H=$PWD/zhost; mkdir zhost && cp -r [!z]* zhost/ || exit 1  # src unpacks afresh, so this is always new
(unset CC CXX AR RANLIB NM LD STRIP CFLAGS CPPFLAGS LDFLAGS CONFIG_SITE; cd $H && sed -i -e 's,^#define BSD 1,#define SYSV,' include/unixconf.h && cd sys/unix && sh setup.sh hints/linux-minimal && cd ../.. && make WINTTYLIB=-lncursesw > host.log 2>&1) || { tail $H/host.log; exit 1; }
cp $H/include/nhlua.h include/; (cd $H/include && for f in *; do [ -e "$OLDPWD/include/$f" ] || cp "$f" "$OLDPWD/include/"; done)
make $J -C lib/lua-5.4.8/src CC="$CC" AR="$AR rcu" RANLIB="$RANLIB" CFLAGS="$CFLAGS -DLUA_USE_POSIX" MYLIBS= a > lua.log 2>&1 || { tail lua.log; exit 1; }
S=$(cd $H/src && ls *.o | sed 's/\.o$//'); mkdir -p o
export F="$CFLAGS -Iinclude $CPPFLAGS -D_BSD_SOURCE -DHACKDIR=\"$D\" -DNOMAIL"
echo $S | tr ' ' '\n' | xargs -P 14 -I{} sh -c 'n={}; for d in src sys/unix sys/share win/tty; do [ -f $d/$n.c ] && f=$d/$n.c && break; done; [ "$f" ] || { echo "no source: $n"; exit 1; }; $CC $F -c $f -o o/$n.o 2> o/$n.err || { echo "== $f"; grep -A3 rror o/$n.err | head -12; exit 1; }' || exit 1
$CC -Wl,--stack,1048576 -o nethack o/*.o lib/lua-5.4.8/src/liblua.a $LDFLAGS -lncursesw -lm > link.log 2>&1 || { grep -E 'undefined|rror' link.log | head -20; exit 1; }
mkdir -p $DEP/lib/nethack $DEP/bin $DEP/man/man6; cp -f nethack $DEP/lib/nethack/; cp -f sys/unix/sysconf $DEP/lib/nethack/
(cd $H/dat && cp -f *.lua bogusmon data engrave epitaph oracles options rumors tribute help hh cmdhelp history opthelp optmenu usagehlp wizhelp keyhelp license symbols $DEP/lib/nethack/) || exit 1
cp -f doc/nethack.6 $DEP/man/man6/; cp -f $HERE/nethack $DEP/bin/nethack; chmod 755 $DEP/bin/nethack; ls -l $DEP/lib/nethack/nethack
