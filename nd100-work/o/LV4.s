# module LV4: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# INC1
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	aaa 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# ACC
Ll5:
	copy ad1 sl dx
	jpl i Lp2
	.word 14
	copy sb da
	aaa -115
	sta ,b -120
	aaa 4
	sta ,b -119
	stz ,b -117
	stz ,b -118
	lda ,b -118
	ldt ,b -122
	skp dt gre sa
	jmp Ll4
Ll3:
	lda ,b -118
	sha 1
	ldx ,b -118
	sta ,x i ,b -120
	saa 97
	ldt ,b -119
	sbyt
	lda ,x i ,b -120
	mpy Lp4
	add ,b -117
	ldt ,b -119
	sta ,b -116
	lbyt
	add ,b -116
	sta ,b -117
	copy ad1 sx da
	sta ,b -118
	ldt ,b -122
	skp dx eql st
	jmp Ll3
Ll4:
Ll1:
Ll2:
	sax 1
	lda ,x i ,b -120
	ldx ,b -126
	sta ,x 6
	jpl i Lp5
	jpl i Lp6
	add ,b -117
	jpl i Lp7
Lp2:	.word _5ENTR
Lp4:	.word 3
Lp5:	.word Lr0
Lp6:	.word _5ERET
Lp7:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp8
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp9
	jpl i Lp10
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	jpl i Lp14
Lp8:	.word _5INIT
Lp9:	.word Lr1
Lp10:	.word _5ERET
Lp11:	.word Lv1
Lp12:	.word Lt0
Lp13:	.word _5UTI4
Lp14:	.word _5QUIT
Lt0:
	.word 0x4937
