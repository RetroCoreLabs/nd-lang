# module EA09: ND-100 code for nd100-as, written by plancc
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
	lda i Lp6
	aaa 1
	sta i Lp4
	jmp i Lp5
Ll1:
	lda i Lp6
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	jmp Lk1
Lp8:	.word Lv2
Lp9:	.word Lv1
Lk1:
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
	lda i Lp9
	aaa 1
	sta i Lp8
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	jpl i Lp13
Lp10:	.word Lt1
Lp11:	.word _5UTI4
Lp12:	.word _5ERET
Lp13:	.word _5QUIT
Lb0:
	.word Ll2
	.word Ll3
	.word Ll1
	.word Ll1
Lt1:
	.word 0x4934
