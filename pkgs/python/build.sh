#!/bin/sh
# Python 3.15: no threads (its own stubs), everything built in (there is no dlopen).
# Needs the same Python running here: built once into $W/build/python-host.
. "$(dirname "$0")/../common.sh"
V=3.15.3; HP=$W/build/python-host
[ -x $HP/python ] || { mkdir -p $HP; (unset CC CXX AR RANLIB NM LD STRIP CFLAGS CPPFLAGS LDFLAGS CONFIG_SITE; cd $HP && $W/w/Python-$V/configure -q --with-ensurepip=no --disable-test-modules > conf.log 2>&1 && make $J > make.log 2>&1) || exit 1; }
src Python-$V
python3 -I - <<'P' || exit 1
def r(p, a, b, n=1):
	s = open(p).read(); assert a in s, (p, a); open(p, 'w').write(s.replace(a, b, n))
r('configure', '\t*-*-vxworks*)\n\t    ac_sys_system=VxWorks\n', '\t*-*-machten*)\n\t    ac_sys_system=MachTen\n\t    ;;\n\t*-*-vxworks*)\n\t    ac_sys_system=VxWorks\n')
r('configure', '\t*-*-vxworks*)\n\t\t_host_ident', '\t*-*-machten*)\n\t\t_host_ident=$host_cpu\n\t\t;;\n\t*-*-vxworks*)\n\t\t_host_ident')
r('configure', '  WASI) :\n    posix_threads=stub', '  WASI|MachTen) :\n    posix_threads=stub')
# the stack is one fixed block with other programs' memory right behind it: stop well before its end
r('Python/ceval.c', '#elif defined(__sparc__)\n', '#elif defined(__MACHTEN__)\n#  define Py_C_STACK_SIZE 1900000\n#elif defined(__sparc__)\n')
# users without a seed file have no os.urandom, but plain scripts still have to start
r('Python/bootstrap_hash.c', '        if (res < 0) {\n            return _PyStatus_ERR("failed to get random numbers "\n                                 "to initialize Python");\n', '        if (res < 0) {\n            lcg_urandom((unsigned)time(NULL) ^ (unsigned)getpid() << 12, secret, secret_size);\n')
for f in '_hashopenssl', '_ssl': r(f'Modules/{f}.c', '#ifndef OPENSSL_THREADS', '#if 0  /* no threads here at all */')
r('Python/sysmodule.c', '#include "Python.h"', '#include "Python.h"\n#include <fcntl.h>\n#ifndef O_NOFOLLOW\n#define O_NOFOLLOW 0\n#endif')
P
export CPPFLAGS="$CPPFLAGS -DSIZEOF_PTHREAD_T=4"
export MODULE_BUILDTYPE=static LDFLAGS="$LDFLAGS -Wl,--stack,2097152"
py_cv_module__remote_debugging=n/a py_cv_module__dbm=n/a py_cv_module__gdbm=n/a py_cv_module_mmap=n/a py_cv_module__tkinter=n/a ac_cv_header_libintl_h=no ac_cv_header_ncurses_curses_h=no ac_cv_header_ncurses_ncurses_h=no ac_cv_header_ncurses_panel_h=no ac_cv_file__dev_ptmx=no ac_cv_file__dev_ptc=no ac_cv_sizeof_pthread_t=4 ac_cv_pthread=no ac_cv_kthread=no ./configure $HOST --build=x86_64-pc-linux-gnu --with-build-python=$HP/python --prefix=$PREFIX --mandir=$PREFIX/man \
	--without-ensurepip --disable-test-modules --disable-ipv6 --without-mimalloc --without-static-libpython --with-pkg-config=no --without-readline --with-openssl=$UDEP --with-openssl-rpath=no > conf.log 2>&1 || { tail -n 8 conf.log; exit 1; }
[ "$1" = conf ] && exit
make $J > make.log 2>&1 || { grep -E 'rror:|undefined|\*\*\*|mtcc:' make.log | head -40; exit 1; }
make install DESTDIR=$B/python-inst ENSUREPIP=no COMPILEALL_OPTS=-q > inst.log 2>&1 || { tail inst.log; exit 1; }
I=$B/python-inst$PREFIX; L=lib/python3.15; mkdir -p $DEP/bin $DEP/$L $DEP/man/man1
cp $I/bin/python3.15 $DEP/bin/; cp $I/man/man1/python3.15.1 $DEP/man/man1/; for n in python3 python; do ln -f $DEP/bin/python3.15 $DEP/bin/$n; done
rsync -a --delete --exclude=__pycache__ --exclude=/test --exclude=/idlelib --exclude=/turtledemo --exclude=/turtle.py --exclude=/tkinter --exclude=/ensurepip --exclude='/config-*' --exclude=/lib-dynload $I/$L/ $DEP/$L/; mkdir -p $DEP/$L/lib-dynload
# byte code that is taken as it is: starting up reads a hundred of these, and the disk is slow
$HP/python -m compileall -q -j 0 -s $STAGE --invalidation-mode unchecked-hash $DEP/$L || exit 1
ls -la $DEP/bin/python3.15; du -sh $DEP/$L
