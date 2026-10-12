# module DQ12: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# GI
	.space 1
Lr0:			# F
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 6
	copy sb da
	aaa -118
	sta ,b -120
	stz ,b -119
	lda i Lp1
	sax 0
	sta ,x i ,b -120
	sta ,b -119
	sax 0
	add ,x i ,b -120
	jpl i Lp2
Lp0:	.word _5ENTR
Lp1:	.word Lv2
Lp2:	.word _5LEAV
Lr1:			# G
Ll5:
	copy ad1 sl dx
	jpl i Lp3
	.word 3
	stz ,b -120
	stz i Lp4
	lda i Lp4
	ldt ,b -122
	skp dt gre sa
	jmp Ll4
Ll3:
	lda ,b -122
	sta ,b -120
	ldx i Lp4
	copy ad1 sx da
	sta i Lp4
	ldt ,b -122
	skp dx eql st
	jmp Ll3
Ll4:
Ll1:
Ll2:
	lda ,b -120
	jpl i Lp6
Lp3:	.word _5ENTR
Lp4:	.word Lv2
Lp6:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp7
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp8
	jpl i Lp9
	sta ,b -122
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp10
	jpl i Lp9
	add ,b -122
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
	jpl i Lp9
	jpl i Lp14
Lp7:	.word _5INIT
Lp8:	.word Lr0
Lp9:	.word _5ERET
Lp10:	.word Lr1
Lp11:	.word Lv1
Lp12:	.word Lt0
Lp13:	.word _5UTI4
Lp14:	.word _5QUIT
Lt0:
	.word 0x4937
