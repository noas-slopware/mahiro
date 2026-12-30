#!/bin/sh
. "$(dirname "$0")/../common.sh"; src vim-9.2.1629
export vim_cv_toupper_broken=no vim_cv_terminfo=yes vim_cv_tgetent=zero vim_cv_getcwd_broken=no vim_cv_stat_ignores_slash=no vim_cv_memmove_handles_overlap=yes vim_cv_bcopy_handles_overlap=yes vim_cv_memcpy_handles_overlap=no vim_cv_tty_group=world vim_cv_tty_mode=0620 vim_cv_timer_create=no vim_cv_timer_create_with_lrt=no
./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --with-features=normal --with-tlib=ncursesw --disable-gui --without-x --disable-nls --disable-netbeans --disable-channel --disable-selinux --disable-acl --disable-gpm --disable-sysmouse --enable-multibyte --disable-terminal --disable-canberra --disable-libsodium --with-compiledby=Noa > conf.log 2>&1 || { tail -5 conf.log; exit 1; }
make $J > make.log 2>&1 && make install DESTDIR=$STAGE >> make.log 2>&1 || { grep -E 'error:|undefined|\*\*\*' make.log | head -20; exit 1; }; ls -la $DEP/bin/vim*
