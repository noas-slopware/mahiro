#!/usr/bin/env python3
# Compile the kernel fixes and put them into ../fix-kernel (OTSocketLib's part goes into ../fix-otsocketlib).
#   build.py [DIR]     DIR/LIB/code, if given, is Tenon's code section: every patched word is compared
# LIB.fix says what to change, LIB.s and LIB.c are appended to the library's code.
import re, subprocess, sys, os, tempfile
H = os.path.dirname(os.path.abspath(__file__)); W = os.environ.get('MT_WORK', os.path.expanduser('~/.cache/g4-machten'))
P = W + '/xc/bin/powerpc-apple-machten4-'; TD = tempfile.TemporaryDirectory(); T = TD.name; CHECK = sys.argv[1] if len(sys.argv) > 1 else None
CODE = dict(UnixLib=0x341f0, UnixServLib=0x16bd8, MachLib=0x12dd0, FFSLib=0xe894, OTSocketLib=0xed38, MachTen=0x1400c)
DATA = dict(UnixLib=0xd3ac, UnixServLib=0x46dc, MachLib=0x6d04, FFSLib=0x26a8, MachTen=0x23a4); TOC = dict(UnixLib=0x8000)
NET = 0xf050  # where the rest of fix-otsocketlib ends
COND = dict(beq=0x41820000, bne=0x40820000, blt=0x41800000, bge=0x40800000, bgt=0x41810000, ble=0x40810000)
run = lambda *a, **k: subprocess.run(a, check=True, capture_output=True, text=True, **k).stdout

def asm(text):  # -> code, [(offset, symbol)], {symbol: offset}
    open(T + '/x.s', 'w').write(text); run(P + 'as', '-mppc', '-many', '-o', T + '/x.o', T + '/x.s')
    run(P + 'objcopy', '-O', 'binary', '-j', '.text', T + '/x.o', T + '/x.bin')
    rel = [(int(m[1], 16), m[2], m[3]) for m in re.finditer(r'^([0-9a-f]{8}) (\S+) +(\S+)', run(P + 'objdump', '-r', '-j', '.text', T + '/x.o'), re.M)]
    sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^([0-9a-f]+) \w (\S+)$', run(P + 'nm', T + '/x.o'), re.M)}
    return bytearray(open(T + '/x.bin', 'rb').read()), rel, sym

def build(lib, base=None, defs=()):
    out = []; names = {}; glue = set(); patches = []; bss = 0; zeros = 0; ident = None; known = set(); D = list(defs)
    for l in open(f'{H}/{lib}.fix'):
        l = l.split('#')[0].split()
        if not l: continue
        if l[0] == 'lib': ident = (int(l[2]), int(l[3]))
        elif l[0] == 'bss': D.append(f'-D{l[1]}={((DATA[lib] + 15) & ~15) - TOC.get(lib, 0)}'); bss = ((DATA[lib] + 15) & ~15) + int(l[2])
        elif l[0] == 'glue': names[l[1]] = int(l[2], 16); glue.add(l[1])
        elif l[0] == 'own': names[l[1]] = int(l[2], 16)  # a function of this library
        elif l[0] == 'known': D.append(f'-D{l[1]}={l[2]}'); known.add(int(l[2]))  # Tenon's own data
        elif l[0] == 'zeros': D.append(f'-D{l[1]}={l[2]}'); zeros = int(l[2])
        else: patches.append((int(l[0], 16), int(l[1], 16), l[2], ' '.join(l[3:])))
    base = base or (CODE[lib] + 15) & ~15; text = ''; code = bytearray(); sym = {}
    if os.path.exists(f'{H}/{lib}.c'):
        text = run(P + 'gcc', '-O2', '-fno-strict-aliasing', '-ffreestanding', '-fno-builtin', '-fno-tree-loop-distribute-patterns', '-fno-jump-tables', '-mno-altivec',
                   '-msoft-float', '-mcpu=603', '-Wall', '-Werror', *D, '-S', '-o', '-', f'{H}/{lib}.c')
        text = re.sub(r'_section_\.text:.*', '', text, flags=re.S)
    cfun = set(re.findall(r'^\.(\w+):', text, re.M))
    if os.path.exists(f'{H}/{lib}.s'):
        s = re.sub(r'#.*', '', open(f'{H}/{lib}.s').read()); s = re.sub(r'\$([0-9a-f]+)', r'A_\1', s)
        for d in D: k, v = d[2:].split('='); s = re.sub(rf'\b{k}\b', v, s)
        s = re.sub(r'\b(bl?)\s+(\w+)', lambda m: m[1] + ' ' + ('.' if m[2] in cfun or m[2] in names else '') + m[2], s)
        text += '\n\t.csect .text[PR],5\n' + ''.join(f'\t.globl {x}\n' for x in re.findall(r'^([a-z]\w+):', s, re.M)) + s + '\n'
    if zeros: text += f'\t.align 4\nzeros_:\t.space {zeros}\n'
    if text:
        code, rel, sym = asm(text)
        for off, kind, name in rel:
            n = name.split('[')[0].lstrip('.')
            w = int.from_bytes(code[off:off + 4], 'big')
            if n in sym and '.' + n not in sym: sym['.' + n] = sym[n]
            if n == 'text': continue
            assert w >> 26 == 18, (lib, hex(off), kind, name, hex(w))
            t = int(n[2:], 16) if n.startswith('A_') else names[n] if n in names else base + sym['.' + n if n in cfun else n]
            code[off:off + 4] = (18 << 26 | (t - base - off) & 0x3fffffc | w & 1).to_bytes(4, 'big')
            if n in glue and w & 1:
                assert code[off + 4:off + 8].hex() in ('4ffffb82', '60000000'), (lib, name)
                code[off + 4:off + 8] = bytes.fromhex('80410014')
        dis = run(P + 'objdump', '-d', T + '/x.o')
        assert lib == 'MachLib' or not re.search(r'\bf\d+,', dis), 'uses a float register'
        if lib not in ('MachLib', 'MachTen'):  # assembly that means it
          for m in re.finditer(r'(-?\d+)\(r2\)|addis? +r\d+,r2,(-?\d+)', dis): assert int(m[1] or m[2]) in known or bss and int(m[1] or m[2]) >= DATA[lib] - TOC.get(lib, 0), (lib, m[0], 'uses the TOC')
    orig = open(f'{CHECK}/{lib}/code', 'rb').read() if CHECK else None
    for at, old, op, arg in patches:
        if orig: 
            have = int.from_bytes(orig[at:at + 4], 'big')
            if have != old: print(f'{lib} {at:x} is {have:08x}, not {old:08x}'); global bad; bad = 1
        m = re.match(r'^(b|bl|beq|bne|blt|bge|bgt|ble)$', op)
        if m:
            t = base + (sym.get('.' + arg, sym.get(arg))) if arg in sym or '.' + arg in sym else int(arg, 16)
            w = (18 << 26 | (t - at) & 0x3fffffc | (op == 'bl')) if op in ('b', 'bl') else COND[op] | (t - at) & 0xfffc
            assert op in ('b', 'bl') or abs(t - at) < 0x8000, (lib, hex(at), 'too far')
        else: w = int.from_bytes(asm('\t.csect .text[PR],5\n\t%s %s\n' % (op, arg))[0][:4], 'big')
        out.append((at, old, w))
    return ident, base, bss, out, bytes(code), sym
bad = 0
if __name__ == '__main__':
    t = ''
    for lib in ('UnixLib', 'UnixServLib', 'MachLib', 'FFSLib', 'MachTen'):
        i, base, bss, p, code, sym = build(lib); z = len(code); code = code.rstrip(b'\0'); 
        t += f'lib {lib} {i[0]} {i[1]} {base} {z} {bss}\n' + ''.join('%x %08x %08x\n' % x for x in p) + ''.join('+' + code[k:k + 48].hex() + '\n' for k in range(0, len(code), 48))
        print(lib, len(p), 'words changed,', z, 'bytes added')
    i, base, bss, p, code, sym = build('OTSocketLib', NET)
    print('OTSocketLib', len(p), 'words changed,', len(code), 'bytes added')
    n = 'my $base = 0x%x; my @fix4 = (%s);\nmy $new = join \'\', qw(\n%s);\n' % (base, ', '.join('[0x%x, 0x%08x, 0x%08x]' % x for x in p), ''.join(code[k:k + 48].hex() + '\n' for k in range(0, len(code), 48)))
    assert not bad
    f = H + '/../fix-otsocketlib'; s = open(f).read(); open(f, 'w').write(s[:s.index('#<\n') + 3] + n + s[s.index('#>\n'):])
    f = H + '/../fix-kernel'; s = open(f).read(); open(f, 'w').write(s[:s.index('__END__\n') + 8] + t)
