# module ES1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# C
	.space 1
Lv2:			# R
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
	copy sa dx
	ldx ,x i Lp2
	jmp ,x 0
Ll2:
	saa 1
	sta i Lp3
	jmp Ll0
Ll3:
	saa 2
	sta i Lp3
	jmp Ll0
Ll4:
	saa 3
	sta i Lp3
	jmp Ll0
Ll1:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	jpl i Lp8
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lb0
Lp3:	.word Lv2
Lp5:	.word Lt1
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word _5QUIT
Lb0:
	.word Ll2
	.word Ll3
	.word Ll4
Lt1:
	.word 0x4934
