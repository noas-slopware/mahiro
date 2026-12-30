1a\
if [ -r /usr/local/etc/saner.sh ]; then . /usr/local/etc/saner.sh; fi\
[ -f /usr/local/share/fonts/fonts.dir ] && xset +fp /usr/local/share/fonts/\
[ -r /usr/local/etc/Xmodmap ] && xmodmap /usr/local/etc/Xmodmap
s/^xsetroot -grey/xsetroot -solid "#dbe4ee"/
