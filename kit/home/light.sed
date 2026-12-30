# AfterStep's .steprc, light. Runs over the user's own file, so everything else in it stays.
s/^StdForeColor[ 	].*/StdForeColor 		#495057/
s/^StdBackColor[ 	].*/StdBackColor 		#e9ecef/
s/^HiForeColor[ 	].*/HiForeColor 		#1f2328/
s/^HiBackColor[ 	].*/HiBackColor 		#ffc2d9/
s/^MenuBackColor[ 	].*/MenuBackColor		#ffffff/
s/^MenuForeColor[ 	].*/MenuForeColor		#1f2328/
s/^TextureMaxColors[ 	].*/TextureMaxColors 64 64 64 64/
s/^TitleTextureColor[ 	].*/TitleTextureColor	#ffe3ee	#ffb8d3/
s/^UTitleTextureColor[ 	].*/UTitleTextureColor	#ffffff	#dee2e6/
s/^MTitleTextureColor[ 	].*/MTitleTextureColor	#ffe3ee	#ffb8d3/
s/^MenuTextureColor[ 	].*/MenuTextureColor	#ffffff	#eef1f4/
s/^\*AnimateColor .*/*AnimateColor #adb5bd/
s/^\*PagerBack .*/*PagerBack #ffffff/
s/^\*PagerFore .*/*PagerFore #868e96/
s/^\*PagerHilight .*/*PagerHilight #ffd6e7/
s/xsetroot -solid red4/xsetroot -solid "#dbe4ee"/
s/^\(\*Wharf xload .*\)-hl black -bg "#8e8a9e"/\1-hl "#868e96" -fg "#d6336c" -bg "#ffffff"/
# not installed: Emacs, the games
/^\*Wharf emacs/s/^/#/
/^	*  *Exec   "GNU Emacs"/s/^/#/
# the dock on the right
/^\*WharfColumns/i\
*WharfTextureType 1\
*WharfTextureColor #ffffff #dee2e6\
*WharfMaxColors 32\
*WharfBgColor #f1f3f5
