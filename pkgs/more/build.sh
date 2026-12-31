#!/bin/sh
# build.sh [name...]: programs that need little more than a configure
. "$(dirname "$0")/../common.sh"
# deep recursion in most of these, and there is nothing below the stack but somebody else's memory
export LDFLAGS="$LDFLAGS -Wl,--stack,1048576"
conf() { find . -name getlocalename_l-unsafe.c -exec sed -i 's/^#if LC_MESSAGES == 1729/#if 0/' {} +; ./configure $HOST --prefix=$PREFIX --mandir=$PREFIX/man --infodir=$PREFIX/info "$@" > conf.log 2>&1 || { echo "== $PWD"; tail -n 8 conf.log; return 1; }; }
mk() { make $J "$@" > make.log 2>&1 && make install DESTDIR=$STAGE "$@" > inst.log 2>&1 || { echo "== $PWD"; grep -E 'rror:|undefined|\*\*\*|mtcc:' make.log inst.log | head -20; return 1; }; echo "$PWD ok"; }
GNU="--disable-nls --disable-threads --disable-year2038 --disable-dependency-tracking"
b() { case $1 in
	m4) src m4-1.4.21; conf $GNU && sed -i 's/^\(SUBDIRS = .*\) tests/\1/' Makefile && mk MAKEINFO=true ;;
	bison) src bison-3.8.2; M4=/usr/local/bin/m4 conf $GNU --disable-yacc && mk MAKEINFO=true ;;
	flex) src flex-2.7.20; M4=/usr/local/bin/m4 conf $GNU --disable-shared && mk MAKEINFO=true m4="$(command -v m4)" M4="$(command -v m4)" ;;
	wget) src wget-1.25.0; sed -i "s/ || defined [a-z]*_unlocked\$//" lib/unlocked-io.h; ac_cv_have_decl_putc_unlocked=no ac_cv_have_decl_putchar_unlocked=no ac_cv_have_decl_getc_unlocked=no ac_cv_have_decl_getchar_unlocked=no conf $GNU --disable-ipv6 --disable-iri --disable-pcre --disable-pcre2 --without-libpsl --without-libuuid --without-metalink --with-ssl=openssl --with-libssl-prefix=$UDEP --sysconfdir=/usr/local/etc && mk MAKEINFO=true ;;
	file)
		H=$B/file-host; [ -x $H/src/file ] || { mkdir -p $H; (unset CC CXX AR RANLIB NM LD STRIP CFLAGS CPPFLAGS LDFLAGS CONFIG_SITE; cd $H && $W/w/file-5.48/configure -q --disable-shared --disable-zlib --disable-bzlib --disable-xzlib --disable-zstdlib --disable-lzlib --disable-libseccomp > conf.log 2>&1 && make $J > make.log 2>&1) || return 1; }
		src file-5.48; conf --disable-shared --disable-libseccomp --disable-bzlib --disable-xzlib --disable-zstdlib --disable-lzlib --disable-dependency-tracking && mk FILE_COMPILE=$H/src/file ;;
	jq) src jq-1.8.2; sed -i "s/^enum {ALIGNMENT = .*/enum {ALIGNMENT = 8};  \/* here the doubles in a struct ask for 2, but its headers need 4 *\//" src/exec_stack.h; export CPPFLAGS="-I$HERE/jq $CPPFLAGS"; ac_cv_lib_m_gamma=no conf --disable-shared --enable-static --disable-docs --disable-maintainer-mode --with-oniguruma=builtin --disable-dependency-tracking && mk ;;
	tree) src tree-2.3.2; make $J CC="$CC" CFLAGS="$CFLAGS" LDFLAGS="$LDFLAGS" > make.log 2>&1 || { grep -E 'rror:|undefined|mtcc:' make.log; return 1; }; mkdir -p $DEP/bin $DEP/man/man1; cp -f tree $DEP/bin/ && cp -f doc/tree.1 $DEP/man/man1/ ;;
	lua) src lua-5.5.1; make $J -C src CC="$CC" AR="$AR rcu" RANLIB="$RANLIB" CFLAGS="$CFLAGS -DLUA_USE_POSIX" MYLIBS= all > make.log 2>&1 || { grep -E 'rror:|undefined|mtcc:' make.log; return 1; }
		mkdir -p $DEP/bin $DEP/man/man1 $DEP/include $DEP/lib; cp -f src/lua src/luac $DEP/bin/; cp -f doc/lua.1 doc/luac.1 $DEP/man/man1/; cp -f src/lua.h src/luaconf.h src/lualib.h src/lauxlib.h src/lua.hpp $DEP/include/; cp -f src/liblua.a $DEP/lib/ ;;
	zstd) src zstd-1.6.0; sed -i "s/^#if (PLATFORM_POSIX_VERSION > 0)$/#if 0/" programs/fileio.c; V="CC=$CC"; make $J -C programs zstd-nomt "$V" AR="$AR" CFLAGS="$CFLAGS" HAVE_THREAD=0 HAVE_ZLIB=0 HAVE_LZMA=0 HAVE_LZ4=0 UNAME=MachTen TARGET_SYSTEM=MachTen > make.log 2>&1 || { grep -E 'rror:|undefined|mtcc:|\*\*\*' make.log | head; return 1; }
		mkdir -p $DEP/bin $DEP/man/man1; cp -f programs/zstd $DEP/bin/zstd; for i in unzstd zstdcat; do ln -f $DEP/bin/zstd $DEP/bin/$i; done; cp -f programs/zstd.1 $DEP/man/man1/ ;;
	esac; }
for p in ${*:-m4 bison flex wget file jq tree lua zstd}; do b $p || exit 1; done
