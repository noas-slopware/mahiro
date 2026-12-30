#!/bin/sh
. "$(dirname "$0")/../common.sh"; src cryanc-2.2
# upstream seeds its RC4 from the clock when there's no /dev/urandom: use the real generator instead
python3 -I - <<'P'
import re
s = open('cryanc.c', encoding='latin1').read()
s, a = re.subn(r'(\naarc4random_maybe\(\)\n\{).*?\n\}', r'\1 return arc4random(); }', s, count=1, flags=re.S)
s, b = re.subn(r'(\naarc4random_batch_maybe\(unsigned char \*out, unsigned long outlen\)\n\{).*?\n\}', r'\1 arc4random_buf(out, outlen); return outlen; }', s, count=1, flags=re.S)
assert a == b == 1
s = s.replace('typedef long long int64_t;\ntypedef unsigned long long u_int64_t;\n#endif', '#include <stdint.h>\n#include <stdlib.h>\n#endif', 1)
assert s.count('(__APPLE_CC__ < 784)') == 1
s = s.replace('#if !defined(__APPLE_CC__) || (__APPLE_CC__ < 784)', '#if !defined(__MACHTEN__)')
open('cryanc.c', 'w', encoding='latin1').write(s)
P
$CC -std=gnu89 -O3 -w -fno-strict-aliasing -Wl,--stack,1048576 -o carl carl.c > make.log 2>&1 || { grep -E 'rror|undefined' make.log | head -20; exit 1; }
mkdir -p $DEP/bin $DEP/man/man1; cp carl $DEP/bin/; cp carl.1 $DEP/man/man1/; ls -la $DEP/bin/carl
