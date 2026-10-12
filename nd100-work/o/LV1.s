# module LV1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# MIX
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 18
	copy sb da
	aaa -113
	aaa -1
	sta ,b -119
	aaa 5
	sta ,b -117
	aaa 3
	sta ,b -115
	lda ,b -122
	sta ,b -120
	aaa 1
	sta ,b -118
	sax 1
	sta ,x i ,b -119
	lda ,b -120
	ldx ,b -122
	sta ,x i ,b -119
	saa 120
	sax 0
	ldt ,b -117
	sbyt
	saa 121
	ldx ,b -122
	ldt ,b -117
	sbyt
	lda ,b -118
	aaa 2
	sax 0
	sta ,x i ,b -115
	lda ,b -120
	aaa 3
	sax 1
	sta ,x i ,b -115
	saa 3
	sta ,b -116
	sax 1
	lda ,x i ,b -119
	ldx ,b -116
	add ,x i ,b -119
	sax 0
	ldt ,b -117
	sta ,b -114
	lbyt
	add ,b -114
	ldx ,b -122
	ldt ,b -117
	sta ,b -114
	lbyt
	add ,b -114
	sax 0
	add ,x i ,b -115
	sax 1
	add ,x i ,b -115
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp2
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp3
	jpl i Lp4
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp4
	jpl i Lp8
Lp2:	.word _5INIT
Lp3:	.word Lr0
Lp4:	.word _5ERET
Lp5:	.word Lv1
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5QUIT
Lt0:
	.word 0x4937
