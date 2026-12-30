import os, re
for f in ('makefile','Makefile','x2p/makefile','x2p/Makefile'):
    if not os.path.exists(f): continue
    t=open(f).read()
    t='\n'.join(l for l in t.split('\n') if not re.search(r': *<(built-in|command.line)>|^<command|^<built',l) )
    t=re.sub(r"(\nminiperl: [^\n]*\n)(?:\t[^\n]*\n)+", r"\1\tcp ../perl-host/miniperl miniperl\n", t)
    open(f,'w').write(t)
