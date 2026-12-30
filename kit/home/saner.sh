# read by .profile and .bashrc (sh and bash)
if [ -x /usr/local/bin/less ]; then
	case ":$PATH:" in *:/usr/local/bin:*) ;; *) PATH=/usr/local/bin:$PATH ;; esac
	case ":$PATH:" in *:/usr/local/sbin:*) ;; *) PATH=$PATH:/usr/local/sbin ;; esac
	L=/usr/local/share/app-defaults; X=/usr/X11R6/lib/X11
	XFILESEARCHPATH="$L/%N%C:$L/%N:$X/%L/%T/%N%C:$X/%T/%N%C:$X/%T/%N"; unset L X
	: ${LC_CTYPE:=en_US.UTF-8}; PATH_LOCALE=/usr/local/share/locale; XLOCALEDIR=/usr/local/share/X11/locale
	PAGER=/usr/local/bin/less; LESS=-iMR; export PATH LC_CTYPE PATH_LOCALE XLOCALEDIR XFILESEARCHPATH PAGER LESS
	case $- in *i*) alias ls='ls --color=auto' ;; esac
fi
