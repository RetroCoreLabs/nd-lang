# module QD123: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A4
	.space 2
Lv2:			# B4
	.space 2
Lv3:			# V
	.space 1
Lv4:			# W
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
	ldd i Lp2
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv3
Lp2:	.word Lv1
Lk0:
	jan Ll2
	skp da ueq
	skp dd mlst
	jmp Ll1
Ll2:
	saa 2
	sta i Lp1
Ll1:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jpl i Lp7
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word _5QUIT
Lt0:
	.word 0x4934
