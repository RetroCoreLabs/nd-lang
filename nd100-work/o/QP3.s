# module QP3: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A4
	.space 2
Lv2:			# V
	.space 1
Lv3:			# W
	.space 1
Lv4:			# X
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
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv2
Lk0:
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	stz i Lp2
	ldd Lp3
	std i Lp4
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp1
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	jmp Lk1
Lp2:	.word Lv3
Lp3:	.word 1
	.word 34464
Lp4:	.word Lv1
Lp5:	.word Lv2
Lk1:
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	jpl i Lp9
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5ERET
Lp9:	.word _5QUIT
Lt0:
	.word 0x4934
