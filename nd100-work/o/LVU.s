# module LVU: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# P
	.space 4
Lv3:			# Q
	.space 3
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
	.word 5
	stz ,b -119
	stz ,b -120
	lda ,b -120
	ldt ,b -122
	skp dt gre sa
	jmp Ll4
Ll3:
	lda ,b -120
	sha 1
	ldx ,b -120
	sta ,x i Lp4
	saa 97
	radd sx da
	ldt Lp5
	sbyt
	lda ,x i Lp4
	mpy Lp6
	add ,b -119
	ldt Lp5
	sta ,b -118
	lbyt
	add ,b -118
	sta ,b -119
	copy ad1 sx da
	sta ,b -120
	ldt ,b -122
	skp dx eql st
	jmp Ll3
Ll4:
Ll1:
Ll2:
	sax 2
	lda ,x i Lp4
	sax 3
	ldt Lp5
	sta ,b -118
	lbyt
	mpy ,b -118
	sta ,b -118
	sax 3
	lda ,x i Lp4
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl i Lp8
	add ,b -118
	sax 1
	add ,x i Lp4
	add ,b -119
	jpl i Lp9
Lp2:	.word _5ENTR
Lp4:	.word Lv2
Lp5:	.word Lv3
Lp6:	.word 3
Lp7:	.word Lr0
Lp8:	.word _5ERET
Lp9:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp10
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp11
	jpl i Lp12
	sta i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp13
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	jpl i Lp16
Lp10:	.word _5INIT
Lp11:	.word Lr1
Lp12:	.word _5ERET
Lp13:	.word Lv1
Lp14:	.word Lt0
Lp15:	.word _5UTI4
Lp16:	.word _5QUIT
Lt0:
	.word 0x4937
