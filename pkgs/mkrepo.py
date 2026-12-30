#!/usr/bin/env -S python3 -I
"""mkrepo.py: cut the stage into packages, in $MT_WORK/repo, with an index.json for mihari.
A package whose version is already there stays as it is: raise the number after the dash in packages.toml."""
import fnmatch, gzip, hashlib, io, json, os, sys, tarfile, tomllib
W = os.environ.get('MT_WORK') or os.path.expanduser('~/.cache/g4-machten'); S = W + '/stage/opt/saner'; R = W + '/repo'; HERE = os.path.dirname(os.path.abspath(__file__))
SKIP = ['lib/*.la', 'lib/pkgconfig/*', 'lib/cmake/*', 'bin/*-config', 'bin/gawk-5*', 'share/info/dir', 'share/aclocal/*', 'share/applications/*', 'share/icons/*', 'share/bash-completion/*', 'var/*', 'share/info/bfd*', '*/__pycache__/*.pyc.[0-9]*', 'libexec/gcc/*/install-tools/*', 'lib/gcc/*/install-tools/*', 'lib/engines-3/*', 'lib/ossl-modules/*', 'man/man1/python3.1', '*.orig', '.saner*']
T = tomllib.load(open(HERE + '/packages.toml', 'rb')); own = {p: [] for p in T}; lost = []
for p in T.values(): p['files'] += ['bin/' + x for x in p.pop('programs', '').split()] + ['man/man1/' + x for x in ()]
for d, ds, fs in os.walk(S):
	for f in fs + [x for x in ds if os.path.islink(d + '/' + x)]:
		r = os.path.relpath(d + '/' + f, S)
		if any(fnmatch.fnmatchcase(r, g) for g in SKIP): continue
		q = r.removeprefix('share/') if r.startswith('share/man/') else r  # man pages live in two places
		for p, m in T.items():
			if any(fnmatch.fnmatchcase(q, g) for g in m['files']): own[p].append(r); break
		else: lost.append(r)
if lost: sys.exit('nobody owns:\n  ' + '\n  '.join(sorted(lost)[:80]))
if e := [p for p in own if not own[p]]: sys.exit('empty: ' + ' '.join(e))
if '-n' in sys.argv: sys.exit('\n'.join(f'{p}: {len(own[p])}' for p in own))
for p in T.values():
	for n in p.get('needs', []): assert n in T, n
os.makedirs(R, exist_ok=True); idx = {}; new = 0
old = json.load(open(R + '/index.json'))['packages'] if os.path.exists(R + '/index.json') else {}
def h(f):
	if os.path.islink(f): return '>' + os.readlink(f)
	return hashlib.sha256(open(f, 'rb').read()).hexdigest()
for p, m in T.items():
	a = f'{p}-{m["version"]}.tgz'; meta = {'name': p, **{k: v for k, v in m.items() if k != 'files'}}
	if p in old and old[p]['file'] == a and os.path.exists(f'{R}/{a}') and '-f' not in sys.argv:
		idx[p] = {**old[p], **meta, 'version': m['version']}; continue
	fs = sorted(own[p]); meta['installed'] = sum(os.lstat(f'{S}/{f}').st_size for f in fs if not os.path.islink(f'{S}/{f}'))
	j = json.dumps({**meta, 'files': {f: h(f'{S}/{f}') for f in fs}}, ensure_ascii=False).encode(); raw = io.BytesIO()
	with tarfile.open(fileobj=raw, mode='w', format=tarfile.USTAR_FORMAT) as t:
		i = tarfile.TarInfo('.PKG.json'); i.size = len(j); t.addfile(i, io.BytesIO(j))
		for f in fs:
			t.inodes = {}  # every file whole, no hard links
			i = t.gettarinfo(f'{S}/{f}', f); i.uid = i.gid = 0; i.uname = 'root'; i.gname = 'wheel'; i.mode &= 0o755
			if i.isreg():
				with open(f'{S}/{f}', 'rb') as o: t.addfile(i, o)
			else: t.addfile(i)
	z = gzip.compress(raw.getvalue(), 9, mtime=0); open(f'{R}/{a}', 'wb').write(z); new += 1
	idx[p] = {**meta, 'file': a, 'size': len(z), 'sha256': hashlib.sha256(z).hexdigest()}
json.dump({'packages': idx}, open(R + '/index.json', 'w'), ensure_ascii=False, indent=1)
print(f'{len(idx)} packages, {new} new, {sum(m["size"] for m in idx.values()) / 1e6:.0f} MB to download, {sum(m["installed"] for m in idx.values()) / 1e6:.0f} MB on disk')
