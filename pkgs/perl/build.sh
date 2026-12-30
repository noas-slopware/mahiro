#!/bin/sh
. "$(dirname "$0")/../common.sh"; HP=$B/perl-host
# a perl of the same version for this machine does the building
[ -x $HP/miniperl ] || { mkdir -p $HP; rsync -a --delete $W/w/perl-5.6.2/ $HP/; cd $HP; (env -u CC -u CFLAGS -u CPPFLAGS -u LDFLAGS -u AR -u LD -u NM -u RANLIB sh Configure -des -Dcc="gcc -std=gnu89 -w -fpermissive -fcommon -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks" -Doptimize=-O1 -Dusrinc=/usr/include -Dlibs='-lm -lcrypt' -Uusedl -Dglibpth=/usr/lib -Uusenm -Dcf_email=a@b -Dperladmin=a@b -Dmyhostname=h -Dmydomain=.local; python3 "$HERE/fixmk.py" host; touch makefile x2p/makefile; make $J miniperl) > build.log 2>&1 < /dev/null; [ -x miniperl ] || { tail build.log; exit 1; }; }
src perl-5.6.2; chmod -R u+w .; sed -e "s#@REPO@#$REPO#g; s#@WORK@#$W#g" "$HERE/config.sh.in" > config.sh
( sh Configure -S; make depend ) < /dev/null > conf.log 2>&1; python3 "$HERE/fixmk.py"; touch makefile x2p/makefile
sed -i -E "s#^\#define (CPPSTDIN|CPPRUN) .*#\#define \1 \"gcc -E\"#" config.h  # what perl -P calls on MachTen
# Errno.pm: ask our compiler, not this machine's /usr/include
python3 - <<'P'
f='ext/Errno/Errno_pm.PL'; t=open(f).read(); a="$file{'/usr/include/errno.h'} = 1;\n    } elsif ($^O eq 'MacOS')"; assert a in t
t=t.replace(a,"$file{'errno.c'} = 1; open(C,'>errno.c'); print C \"#include <errno.h>\\n\"; close C;\n    } elsif ($^O eq 'MacOS')")
# GCC 16 prints an expanded macro on lines of its own
a='\twhile(<CPPO>) {\n\t    my($name,$expr);'; assert a in t
t=t.replace(a,'\tmy @l = split /(?<=\\]\\])\\n/, join "", grep !/^#/, <CPPO>;\n\tforeach (@l) {\n\t    my($name,$expr);').replace(r'\[\s*\[\s*(.*?)\s*\]\s*\]/;', r'\[\s*\[\s*(.*?)\s*\]\s*\]/s;')
open(f,'w').write(t)
P
make $J < /dev/null > make.log 2>&1 || { grep -nE 'rror:|undefined|\*\*\*|mtcc:' make.log | head -20; exit 1; }
ls -la perl; tail -2 make.log
# install into the stage, then make Config.pm talk about MachTen's own tools instead of ours
mkdir -p inst; sed -E "s#^(install[a-z0-9]*=')/#\1$STAGE/#" lib/Config.pm > inst/Config.pm; cp lib/Config.pm inst/orig.pm
make x2p/s2p > /dev/null 2>&1; sed -i "s/@INC = 'lib'/@INC = ('inst','lib')/; s/@INC = qw(lib)/@INC = ('inst','lib')/" installperl; ./miniperl installperl -o -S > inst.log 2>&1 < /dev/null || { tail inst.log; exit 1; }
L=$DEP/lib/perl5/5.6.2; C=$L/powerpc-machten/Config.pm; chmod u+w $C
sed -E -e "s#^cc='.*#cc='gcc'#; s#^(ld|ar|nm|ranlib)='.*#\1='\1'#; s#^full_ar='.*#full_ar='/usr/bin/ar'#; s#^(cppstdin|cpprun)='.*#\1='gcc -E'#; s#^(libpth|glibpth|libsdirs)='.*#\1='/usr/local/lib /usr/lib'#; s#^usrinc='.*#usrinc='/usr/include'#; s#^gccversion='.*#gccversion='2.8.1'#; s#-Wl,--stack,#-Xlstack=#g; s#-std=gnu89 -w -fpcc-struct-return##g; s#-fno-strict-aliasing##g" -i $C
sed -E -i "s#$W/cross/sysroot##g; s#$W/lib#/usr/lib#g; s#$CC#gcc#g; s#$W/tc/bin/powerpc-apple-macos-#/usr/bin/#g" $C $L/powerpc-machten/CORE/config.h
find $DEP/lib/perl5 -name '.packlist' -exec sed -i "s#$STAGE##g" {} +
grep -rlE "$W|$REPO" $DEP/lib/perl5 $DEP/bin/perl* 2>/dev/null; du -sh $L; ls $DEP/bin
