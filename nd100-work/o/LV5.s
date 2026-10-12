# module LV5: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# BIG
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 105
	copy sb da
	aaa -118
	sta ,b -120
	lda ,b -122
	sta ,b -119
	sax 100
	sta ,x i ,b -120
	ldx ,b -122
	lda ,x i ,b -120
	sax 100
	add ,x i ,b -120
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# BIGGER
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 155
	copy sb da
	aaa -118
	sta ,b -120
	lda ,b -122
	sta ,b -119
	ldx Lp3
	sta ,x i ,b -120
	ldx ,b -122
	lda ,x i ,b -120
	ldx Lp4
	add ,x i ,b -120
	jpl i Lp5
Lp2:	.word _5ENTR
Lp3:	.word 150
Lp4:	.word 150
Lp5:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp6
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl i Lp8
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp12
	jpl i Lp8
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	jpl i Lp14
Lp6:	.word _5INIT
Lp7:	.word Lr0
Lp8:	.word _5ERET
Lp9:	.word Lv1
Lp10:	.word Lt0
Lp11:	.word _5UTI4
Lp12:	.word Lr1
Lp13:	.word Lt1
Lp14:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
