#!/bin/sh
# HTTPi 1.7.2: its own configure script (configure.inetd) asks about the site and writes the server, so that runs on the Mac.
. "$(dirname "$0")/../common.sh"; D=$DEP/share/httpi; mkdir -p $D; rsync -a --delete $W/w/httpi-1.7.2/ $D/; chmod -R u+w $D; ls $D | wc -l
