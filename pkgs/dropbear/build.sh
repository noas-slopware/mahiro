#!/bin/sh
. "$(dirname "$0")/../common.sh"; src dropbear-2026.95
grep -q SFTPSERVER_PATH localoptions.h || echo "#define SFTPSERVER_PATH \"$PREFIX/libexec/sftp-server\"" >> localoptions.h
: > src/mt.c  # libmtcompat has these now
# with our kernel fixes there is a real random device: use that, and leave the seed file alone
grep -q mt_devrandom src/dbrandom.c || { python3 -I - <<'P' || exit 1
p = 'src/dbrandom.c'; s = open(p).read()
for a, b in [('static void machten_seed_in(hash_state *hs) {\n', 'extern int mt_devrandom(void *, size_t);\nstatic int machten_dev;\n\n'), ('\tint fd, i;\n\n\tfd = open(MACHTEN_SEED_FILE', None), ('\tint fd;\n\n\tsha256_init(&hs);\n', None)]:
    assert s.count(a) == 1, a
    if b: s = s.replace(a, b + a)
s = s.replace('\tint fd, i;\n\n\tfd = open(MACHTEN_SEED_FILE', '\tint fd, i;\n\n\tif ((machten_dev = !mt_devrandom(seed, sizeof(seed)))) {\n\t\tsha256_process(hs, seed, sizeof(seed));\n\t\tm_burn(seed, sizeof(seed));\n\t\treturn;\n\t}\n\tfd = open(MACHTEN_SEED_FILE')
s = s.replace('\tint fd;\n\n\tsha256_init(&hs);\n', '\tint fd;\n\n\tif (machten_dev) return;\n\tsha256_init(&hs);\n')
open(p, 'w').write(s)
P
}
mkdir -p o; I="-w -O2 -std=gnu89 -DLOCALOPTIONS_H_EXISTS -DDROPBEAR_SERVER -DDROPBEAR_CLIENT -DHAVE_STRUCT_ADDRINFO -DHAVE_STRUCT_IN6_ADDR -DHAVE_STRUCT_SOCKADDR_IN6 -DHAVE_STRUCT_SOCKADDR_STORAGE -DHAVE_STRUCT_SOCKADDR_STORAGE_SS_FAMILY -DHAVE_GETADDRINFO -DHAVE_GETNAMEINFO -DHAVE_FREEADDRINFO -DHAVE_GAI_STRERROR -DHAVE_UTIL_H -include config.h -I. -Isrc -Ilibtomcrypt/src/headers -Ilibtommath"; export I
cat db.txt tom.txt | tr -s ' \n' '\n' | xargs -P 14 -I{} sh -c 'f={}; b=$(basename $f .c); case $f in src/*) O=o/d_$b.o; D=;; *) O=o/t_$b.o; D=-DLTC_SOURCE;; esac; $CC $I $D -c $f -o $O 2> $O.err || { echo "== $f"; grep rror $O.err | head -4; }'
"$AR" crs libt.a o/t_*.o || exit 1
# the object lists are the ones in link.sh
grep '^gcc -o' link.sh | sed 's/2>&1.*//' | while read -r x x out rest; do eval "\$CC -Wl,--stack,262144 -o $out $rest" > link.log 2>&1 || { grep -E 'rror|undefined|mtcc' link.log | head; echo "FAILED $out"; exit 1; }; done || exit 1
mkdir -p $DEP/sbin $DEP/bin; cp dropbear $DEP/sbin/; cp dbclient dropbearkey scp $DEP/bin/; ln -sf dbclient $DEP/bin/ssh; ls -la dropbear dbclient dropbearkey scp
