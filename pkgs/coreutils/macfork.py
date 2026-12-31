"""macfork.py: put macfork.h into the coreutils sources (run in their folder)"""
import re
READ = 'basenc cksum comm cut expand-common fmt fold head join nl od paste pr ptx shuf sort tac tail tr numfmt tsort uniq wc csplit'.split()
def edit(f, *pairs):
	s = open(f).read()
	for a, b in pairs: assert s.count(a) == 1, (f, a, s.count(a)); s = s.replace(a, b)
	open(f, 'w').write(s)
def after_includes(f, text):
	s = open(f).read(); m = [x for x in re.finditer(r'^#\s*include [<"].*$', s[:s.index('\nmain (') if '\nmain (' in s else len(s)], re.M)]
	# not one inside a function or a late #if: the last of the first block
	e = m[0].end()
	for x in m[1:]:
		if s.count('\n', e, x.start()) > 25 or re.search(r'^[a-z].*[;{]$', s[e:x.start()], re.M): break
		e = x.end()
	d = s[:e].count('\n#if') - s[:e].count('\n#endif') + (s[:3] == '#if')
	while d > 0: e = s.index('\n#endif', e) + 7; e = s.index('\n', e) if s[e] != '\n' else e; d -= 1
	open(f, 'w').write(s[:e] + '\n' + text + s[e:])
for n in READ: after_includes(f'src/{n}.c', f'#define MF_READER {2 if n in ("wc", "sort", "tail") else 1}\n#define MF_READER_ASKS 0\n#include "macfork.h"')
# cat FILE > FILE copies the whole thing, everything else shows what's in it
after_includes('src/cat.c', 'static int cat_whole;\n#define MF_CAT 1\n#define MF_READER 1\n#define MF_READER_ASKS cat_whole\n#include "macfork.h"')
edit('src/cat.c',
 ('  /* Main loop.  */\n\n  infile = "-";', '  cat_whole = (out_isreg && argc - optind <= 1\n               && ! (number || show_ends || show_nonprinting || show_tabs || squeeze_blank));\n\n  /* Main loop.  */\n\n  infile = "-";'),
 ('          input_desc = STDIN_FILENO;\n', '          input_desc = STDIN_FILENO;\n          if (!cat_whole)\n            mf_data (input_desc);\n'))
after_includes('src/copy.c', '#include "macfork.h"')
edit('src/copy.c',
 ('                      omitted_permissions, &new_dst, &src_sb))\n        goto un_backup;\n', '''                      omitted_permissions, &new_dst, &src_sb))
        goto un_backup;
      if (x->data_copy_required && S_ISREG (src_mode))
        mf_info (src_name, dst_name);
'''),
 ('  if (copied_as_regular)\n    return delayed_ok;\n', '  if (copied_as_regular)\n    return delayed_ok;\n\n  if (S_ISDIR (src_mode) && (new_dst || x->preserve_mode || x->move_mode))\n    mf_info (src_name, dst_name);\n'))
# a gap in the resource fork part of a stream isn't zeros afterwards, so no holes there
after_includes('src/copy-file-data.c', '#include "macfork.h"')
edit('src/copy-file-data.c', ('  bool make_holes\n    = (', '  bool make_holes\n    = (! mf_stream (ifd) && '))
