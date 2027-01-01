reader_opens:
	lwz 3,16(30); addi 3,3,1; stw 3,16(30)
	lwz 3,8(30); b $2513c
writer_opens:	# after the check that sends a writer who won't wait away
	lwz 3,20(30); addi 3,3,1; stw 3,20(30)
	lwz 0,12(30); b $251e8
wait_writer:
	mr 3,30; mr 4,31; bl fifo_wait_writer; mr 29,3; b $25248
wait_reader:
	mr 3,30; mr 4,31; bl fifo_wait_reader; mr 29,3; b $25248
fifo_eof:	# no writer and nothing left: end of file, however often one asks
	lwz 3,64(26); lwz 0,12(3); cmpwi 0,0; bne 1f
	lwz 0,46(30); cmpwi 0,0; bne 1f
	li 3,0; b $25378
1:	andi. 0,31,16; bne 2f; b $252f8
2:	b $252ec
other_minor:
	mr 3,25; mr 4,26; mr 5,27; bl mmdev; mr 28,3; b $12934
tick:	# the clock, stirred into the random pool at every read and write
	mr 26,4
	addi 9,2,RNG+32; lwz 10,128(9); addi 11,10,4; rlwinm 11,11,0,25,29; stw 11,128(9)
	lwzx 12,9,10; rotlwi 12,12,7; mftb 0; xor 12,12,0; xor 12,12,5; stwx 12,9,10
	b $9f04
em_input:
	lwz 4,2(4); cmpwi 4,0; beq 1f; b $2e5ac
1:	b $2e5d0
kbd_input:
	rlwinm 3,3,0,24,31; cmpwi 4,0; beq 1f; lwz 4,2(4); cmpwi 4,0; beq 1f; b $2f44c
1:	b $2f468
wina_closed:
	mr 3,31; b x_gone
closing:
	lwz 0,6(4); cmpwi 0,0; bge 1f; stw 3,56(1); mr 3,4; bl x_closing; lwz 3,56(1); lwz 4,152(3)
1:	lwz 12,438(4); b $2d66c
