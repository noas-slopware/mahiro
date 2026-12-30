# read by .cshrc and .login (csh and tcsh): the new programs come first
if (-x /opt/saner/bin/less) then
    if ("$path" !~ */opt/saner/bin*) set path = (/opt/saner/bin $path /opt/saner/sbin)
    setenv XFILESEARCHPATH "/opt/saner/share/app-defaults/%N%C:/opt/saner/share/app-defaults/%N:/usr/X11R6/lib/X11/%L/%T/%N%C:/usr/X11R6/lib/X11/%T/%N%C:/usr/X11R6/lib/X11/%T/%N"
    if (! $?LC_CTYPE) setenv LC_CTYPE en_US.UTF-8
    setenv PATH_LOCALE /opt/saner/share/locale
    setenv XLOCALEDIR /opt/saner/share/X11/locale
    if ($?prompt) then
	setenv PAGER /opt/saner/bin/less
	setenv LESS -iMR
	alias more less
	alias ssh dbclient
	alias ls 'ls --color=auto'
	if ($?tcsh) then
	    bindkey "\e[3~" delete-char
	    bindkey "\e[H" beginning-of-line
	    bindkey "\e[F" end-of-line
	endif
    endif
endif
