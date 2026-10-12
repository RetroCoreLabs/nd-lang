# module EC5: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# P
	.space 6
Lr0:			# F
Ll4:
	copy ad1 sl dx
	jpl i Lp0
	.word 6
	stz ,b -119
	ldx ,b -121
	lda ,x i Lp1
	sta ,b -118
	stz ,b -117
	lda ,b -117
	ldt ,b -122
	skp dt gre sa
	jmp Ll3
Ll2:
	lda ,b -119
	aaa 1
	sta ,b -119
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -122
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	ldx ,b -121
	lda ,x i Lp1
	add ,b -118
	add ,b -119
	jpl i Lp3
Lp0:	.word _5ENTR
Lp1:	.word Lv2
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
	saa 2
	sax 1
	sta ,x i Lp5
	saa 3
	sax 2
	sta ,x i Lp5
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	jpl i Lp6
	jpl i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	jpl i Lp11
Lp4:	.word _5INIT
Lp5:	.word Lv2
Lp6:	.word Lr0
Lp7:	.word _5ERET
Lp8:	.word Lv1
Lp9:	.word Lt0
Lp10:	.word _5UTI4
Lp11:	.word _5QUIT
Lt0:
	.word 0x4937
