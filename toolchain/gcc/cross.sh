#!/bin/sh
# cross.sh STEP: the real powerpc-apple-machten4 compiler, running here. native.sh uses it to build the one that runs on the Mac.
# steps, in this order: binutils sysroot compiler libs
W=${MT_WORK:-$HOME/.cache/g4-machten}; HERE=$(cd "$(dirname "$0")" && pwd); REPO=$(cd "$HERE/../.." && pwd)
SRC=$W/gccwork/src; X=$W/xc; T=powerpc-apple-machten4; B=$W/build/cross; mkdir -p "$B" "$X/$T/lib" "$X/$T/bin" "$X/bin"
PATH=$X/bin:$PATH; export PATH; J=${J:--j16}
fail() { echo "$1 failed"; grep -E 'rror:|\*\*\*' "$2" | head -20; tail -n 5 "$2"; exit 1; }
binutils() {
	mkdir -p $B/binutils; cd $B/binutils || exit 1
	[ -f Makefile ] || MAKEINFO=true $SRC/binutils/configure --prefix=$X --target=$T --with-sysroot=$W/cross/sysroot --disable-nls --disable-werror --disable-gdb --disable-gdbserver --disable-sim --disable-readline --disable-libdecnumber --disable-gprofng --disable-plugins > conf.log 2>&1 || fail binutils conf.log
	make $J MAKEINFO=true > make.log 2>&1 && make install MAKEINFO=true > inst.log 2>&1 || fail binutils make.log
	g++ -O2 -o $X/$T/bin/mtpef $HERE/mtpef.cc; }
sysroot() {  # what MachTen's own headers and libraries lack goes in front of them
	mkdir -p $X/$T/include; cp -rsf $REPO/compat/include/. $X/$T/include/  # links, so an edit there counts at once
	[ -f $W/lib/libmtcompat.a ] && cp -f $W/lib/libmtcompat.a $W/lib/libatomic.a $X/$T/lib/; :; }
compiler() {
	mkdir -p $B/compiler; cd $B/compiler || exit 1
	[ -f Makefile ] || CFLAGS_FOR_TARGET=-O2 CXXFLAGS_FOR_TARGET=-O2 MAKEINFO=true $SRC/gcc/configure --prefix=$X --target=$T --with-sysroot=$W/cross/sysroot --with-cpu=750 --enable-languages=c,c++ --with-gnu-as --with-gnu-ld \
		--disable-nls --disable-werror --disable-threads --disable-shared --disable-lto --disable-plugin --disable-multilib --disable-bootstrap --disable-__cxa_atexit --without-isl --without-zstd --disable-fixincludes \
		--disable-gcov --disable-libssp --disable-libquadmath --disable-libatomic --disable-libgomp --disable-libitm --disable-libsanitizer --disable-libvtv --disable-libcc1 --disable-libstdcxx-pch --disable-libstdcxx-backtrace --disable-libstdcxx-filesystem-ts > conf.log 2>&1 || fail gcc conf.log
	make $J all-gcc MAKEINFO=true > make.log 2>&1 && make install-gcc MAKEINFO=true > inst.log 2>&1 || fail gcc make.log; }
libs() {
	cd $B/compiler && make $J all-target-libgcc MAKEINFO=true > libgcc.log 2>&1 && make install-target-libgcc > inst.log 2>&1 || fail libgcc libgcc.log
	make $J all-target-libstdc++-v3 > libstdcxx.log 2>&1 && make install-target-libstdc++-v3 > inst.log 2>&1 || fail libstdc++ libstdcxx.log; }
for s in "$@"; do $s; done
