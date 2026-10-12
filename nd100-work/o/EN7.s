# module EN7: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# Y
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
	saa 5
	sta i Lp1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp3
	jpl i Lp4
	jpl i Lp5
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lt0
Lp3:	.word _5UTI4
Lp4:	.word _5ERET
Lp5:	.word _5QUIT
Lt0:
	.word 0x4937
Lr1:			# AFTER1
Ll0:
	copy ad1 sl dx
	jpl i Lp6
	.word 2
	lda ,b -122
	add i Lp7
	jpl i Lp8
Lp6:	.word _5ENTR
Lp7:	.word Lv1
Lp8:	.word _5LEAV
Lv3:			# Z
	.space 1
Lr2:			# AFTER2
Ll1:
	copy ad1 sl dx
	jpl i Lp9
	.word 1
	lda ,b -122
	aaa 1
	sta i Lp10
	jpl i Lp11
Lp9:	.word _5ENTR
Lp10:	.word Lv3
Lp11:	.word _5LEAV
