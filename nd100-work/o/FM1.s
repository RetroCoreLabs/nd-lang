# module FM1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# BUF
	.space 128
Lv2:			# AT
	.space 1
Lv3:			# I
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
	stz i Lp3
	copy sa dt
	lda i Lp3
	skp dt gre sa
	jmp Ll3
Ll2:
	lda i Lp3
	sta i Lp2
	ldx i Lp3
	copy ad1 sx da
	sta i Lp3
	ldt i Lp2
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
	ldt Lp5
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	jpl i Lp8
Lp0:	.word _5INIT
Lp1:	.word 252
Lp2:	.word Lv2
Lp3:	.word Lv3
Lp5:	.word Lt0
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word _5QUIT
Lt0:
	.word 0x4937
