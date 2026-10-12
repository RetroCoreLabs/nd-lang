# module EA08: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
	.space 1
Lv4:			# D
	.space 1
Lv5:			# K
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	sta i Lp1
	sat 3
	skp dt mgre sa
	jmp i Lp2
	skp da mgre
	jmp i Lp2
	copy sa dx
	ldx ,x i Lp3
	jmp ,x 0
Ll2:
	stz i Lp4
	jmp i Lp5
Ll3:
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv5
Lp2:	.word Ll1
Lp3:	.word Lb0
Lp4:	.word Lv2
Lp5:	.word Ll0
Lp6:	.word Lv1
Lk0:
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	lda i Lp6
	aaa 1
	sta i Lp4
	stz i Lp7
	stz i Lp8
	jmp i Lp5
Ll1:
	lda i Lp6
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	jmp Lk1
Lp7:	.word Lv3
Lp8:	.word Lv4
Lp10:	.word Lv2
Lp11:	.word Lv1
Lk1:
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
	lda i Lp11
	aaa 1
	sta i Lp10
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	jpl i Lp15
Lp12:	.word Lt1
Lp13:	.word _5UTI4
Lp14:	.word _5ERET
Lp15:	.word _5QUIT
Lb0:
	.word Ll2
	.word Ll3
	.word Ll1
	.word Ll1
Lt1:
	.word 0x4934
