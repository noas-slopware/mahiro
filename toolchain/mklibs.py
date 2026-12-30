#!/usr/bin/env -S python3 -I
"""Unpack MachTen's libraries from the sysroot into something GNU ld reads: $MT_WORK/lib.
Shared members get a doubled "lib" in the name, because MakePEF strips one. The name has to be the one
the fragment is registered under in "Tenon Libraries", which isn't always the archive's name."""
import os, subprocess, sys
MAC = len(sys.argv) == 4  # mklibs /usr OUT ar
if MAC: S, O, AR = sys.argv[1] + '/', sys.argv[2], sys.argv[3]
else:
	W = os.environ.get('MT_WORK') or os.path.expanduser('~/.cache/g4-machten')
	S = W + '/cross/sysroot/usr/'; O = W + '/lib'; AR = W + '/xc/bin/powerpc-apple-machten4-ar'
os.makedirs(O + '/shared', exist_ok=True); done = []
L = [(S + 'lib/lib%s.a' % l, l) for l in 'c m util curses ncurses termcap z resolv l y crypt telnet gthreads panel form menu'.split() if not (MAC and l == 'z')]  # there libz is ours
L += [(S + 'X11R6/lib/lib%s.a' % l, l) for l in 'X11 Xt Xm Xaw Xext SM ICE Xmu Xpm Xi Xtst Xau Xdmcp Mrm FS olgx xview GL GLU'.split()]
L += [(S + 'lib/MacOS/InterfaceLib.a', 'InterfaceLib')]
for f, l in L:
	if not os.path.exists(f): print('no', f); continue
	d = open(f, 'rb').read(); p = 8; long = b''; mem = []
	while p + 60 <= len(d):
		h = d[p:p + 60]; n = h[:16].decode('latin1').rstrip(); sz = int(h[48:58]); b = d[p + 60:p + 60 + sz]; p += 60 + sz + (sz & 1)
		if n.startswith('ARFILENAMES') or n == '//': long = b; continue
		if n.startswith('__.SYMDEF') or n == '/': continue
		if n[0] == '/' and n[1:2].isdigit(): o = int(n[1:].split()[0]); n = long[o:].split(b'\n')[0].decode('latin1')
		mem.append((os.path.basename(n.rstrip('/')), b))
	t = '%s/m/%s' % (O, l); os.makedirs(t, exist_ok=True); names = []; done.append(t)
	nm = 'InterfaceLib' if l == 'InterfaceLib' else 'lib' + l
	for n, b in mem:
		if n == 'shr.o':
			n = nm if nm == 'InterfaceLib' else 'lib' + {'libtermcap': 'libterm'}.get(nm, nm); open(O + '/shared/' + nm, 'wb').write(b)
		while n in names: n = 'x' + n
		names.append(n); open(t + '/' + n, 'wb').write(b)
	out = '%s/%s.a' % (O, nm)
	if os.path.exists(out): os.unlink(out)
	sys.stdout.flush(); subprocess.run([AR, 'crs', out] + names, cwd=t, check=True); print(nm, len(names), 'shared' if any(n == 'shr.o' for n, _ in mem) else 'static')
if MAC:  # the pieces are in the archives now
	for t in done:
		for f in os.listdir(t): os.unlink(t + '/' + f)
		os.rmdir(t)
	os.rmdir(O + '/m')
	for f in os.listdir(O + '/shared'): os.unlink(O + '/shared/' + f)
	os.rmdir(O + '/shared')
	with open(S + 'lib/crt0.o', 'rb') as i, open(O + '/crt0.o', 'wb') as o: o.write(i.read())
