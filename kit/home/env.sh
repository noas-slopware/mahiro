# read by .profile and .bashrc (sh and bash): the new programs come first
if [ -x /opt/saner/bin/less ]; then
	case ":$PATH:" in *:/opt/saner/bin:*) ;; *) PATH=/opt/saner/bin:$PATH:/opt/saner/sbin; export PATH ;; esac
	XFILESEARCHPATH="/opt/saner/share/app-defaults/%N%C:/opt/saner/share/app-defaults/%N:/usr/X11R6/lib/X11/%L/%T/%N%C:/usr/X11R6/lib/X11/%T/%N%C:/usr/X11R6/lib/X11/%T/%N"
	PAGER=/opt/saner/bin/less; LESS=-iMR; export XFILESEARCHPATH PAGER LESS
fi
