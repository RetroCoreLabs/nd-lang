# module EC6: ND-100 code for nd100-as, written by plancc
	.text
Lv1:			# STACK
	.space 301
Lv2:			# ARR
	.space 4
Lv3:			# R
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv1
	.word 301
	.word 0
	.word 0
	stz i Lp1
	stz i Lp2
Ll2:
	lda i Lp2
	sax 0
	sta ,x i Lp3
	add i Lp1
	sta i Lp1
	ldx i Lp2
	copy ad1 sx da
	sta i Lp2
	sat 3
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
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
Lp0:	.word _5INIT
Lp1:	.word Lv3
Lp2:	.word _GI
Lp3:	.word Lv2
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word _5QUIT
Lt0:
	.word 0x4937
