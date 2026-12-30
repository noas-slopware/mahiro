# read by .cshrc and .login (csh and tcsh): the new programs come first
if (-x /opt/saner/bin/less) then
    if ("$path" !~ */opt/saner/bin*) set path = (/opt/saner/bin $path /opt/saner/sbin)
    setenv XFILESEARCHPATH "/opt/saner/share/app-defaults/%N%C:/opt/saner/share/app-defaults/%N:/usr/X11R6/lib/X11/%L/%T/%N%C:/usr/X11R6/lib/X11/%T/%N%C:/usr/X11R6/lib/X11/%T/%N"
    if ($?prompt) then
	setenv PAGER /opt/saner/bin/less
	setenv LESS -iMR
	alias more less
	alias ssh dbclient
    endif
endif
