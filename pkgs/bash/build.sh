#!/bin/sh
. "$(dirname "$0")/../common.sh"; src bash-5.3; for n in $(seq -w 1 20); do patch -s -p0 < "$W/src/bash53-0$n" || exit 1; done
# MachTen's putenv takes a const char *, its unsetenv returns nothing
sed -i 's/^putenv (char \*str)/putenv (const char *str)/; s/^unsetenv (const char \*name)/mt_unsetenv (const char *name)/' lib/sh/getenv.c
sed -i '/^#endif.*CAN_REDEFINE_GETENV/i void unsetenv (const char *name) { mt_unsetenv (name); }' lib/sh/getenv.c
# process substitution: FIFOs in this kernel lose their writers, see the comments in there
patch -s -p1 < "$HERE/fifo.diff" || exit 1
# psize.sh measures the pipes of the machine it is built on
printf 'echo "#define PIPESIZE 4096"; echo "#define HEREDOC_PIPESIZE 512"\n' > builtins/psize.sh
export CC_FOR_BUILD=gcc CFLAGS_FOR_BUILD='-O1 -w -std=gnu17' bash_cv_job_control_missing=present bash_cv_sys_named_pipes=present bash_cv_func_sigsetjmp=present bash_cv_getcwd_malloc=yes bash_cv_func_strcoll_broken=no bash_cv_dup2_broken=no bash_cv_pgrp_pipe=no bash_cv_must_reinstall_sighandlers=no bash_cv_func_ctype_nonascii=yes bash_cv_printf_a_format=yes bash_cv_wcwidth_broken=no bash_cv_unusable_rtsigs=yes bash_cv_dev_fd=absent bash_cv_dev_stdin=absent
LIBS=-lncursesw LDFLAGS="$LDFLAGS -Wl,--stack,2097152" ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --without-bash-malloc --disable-nls --with-curses --disable-mem-scramble > conf.log 2>&1 || { tail -8 conf.log; exit 1; }
make $J > make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*|mtcc:' make.log | head -20; exit 1; }
mkdir -p $DEP/bin $DEP/man/man1; cp bash $DEP/bin/; cp doc/bash.1 $DEP/man/man1/; ls -la $DEP/bin/bash
