#!/usr/bin/env python3
"""mkutf8.py SRC BIN : a UTF-8 LC_CTYPE for MachTen's own libc (4.4BSD rune locale, encoding "UTF2", U+0000-FFFF).
SRC is input for MachTen's mklocale, BIN is the finished file. Use BIN: Tenon's mklocale leaves uninitialised memory in
ranges with mixed types. Everything it gets right is the same as here."""
import struct, sys, unicodedata as u
A, C, D, G, L, P, S, U, X, B, R, I, T, Q = (0x100 << i for i in range(14))
NAMES = dict(ALPHA=A | R | G, CONTROL=C, DIGIT=D | R | G, GRAPH=G | R, LOWER=L | R | G, PUNCT=P | R | G, SPACE=S, UPPER=U | R | G, XDIGIT=X | R | G,
             BLANK=B, PRINT=R, IDEOGRAM=I | R | G, SPECIAL=T | R | G, PHONOGRAM=Q | R | G)

def kinds(c):
    ch = chr(c); k = u.category(ch); o = set()
    if c < 32 or c == 127: o.add('CONTROL')
    if ch in ' \t\n\v\f\r' or c in (0x1680, 0x2028, 0x2029, 0x205f, 0x3000) or 0x2000 <= c <= 0x200a and c != 0x2007: o.add('SPACE')
    if ch in ' \t' or c > 160 and 'SPACE' in o and k == 'Zs': o.add('BLANK')
    # Programs of that time look at single bytes: those of a UTF-8 character have to count as printable.
    if 0x80 <= c <= 0x9f: o |= {'GRAPH'}
    if k in ('Cn', 'Cs', 'Co', 'Cc'): return o
    if k[0] == 'Z': return o | {'PRINT'}
    if '0' <= ch <= '9': o |= {'DIGIT', 'XDIGIT'}
    elif k[0] in 'LM' or k in ('Nl', 'Nd'): o.add('ALPHA')
    else: o.add('PUNCT')
    if ch in 'abcdefABCDEF': o.add('XDIGIT')
    if ch.islower() and k[0] == 'L': o.add('LOWER')
    if ch.isupper() and k[0] == 'L': o.add('UPPER')
    if 0x3400 <= c <= 0x9fff or 0xf900 <= c <= 0xfaff: o.add('IDEOGRAM')
    if 0x3041 <= c <= 0x30ff or 0x1100 <= c <= 0x11ff or 0x3131 <= c <= 0x318e or 0xac00 <= c <= 0xd7a3: o.add('PHONOGRAM')
    return o

K = [kinds(c) for c in range(0x10000)]
def one(c, f):
    s = f(chr(c)); return ord(s) if len(s) == 1 and ord(s) < 0x10000 else c
low = {c: one(c, str.lower) for c in range(0x10000) if u.category(chr(c)) == 'Lu' and one(c, str.lower) != c}
upp = {c: one(c, str.upper) for c in range(0x10000) if u.category(chr(c)) == 'Ll' and one(c, str.upper) != c}

def runs(items, same):
    o = []
    for x in items:
        if o and same(o[-1], x): o[-1][1] = x[1]
        else: o.append(list(x))
    return o
def maps(m): return runs([(c, c, t) for c, t in sorted(m.items())], lambda a, b: b[0] == a[1] + 1 and b[2] - b[0] == a[2] - a[0] and (a[0] < 256) == (b[0] < 256))

with open(sys.argv[1], 'w') as f:
    f.write('/* made by mkutf8.py, Unicode %s */\nENCODING "UTF2"\n' % u.unidata_version)
    for n in NAMES:
        for a, b in runs([(c, c) for c in range(0x10000) if n in K[c]], lambda a, b: b[0] == a[1] + 1 and (a[0] < 256) == (b[0] < 256)):
            f.write('%s\t0x%04x%s\n' % (n, a, '' if a == b else ' - 0x%04x' % b))
    for n, m in (('MAPLOWER', low), ('MAPUPPER', upp)):
        for a, b, t in maps(m): f.write('%s\t< 0x%04x %s0x%04x >\n' % (n, a, '' if a == b else '- 0x%04x : ' % b, t))
    f.write('TODIGIT\t< 0x0030 - 0x0039 : 0 >\n')

def bits(c):
    v = 0
    for k in K[c]: v |= NAMES[k]
    return v | (c - 48 if 48 <= c <= 57 else 0)
W = [bits(c) for c in range(0x10000)]
ext = [r + [0] for r in runs([(c, c, W[c]) for c in range(256, 0x10000)], lambda a, b: a[2] == b[2]) if r[2]]
# alternating upper and lower case and the like: one range with a table instead of hundreds of tiny ones
big = []
for r in ext:
    if big and r[0] - big[-1][1] <= 8 and (r[1] - r[0] < 32 and (big[-1][3] or big[-1][1] - big[-1][0] < 32)): big[-1][1:] = [r[1], 0, 1]
    else: big.append(r)
ext = big; tab = [w for a, b, t, m in ext if m for w in W[a:b + 1]]
h = b'RuneMagi' + b'UTF2'.ljust(32, b'\0') + struct.pack('>IIi', 0, 0, 0xfffd)
h += struct.pack('>256I', *W[:256]) + struct.pack('>256i', *(low.get(c, c) for c in range(256))) + struct.pack('>256i', *(upp.get(c, c) for c in range(256)))
ml, mu = ([r for r in maps(m) if r[0] >= 256] for m in (low, upp))
h += struct.pack('>IIIIII', len(ext), 0, len(ml), 0, len(mu), 0) + struct.pack('>II', 0, 0)
h += b''.join(struct.pack('>iiiI', a, b, t, 0) for r in ([x[:3] for x in ext], ml, mu) for a, b, t in r) + struct.pack('>%dI' % len(tab), *tab)
open(sys.argv[2], 'wb').write(h)
print(len(h), 'bytes,', len(ext), len(ml), len(mu), 'ranges')
