#!/usr/bin/env -S python3 -I
"""tenonar.py FILE.a: turn an archive from our ar (AIX's format) into one like Tenon's (BSD's), in place.
What goes to /usr/lib has to work for MachTen's own gcc 2.8.1 as well, and its linker knows nothing else."""
import os, struct, subprocess, sys, tempfile
X = (os.environ.get('MT_WORK') or os.path.expanduser('~/.cache/g4-machten')) + '/xc/bin/powerpc-apple-machten4-'
for f in map(os.path.abspath, sys.argv[1:]):
	with tempfile.TemporaryDirectory() as t:
		n = subprocess.check_output([X + 'ar', 't', f], text=True).split(); assert len(set(n)) == len(n), 'two members with one name'
		subprocess.check_call([X + 'ar', 'x', f], cwd=t); mem = []; syms = []; names = set()
		for i, m in enumerate(n):
			s = m if len(m) < 16 else m[:-2][-9:] + '.o'  # 15 characters, the armap finds them anyway
			if s in names: s = f'{i}{s[-9:]}'
			names.add(s); mem.append((s, open(f'{t}/{m}', 'rb').read()))
			for l in subprocess.check_output([X + 'nm', '-g', '--defined-only', f'{t}/{m}'], text=True).splitlines(): syms.append((l.split()[-1], i))
	syms = sorted(set(syms), key=lambda s: (s[1], s[0])); st = b''; o = []
	for s, i in syms: o.append(len(st)); st += s.encode() + b'\0'
	st += b'\0' * (-len(st) % 4); size = 8 + 8 * len(syms) + len(st); at = []; p = 8 + 60 + size
	for s, b in mem: at.append(p); p += 60 + len(b) + len(b) % 2
	h = lambda name, l: b'%-16s%-12d%-6d%-6d%-8o%-10d`\n' % (name.encode(), 0, 0, 0, 0o100644, l)
	with open(f, 'wb') as w:
		w.write(b'!<arch>\n' + h('__.SYMDEF', size) + struct.pack('>I', 8 * len(syms)) + b''.join(struct.pack('>II', a, at[i]) for a, (s, i) in zip(o, syms)) + struct.pack('>I', len(st)) + st)
		for s, b in mem: w.write(h(s, len(b)) + b + b'\n' * (len(b) % 2))
	print(os.path.basename(f), len(mem), 'members,', len(syms), 'symbols')
