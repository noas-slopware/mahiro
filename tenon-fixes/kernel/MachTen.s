x_ask:
	beq 1f; cmpwi 31,88; beq 1f; b $7e18
1:	b $7ddc
x_window:
	lwz 4,1812(2); lwz 3,0(4); cmpwi 3,0; bne 1f
	addi 4,2,4828; lhz 0,0(4); sth 0,56(1); rlwinm 0,0,0,31,29; sth 0,0(4)	# "nobody is logged in", no program for the window
	bl $b108
	addi 4,2,4828; lhz 0,56(1); lhz 3,0(4); rlwimi 3,0,0,30,30; sth 3,0(4)
	lwz 4,1812(2); lwz 3,0(4); cmpwi 3,0; bne 1f
	li 0,0; b 3f
1:	lwz 3,152(3); lwz 0,6(3); cmpwi 0,0; bgt 2f	# Cmd-T: the window manager looks after it
	lwz 4,1496(2); lwz 4,0(4); lwz 4,148(4); lwz 4,0(4); lha 4,50(4); neg 4,4; stw 4,6(3)
2:	lha 0,210(3); ori 0,0,256
3:	cmpwi 31,88; beq 4f; b $7e18
4:	lwz 4,1496(2); lwz 4,0(4); stw 0,152(4); b $7e40
x_bar:
	lwz 3,224(24); cmpwi 3,0; beq 1f; b $a0d0
1:	b $a0ec
x_may_close:
	bne 1f; lbz 0,194(30); cmpwi 0,11; beq 1f; b $b008
1:	b $b018
x_close:
	lwz 0,6(30); cmpwi 0,0; blt 1f; addi 3,30,2; b $b038
1:	li 0,1; sth 0,5382(2); b $b044	# Mac events go on, should X have died while it started
