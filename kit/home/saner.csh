# read by .cshrc and .login (csh and tcsh)
if (-x /usr/local/bin/less) then
    if (" $path " !~ *" /usr/local/bin "*) set path = (/usr/local/bin $path)
    if (" $path " !~ *" /usr/local/sbin "*) set path = ($path /usr/local/sbin)
    setenv XFILESEARCHPATH "/usr/local/share/app-defaults/%N%C:/usr/local/share/app-defaults/%N:/usr/X11R6/lib/X11/%L/%T/%N%C:/usr/X11R6/lib/X11/%T/%N%C:/usr/X11R6/lib/X11/%T/%N"
    if (! $?LC_CTYPE) setenv LC_CTYPE en_US.UTF-8
    setenv PATH_LOCALE /usr/local/share/locale
    setenv XLOCALEDIR /usr/local/share/X11/locale
    if ($?prompt) then
	setenv PAGER /usr/local/bin/less
	setenv LESS -iMR
	alias more less
	alias ls 'ls --color=auto'
	if ($?tcsh) then
	    bindkey "\e[3~" delete-char
	    bindkey "\e[H" beginning-of-line
	    bindkey "\e[F" end-of-line
	endif
    endif
endif
