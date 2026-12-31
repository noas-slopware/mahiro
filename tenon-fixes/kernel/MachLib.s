stop_here:	# frame in 3, new code in 4
	lwz 5,976(2); lwz 5,0(5); lwz 5,40(5)
	lwz 0,28(3); stw 0,20(5); lwz 0,52(3); stw 0,44(5); lwz 0,60(3); stw 0,48(5)
	lwz 5,0(4); b $117a8
preempted:	# still the program's registers, except 2 and 3. Below its stack pointer 224 bytes may be in use
	stwu 1,-512(1); stw 0,64(1)
	stw 4,76(1)
	stw 5,80(1)
	stw 6,84(1)
	stw 7,88(1)
	stw 8,92(1)
	stw 9,96(1)
	stw 10,100(1)
	stw 11,104(1)
	stw 12,108(1)
	lwz 3,976(2); lwz 3,0(3); lwz 3,40(3)
	lwz 0,44(3); stw 0,68(1); lwz 0,48(3); stw 0,72(1); lwz 0,20(3); stw 0,112(1)
	mfcr 0; stw 0,116(1); mfctr 0; stw 0,120(1); mfxer 0; stw 0,124(1); mflr 0; stw 0,128(1)
	stfd 0,144(1)
	stfd 1,152(1)
	stfd 2,160(1)
	stfd 3,168(1)
	stfd 4,176(1)
	stfd 5,184(1)
	stfd 6,192(1)
	stfd 7,200(1)
	stfd 8,208(1)
	stfd 9,216(1)
	stfd 10,224(1)
	stfd 11,232(1)
	stfd 12,240(1)
	stfd 13,248(1)
	mffs 0; stfd 0,136(1)
	bcl 20,31,1f
1:	mflr 4; addi 4,4,resume-1b; stw 4,20(3); stw 2,44(3)
	b $117c4
resume:	# back, maybe by way of a signal handler: put everything back and jump to where it was. A branch reaches
	# 32 MB and Mac OS may have put this library much further away, so the last six instructions run on the stack
	bcl 20,31,1f
1:	mflr 3; addi 3,3,last-1b; addi 5,1,256
	lwz 0,0(3); stw 0,0(5); lwz 0,4(3); stw 0,4(5); lwz 0,8(3); stw 0,8(5); lwz 0,12(3); stw 0,12(5); lwz 0,16(3); stw 0,16(5)
	lwz 3,112(1); addi 4,5,20; subf 0,4,3; clrlwi 0,0,6; oris 0,0,0x4800; stw 0,20(5)
	dcbst 0,5; dcbst 0,4; sync; icbi 0,5; icbi 0,4; sync; isync; mtctr 5
	lfd 0,136(1); mtfsf 255,0
	lfd 0,144(1)
	lfd 1,152(1)
	lfd 2,160(1)
	lfd 3,168(1)
	lfd 4,176(1)
	lfd 5,184(1)
	lfd 6,192(1)
	lfd 7,200(1)
	lfd 8,208(1)
	lfd 9,216(1)
	lfd 10,224(1)
	lfd 11,232(1)
	lfd 12,240(1)
	lfd 13,248(1)
	lwz 0,116(1); mtcrf 255,0; lwz 0,124(1); mtxer 0; lwz 0,128(1); mtlr 0
	lwz 4,76(1)
	lwz 5,80(1)
	lwz 6,84(1)
	lwz 7,88(1)
	lwz 8,92(1)
	lwz 9,96(1)
	lwz 10,100(1)
	lwz 11,104(1)
	lwz 12,108(1)
	lwz 3,120(1); bctr
last:	mtctr 3; lwz 2,68(1); lwz 3,72(1); lwz 0,64(1); addi 1,1,512
leave:	# on to the program: resume, or a signal handler. Neither needs the count register
	lwz 0,20(3); mtctr 0; li 0,1; lwz 4,980(2); sth 0,0(4); lwz 0,24(3); mtcrf 255,0
	lmw 4,52(3); lwz 0,36(3); lwz 1,40(3); lwz 2,44(3); lwz 3,48(3); bctr
near:	# registers of the program in 3: 0 if its code is close enough to its stack
	lwz 4,28(3); lwz 5,44(3); subf 4,5,4; addis 4,4,0x1f0; srwi 4,4,16; cmplwi 4,0x3e0; li 3,0; bltlr; li 3,1; blr
newer:	# where Mac OS 8.6 and later leave the registers of what was interrupted: 36 bytes after another kind of frame
	cmplwi 4,100; beq 1f
	cmplwi 4,0x2058; bne 2f; lwz 4,200(3); andi. 4,4,0xc000; cmplwi 4,0xc000; bne 2f	# MSR: a program, interrupts on
	addi 3,3,260; b $11768
1:	addi 3,3,256; b $11768
2:	b $11748
born:	# a new process goes to its program from here (threads of the kernel have no stack pointer yet and don't come by)
	mr 1,0; lwz 4,980(2); li 0,1; sth 0,0(4); b $11b48
