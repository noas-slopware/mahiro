#!/usr/bin/env -S python3 -I
"""selfloop.py DIR: programs under DIR that call a function which does nothing but jump to itself.
That is what becomes of a replacement function when a macro in compat/include renames it to what it calls, and it freezes the Mac."""
import os, struct, sys
bad = 0
for r, d, fs in os.walk(sys.argv[1]):
	for f in fs:
		p = r + '/' + f
		if os.path.islink(p): continue
		b = open(p, 'rb').read()
		if b[:8] != b'Joy!peff': continue
		o, n = struct.unpack('>I', b[60:64])[0], struct.unpack('>I', b[56:60])[0]; w = struct.unpack(f'>{n // 4}I', b[o:o + n // 4 * 4])
		loop = {i for i, x in enumerate(w) if x == 0x48000000}
		hit = set()
		if loop:
			for i, x in enumerate(w):
				if x >> 26 == 18 and not x & 2:
					t = x & 0x3fffffc; t = i + (t - 0x4000000 if t & 0x2000000 else t) // 4
					if t in loop and t != i and x & 1: hit.add(t)
		if hit: bad = 1; print(p[len(sys.argv[1]):], ' '.join(hex(4 * t) for t in sorted(hit)))
sys.exit(bad)
