# module DQ9: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# PM
	.space 2
Lr0:			# F
Ll4:
	copy ad1 sl dx
	jpl i Lp0
	.word 8
	copy sb da
	aaa -116
	sta ,b -120
	stz ,b -119
	stz ,b -118
	lda ,b -118
	ldt ,b -122
	skp dt gre sa
	jmp Ll3
Ll2:
	lda ,b -118
	sax 0
	sta ,x i Lp2
	sta ,b -119
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -122
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	sax 0
	lda ,x i ,b -120
	add ,b -119
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word Lv2
Lp3:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp4
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp5
	jpl i Lp6
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp6
	jpl i Lp10
Lp4:	.word _5INIT
Lp5:	.word Lr0
Lp6:	.word _5ERET
Lp7:	.word Lv1
Lp8:	.word Lt0
Lp9:	.word _5UTI4
Lp10:	.word _5QUIT
Lt0:
	.word 0x4937
