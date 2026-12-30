#!/bin/sh
# hyfetch 1.99.0 (pure Python and one bash script) that knows MachTen, and macinfo, which asks Mac OS about the machine
. "$(dirname "$0")/../common.sh"; HERE=$(cd "$(dirname "$0")" && pwd)
S=$DEP/share/hyfetch; mkdir -p $S $DEP/bin; $CC -o $DEP/bin/macinfo $HERE/macinfo.c || exit 1
rsync -a --delete --exclude=__pycache__ $W/w/hyfetch/hyfetch $S/; cp $HERE/machten.py $S/hyfetch/distros/
python3 -I - $S/hyfetch <<'P' || exit 1
import sys, re
R = sys.argv[1]; sys.path.insert(0, R + '/distros')
def r(p, *pairs):
	s = open(f'{R}/{p}').read()
	for a, b in pairs: assert a in s, (p, a); s = s.replace(a, b, 1)
	open(f'{R}/{p}', 'w').write(s)
r('distros/distro_detector.py', ("    if name.startswith('minix'):", "    if name.startswith('power machten') or name.startswith('machten'):\n        from .machten import machten\n        return machten\n\n    if name.startswith('minix'):"))
art = open(R + '/distros/machten.py').read().split('ascii=r"""\n')[1].split('"""')[0].replace('\\', '\\\\')
r('scripts/neowofetch',
  ('#!/usr/bin/env bash\n', '#!/usr/local/bin/bash\n[[ ":$PATH:" == *:/usr/local/bin:* ]] || PATH=/usr/local/bin:$PATH\n'),
  ('        *BSD|DragonFly|Bitrig)\n            os=BSD\n', '        machten|*BSD|DragonFly|Bitrig)\n            os=BSD\n'),
  ('            if [[ -f /bedrock/etc/bedrock-release', '            if [[ $kernel_name = machten ]]; then\n                distro="Power MachTen 4.1.4"\n\n            elif [[ -f /bedrock/etc/bedrock-release'),
  ('                model=$(kenv smbios.system.version)\n', '                model=$(kenv smbios.system.version)\n            elif [[ $kernel_name = machten ]]; then\n                model="$(macinfo model), $(macinfo macos)"\n'),
  ('            cpu="$(sysctl -n hw.model)"\n            cpu="${cpu/[0-9]\\.*}"\n', '            cpu="$(sysctl -n hw.model)"\n            [[ $kernel_name = machten ]] && cpu=$(macinfo cpu)\n            cpu="${cpu/[0-9]\\.*}"\n'),
  ('            speed="$(sysctl -n hw.cpuspeed)"\n', '            speed="$(sysctl -n hw.cpuspeed)"\n            [[ $kernel_name = machten ]] && speed=$(macinfo mhz)\n'),
  ('                "OpenBSD"*) ;;\n                *) mem_free=', '                "OpenBSD"*) ;;\n                machten) mem_free=$(macinfo free) ;;\n                *) mem_free='),
  ('        *)  machine_arch=$kernel_machine ;;\n    esac\n', '        *)  machine_arch=$kernel_machine ;;\n    esac\n    [[ $kernel_name = machten ]] && machine_arch=$kernel_machine\n'),
  ('        sh|ash|dash|es) ;;', '        sh|csh|ash|dash|es) ;;'),
  # the kernel took the Mac's clock, which is local time, for UTC
  ('            boot=${boot/,*}\n', '            boot=${boot/,*}\n            [[ $kernel_name = machten ]] && boot=$(date -d "$(date -u -d "@$boot" "+%F %T")" +%s)\n'),
  ('            has kiss       && tot kiss l\n', '            has mihari     && dir "/usr/local/var/pkg/*.json"\n            has kiss       && tot kiss l\n'),
  ('get_resolution() {\n', 'get_resolution() {\n    [[ $kernel_name = machten ]] && { resolution=$(macinfo screen); return; }\n'),
  ('        "Minix"*)\n', '        "Power MachTen"*)\n            set_colors 4 5\n            read -rd \'\' ascii_data <<\'EOF\'\n' + art + 'EOF\n        ;;\n\n        "Minix"*)\n'))
P
bash -n $S/hyfetch/scripts/neowofetch || exit 1
cat > $DEP/bin/hyfetch <<'P'
#!/usr/local/bin/python3.15
import os, sys
if '/usr/local/bin' not in os.environ.get('PATH', '').split(':'): os.environ['PATH'] = '/usr/local/bin:' + os.environ.get('PATH', '/bin:/usr/bin')
sys.path.insert(0, '/usr/local/share/hyfetch')
from hyfetch.main import run
run()
P
chmod 755 $DEP/bin/hyfetch $S/hyfetch/scripts/neowofetch; ln -sf ../share/hyfetch/hyfetch/scripts/neowofetch $DEP/bin/neowofetch
$W/build/python-host/python -m compileall -q -s $STAGE --invalidation-mode unchecked-hash $S/hyfetch || exit 1
du -sh $S
