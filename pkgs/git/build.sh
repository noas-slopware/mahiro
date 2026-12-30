#!/bin/sh
. "$(dirname "$0")/../common.sh"; src git-2.56.1; mkdir -p $DEP
sed -i -e 's#$(SHELL_PATH) #/bin/sh #; s#^SHELL = .*#SHELL = /bin/sh#' Makefile shared.mak  # building runs scripts here, only what's installed wants MachTen's path
cat > config.mak <<M
prefix = $PREFIX
CC = $CC
AR = $AR
CFLAGS = -O2 -w $CPPFLAGS
LDFLAGS = $LDFLAGS -Wl,--stack,1048576
SHELL_PATH = $PREFIX/bin/dash
PERL_PATH = $PREFIX/bin/perl
CURLDIR = $DEP
CURL_CONFIG = $DEP/bin/curl-config
CURL_LDFLAGS = -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lz
ZLIB_PATH = $DEP
M
cat "$HERE/config.mak" >> config.mak
make -k $J uname_S=MachTen uname_M=powerpc uname_O=MachTen uname_R=4.1.4 uname_V=0 all UNIT_TEST_PROGS= CLAR_TEST_PROG= TEST_PROGRAMS= > make.log 2>&1 || { grep -nE 'rror:|undefined|\*\*\*|mtcc:' make.log | head -${N:-30}; exit 1; }
make uname_S=MachTen uname_M=powerpc uname_O=MachTen uname_R=4.1.4 uname_V=0 install DESTDIR=$STAGE > inst.log 2>&1 || { tail inst.log; exit 1; }
du -sh $DEP/libexec/git-core; ls -la git
# git finds our ssh client and our CA list by itself
mkdir -p $DEP/etc; cat > $DEP/etc/gitconfig <<G
[core]
	sshCommand = $PREFIX/bin/dbclient
	pager = $PREFIX/bin/less -R
	editor = $PREFIX/bin/nano
[ssh]
	variant = ssh
[init]
	defaultBranch = senpai
G
