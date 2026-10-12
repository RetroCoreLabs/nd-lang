# module DK2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# CH
	.space 1
Lv2:			# A
	.space 1
Lv3:			# B
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 3
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 65
	sta i Lp1
	saa 2
	sta ,b -122
	copy sb da
	aaa -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,b -121
	copy sb da
	aaa -121
	sta ,x 7
	lda Lp1
	sta ,x 8
	jpl i Lp2
	jpl i Lp3
	saa 2
	sta ,b -122
	copy sb da
	aaa -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,b -121
	copy sb da
	aaa -121
	sta ,x 7
	lda i Lp1
	aaa 1
	sta ,b -120
	copy sb da
	aaa -120
	sta ,x 8
	jpl i Lp2
	jpl i Lp3
	stz i Lp4
	saa 9
	sta ,b -122
	copy sb da
	aaa -122
	ldx ,b -126
	sta ,x 6
	lda Lp4
	sta ,x 7
	lda Lp5
	sta ,x 8
	jpl i Lp2
	jpl i Lp3
	saa 2
	sta ,b -122
	copy sb da
	aaa -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,b -121
	copy sb da
	aaa -121
	sta ,x 7
	lda Lp6
	sta ,b -120
	copy sb da
	aaa -120
	sta ,x 8
	jpl i Lp2
	jpl i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp3
	jpl i Lp9
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word _5MON_P
Lp3:	.word _5ERET
Lp4:	.word Lv2
Lp5:	.word Lv3
Lp6:	.word 300
Lp7:	.word Lt0
Lp8:	.word _5UTI4
Lp9:	.word _5QUIT
Lt0:
	.word 0x4934
