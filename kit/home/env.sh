# read by .profile and .bashrc (sh and bash): the new programs come first
if [ -x /opt/saner/bin/less ]; then
	case ":$PATH:" in *:/opt/saner/bin:*) ;; *) PATH=/opt/saner/bin:$PATH:/opt/saner/sbin; export PATH ;; esac
	XFILESEARCHPATH="/opt/saner/share/app-defaults/%N%C:/opt/saner/share/app-defaults/%N:/usr/X11R6/lib/X11/%L/%T/%N%C:/usr/X11R6/lib/X11/%T/%N%C:/usr/X11R6/lib/X11/%T/%N"
	: ${LC_CTYPE:=en_US.UTF-8}; PATH_LOCALE=/opt/saner/share/locale; XLOCALEDIR=/opt/saner/share/X11/locale; export LC_CTYPE PATH_LOCALE XLOCALEDIR
	PAGER=/opt/saner/bin/less; LESS=-iMR; export XFILESEARCHPATH PAGER LESS
	case $- in *i*) alias ls='ls --color=auto' ;; esac
fi
