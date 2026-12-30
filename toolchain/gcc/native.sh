#!/bin/sh
# native.sh STEP: GCC and binutils that run on the Mac itself, built with the compiler from cross.sh.
# steps, in this order: math binutils compiler libs
W=${MT_WORK:-$HOME/.cache/g4-machten}; HERE=$(cd "$(dirname "$0")" && pwd); REPO=$(cd "$HERE/../.." && pwd)
SRC=$W/gccwork/src; X=$W/xc; T=powerpc-apple-machten4; B=$W/build/native; M=$B/math; mkdir -p "$B" "$M"
P=/usr/local; O=$W/stage; H="--build=x86_64-pc-linux-gnu --host=$T"; J=${J:--j16}
PATH=$X/bin:$PATH; export PATH CONFIG_SITE="$REPO/pkgs/config.site"
# cc1 has far more than the 16384 pointers one TOC can hold, so every file gets a single entry of its own
F="-O2 -mminimal-toc -fno-strict-aliasing"
fail() { echo "$1 failed"; grep -E 'rror:|undefined|\*\*\*' "$2" | head -20; tail -n 5 "$2"; exit 1; }
math() {
	for p in gmp-6.3.0 mpfr-4.2.2 mpc-1.4.1; do
		mkdir -p $B/$p; cd $B/$p || exit 1
		case $p in gmp*) e="--disable-assembly ABI=32" ;; *) e="--with-gmp=$M" ;; esac; case $p in mpc*) e="$e --with-mpfr=$M" ;; esac
		CFLAGS="$F -std=gnu17" CC_FOR_BUILD="gcc -std=gnu17" $W/w/$p/configure $H --prefix=$M --disable-shared $e > conf.log 2>&1 || fail $p conf.log
		make $J > make.log 2>&1 && make install > inst.log 2>&1 || fail $p make.log
	done; }
binutils() {
	mkdir -p $B/binutils; cd $B/binutils || exit 1
	[ -f Makefile ] || CFLAGS="$F -std=gnu17" CXXFLAGS="$F" LDFLAGS=-Xlstack=2097152 $SRC/binutils/configure $H --target=$T --prefix=$P --mandir=$P/man --infodir=$P/info --disable-nls --disable-werror --disable-gdb --disable-gdbserver --disable-sim --disable-readline --disable-libdecnumber --disable-gprofng --disable-gprof --disable-plugins --disable-shared --without-zstd --without-debuginfod MAKEINFO=true > conf.log 2>&1 || fail binutils conf.log
	make $J MAKEINFO=true > make.log 2>&1 && make install MAKEINFO=true DESTDIR=$O > inst.log 2>&1 || fail binutils make.log
	mkdir -p $O$P/$T/bin; $X/bin/$T-g++ $F -fno-exceptions -Xlstack=1048576 -o $O$P/$T/bin/mtpef $HERE/mtpef.cc; }
compiler() {
	Z="-Os -mminimal-toc -fno-strict-aliasing"  # -O2 makes more code than the 32 MB a branch can cross
	mkdir -p $B/cc; cd $B/cc || exit 1
	[ -f Makefile ] || CFLAGS="$Z -std=gnu17" CXXFLAGS="$Z" CFLAGS_FOR_BUILD=-O2 CXXFLAGS_FOR_BUILD=-O2 LDFLAGS_FOR_BUILD= LDFLAGS=-Xlstack=4194304 $SRC/gcc/configure $H --target=$T --prefix=$P --mandir=$P/man --infodir=$P/info --with-gmp=$M --with-mpfr=$M --with-mpc=$M --with-cpu=750 --enable-languages=c,c++ --with-gnu-as --with-gnu-ld --with-gxx-include-dir=$P/$T/include/c++/16.1.0 --enable-checking=release \
		--disable-nls --disable-werror --disable-threads --disable-shared --disable-lto --disable-plugin --disable-multilib --disable-bootstrap --disable-__cxa_atexit --without-isl --without-zstd --disable-fixincludes --disable-gcov --disable-libcc1 --disable-host-pie --disable-host-shared --disable-gcc-changelog > conf.log 2>&1 || fail gcc conf.log
	make $J all-gcc MAKEINFO=true NOEXCEPTION_FLAGS='-fno-exceptions -fno-rtti' EXTRA_BUILD_FLAGS='CFLAGS=-O2 CXXFLAGS=-O2 LDFLAGS=' > make.log 2>&1 && make install-gcc MAKEINFO=true DESTDIR=$O > inst.log 2>&1 || fail gcc make.log; }
libs() {  # the target libraries are the ones the cross compiler made
	V=lib/gcc/$T/16.1.0; mkdir -p $O$P/$V $O$P/$T/include $O$P/$T/lib
	cp $X/$V/*.a $O$P/$V/; cp $X/$T/lib/libstdc++.a $X/$T/lib/libsupc++.a $W/lib/libmtcompat.a $O$P/$T/lib/
	cp -r $X/$T/include/c++ $O$P/$T/include/; cp -r $REPO/compat/include/. $O$P/$T/include/
	cp $REPO/toolchain/mklibs.py $O$P/$T/bin/mklibs; du -sh $O$P/libexec/gcc $O$P/lib/gcc $O$P/$T; }
for s in "$@"; do $s; done
