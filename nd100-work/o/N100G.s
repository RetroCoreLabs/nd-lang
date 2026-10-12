# module N100G: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lr0:			# SUB
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	lda ,b -122
	sub ,b -121
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# RW
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 1
	saa 5
	sta ,b -122
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# INV
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 2
	sta ,b -121
	lda ,b -122
	mpy Lp5
	jpl i Lp6
Lp4:	.word _5ENTR
Lp5:	.word 9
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
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 9
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	jpl i Lp9
	jpl i Lp10
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp11
	jpl i Lp10
	lda i Lp12
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	jpl i Lp9
	jpl i Lp10
	sta i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp12
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp10
	lda i Lp12
	ldx ,b -126
	sta ,x 6
	saa 7
	jpl i Lp14
	jpl i Lp10
	sta i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp12
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp10
	jpl i Lp16
	jpl i Lp10
	ldx ,b -126
	lda ,x 6
	sta i Lp12
	jpl i Lp17
Lp7:	.word _5INIT
Lp8:	.word Lt0
Lp9:	.word Lr0
Lp10:	.word _5ERET
Lp11:	.word _5UTI4
Lp12:	.word Lv1
Lp13:	.word Lt1
Lp14:	.word Lr2
Lp15:	.word Lt2
Lp16:	.word Lr1
Lp17:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
Lt2:
	.word 0x4934
