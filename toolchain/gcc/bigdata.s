# The start code in mtpef.cc, for programs with big data: as -mppc, then objcopy -O binary -j .text
# r2 points at: this code, 0, the code section, unused, size, size of the image, image, list, entry, alignment - 1, malloc, write, _exit, imports...
	.csect .text[PR]
	mflr 0
	stw 0,8(1)
	stwu 1,-96(1)
	stw 3,64(1)
	stw 4,68(1)
	stw 5,72(1)
	lwz 3,16(2)
	addi 3,3,4096
	lwz 12,40(2)
	lwz 0,0(12)
	stw 2,20(1)
	mtctr 0
	lwz 2,4(12)
	bctrl
	lwz 2,20(1)
	cmpwi 3,0
	bne L..ok
	li 3,2
	lwz 4,24(2)
	addi 4,4,-20
	li 5,18
	lwz 12,44(2)
	lwz 0,0(12)
	mtctr 0
	lwz 2,4(12)
	bctrl
	lwz 2,20(1)
	li 3,127
	lwz 12,48(2)
	lwz 0,0(12)
	mtctr 0
	lwz 2,4(12)
	bctrl
L..ok:
	lwz 9,36(2)
	add 3,3,9
	andc 10,3,9
	lwz 4,24(2)
	addi 4,4,-4
	addi 5,10,-4
	lwz 6,20(2)
	srwi. 0,6,2
	beq L..z
	mtctr 0
L..c:
	lwzu 0,4(4)
	stwu 0,4(5)
	bdnz L..c
L..z:
	lwz 7,16(2)
	sub 7,7,6
	srwi. 0,7,2
	beq L..r
	mtctr 0
	li 0,0
L..zl:
	stwu 0,4(5)
	bdnz L..zl
L..r:
	lwz 6,28(2)
	addi 6,6,-2
	lwz 11,8(2)
	mr 5,10
L..n:
	lhzu 8,2(6)
	clrlwi 7,8,30
	srwi 9,8,2
	add 5,5,9
	cmpwi 7,1
	mr 4,10
	beq L..a
	mr 4,11
	blt L..a
	cmpwi 7,2
	beq L..i
	cmpwi 9,0
	bne L..n
	b L..go
L..i:
	lhzu 8,2(6)
	slwi 8,8,2
	addi 8,8,40
	lwzx 4,2,8
L..a:
	lwz 0,0(5)
	add 0,0,4
	stw 0,0(5)
	b L..n
L..go:
	lwz 9,32(2)
	add 9,9,10
	lwz 0,0(9)
	mtctr 0
	lwz 2,4(9)
	lwz 3,64(1)
	lwz 4,68(1)
	lwz 5,72(1)
	addi 1,1,96
	lwz 0,8(1)
	mtlr 0
	bctr
