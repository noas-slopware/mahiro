#!/bin/sh
. "$(dirname "$0")/../common.sh"; src screen-5.0.4; export LDFLAGS="$LDFLAGS -Wl,--stack,1048576"; sed -i "s,defined(__FreeBSD__) || defined(__NetBSD__),defined(__MACHTEN__) || &," socket.c; sed -i "s,msg_control = &control;,msg_control = control;," socket.c; # MachTen's kernel loses a file descriptor sent over a socket, and the first 228 bytes of the message with it. Without one screen opens the terminal by its name
sed -i "s,if (msg->type == MSG_ATTACH),if (0)," attacher.c; grep -q "if (0)" attacher.c || exit 1
CFLAGS="$CFLAGS -Dlchown=chown -D_CMSG_DATA_ALIGN=ALIGN -Wno-incompatible-pointer-types -include sys/types.h -include sys/uio.h"
LIBS="-lncursesw" ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --infodir=$PREFIX/info --disable-pam --disable-utmp --enable-socket-dir=/tmp/screens --with-system_screenrc=/usr/local/etc/screenrc > conf.log 2>&1 || { tail -n 8 conf.log; exit 1; }
make $J > make.log 2>&1 && make install DESTDIR=$STAGE > inst.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*|mtcc:' make.log inst.log | head -20; exit 1; }; rm -f $DEP/bin/screen.old $DEP/bin/screen-5.0.4.old; ls -l $DEP/bin/screen*
