# module PR4: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# K
	.space 1
Lr0:			# DOWN
Ll4:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	lda ,b -122
	jaf Ll1
	saa 0
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -122
	sat 1
	skp da eql st
	jmp Ll3
	saa 1
	jpl i Lp2
Ll3:
Ll2:
	lda ,b -122
	sta ,b -120
	add i Lp4
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	jmp Lk0
Lp0:	.word _5ENTR
Lp2:	.word _5LEAV
Lp4:	.word Lv1
Lp5:	.word Lv2
Lk0:
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	lda i Lp4
	add ,b -120
	sta i Lp5
	jpl i Lp2
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp7
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp10
	jpl i Lp11
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp12
	jpl i Lp11
	jpl i Lp13
Lp7:	.word _5INIT
Lp8:	.word Lv1
Lp9:	.word Lt0
Lp10:	.word Lr0
Lp11:	.word _5ERET
Lp12:	.word _5UTI4
Lp13:	.word _5QUIT
Lt0:
	.word 0x4936
