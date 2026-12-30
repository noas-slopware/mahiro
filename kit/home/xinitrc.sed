1a\
if [ -r /opt/saner/etc/env.sh ]; then . /opt/saner/etc/env.sh; fi\
[ -f /opt/saner/share/fonts/fonts.dir ] && xset +fp /opt/saner/share/fonts/
s/^xsetroot -grey/xsetroot -solid "#dbe4ee"/
