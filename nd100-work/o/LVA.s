# module LVA: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# TWO
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 158
	copy sb da
	aaa -118
	sta ,b -120
	add Lp1
	sta ,b -119
	lda ,b -122
	sax 0
	sta ,x i ,b -120
	lda ,b -122
	ldx Lp2
	sta ,x i ,b -120
	lda ,b -122
	sax 1
	sta ,x i ,b -119
	sax 0
	lda ,x i ,b -120
	ldx Lp3
	add ,x i ,b -120
	sax 1
	add ,x i ,b -119
	jpl i Lp4
Lp0:	.word _5ENTR
Lp1:	.word 150
Lp2:	.word 149
Lp3:	.word 149
Lp4:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp5
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	ldx ,b -126
	sta ,x 6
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
Lp5:	.word _5INIT
Lp6:	.word Lr0
Lp7:	.word _5ERET
Lp8:	.word Lv1
Lp9:	.word Lt0
Lp10:	.word _5UTI4
Lp11:	.word _5QUIT
Lt0:
	.word 0x4937
