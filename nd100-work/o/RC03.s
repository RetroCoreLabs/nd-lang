# module RC03: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# B
	.space 1
Lv2:			# C
	.space 1
Lv3:			# D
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
	lda Lp1
	sta i Lp2
	sta i Lp3
	.word 0154760
	ldt i Lp3
	rdiv st
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	jpl i Lp8
Lp0:	.word _5INIT
Lp1:	.word 300
Lp2:	.word Lv1
Lp3:	.word Lv2
Lp4:	.word Lv3
Lp5:	.word Lt0
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word _5QUIT
Lt0:
	.word 0x4936
