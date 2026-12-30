#!/bin/sh
. "$(dirname "$0")/../common.sh"; src mosaic27ck13
X=$W/cross/sysroot/usr/X11R6/include; sed -i "s/^	ar rv/	\$(AR) rv/" lib*/Makefile
for t in "libwww2 libXmx libhtmlw libnut" src; do
make -f makefiles/Makefile.ppcmt $J $t RANLIB="$RANLIB" CC="$CC" AR="$AR" prereleaseflags= sysconfigflags="-O2 -std=gnu89 -fcommon -fpermissive -w -DMOTIF1_2 -DUSE_STDARG -DDIRECT_HTTPS -DHAS_CURL" xinc="-I$X" \
 ldflags="-Wl,--stack,33554432 -L$W/lib" xlibs="-lXm -lXmu -lXt -lXext -lSM -lICE -lXpm -lX11" pngflags="-I$DEP/include -DHAVE_PNG" pnglibs="$DEP/lib/libpng.a $UDEP/lib/libz.a -lm" jpegflags="-I$DEP/include -DHAVE_JPEG" jpeglibs=$DEP/lib/libjpeg.a >> make.log 2>&1 || { grep -nE " error: |undefined reference|\*\*\*" make.log | head -40; exit 1; }
done
cp src/Mosaic $DEP/bin/Mosaic; sed -f "$HERE/light.sed" app-defaults.color > $DEP/share/app-defaults/Mosaic; ls -la $DEP/bin/Mosaic
