# module ET1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lr0:			# HI
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	lda ,b -120
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# LO
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 4
	lda ,b -121
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# MID
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 6
	lda ,b -119
	mpy Lp5
	add ,b -122
	add ,b -118
	jpl i Lp6
Lp4:	.word _5ENTR
Lp5:	.word 10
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
	saa -1
	swap cld sa dd
	ldt Lp9
	ldx ,b -126
	stf ,x 6
	jpl i Lp10
	jpl i Lp11
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp12
	jpl i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa -1
	swap cld sa dd
	ldt Lp14
	ldx ,b -126
	stf ,x 6
	jpl i Lp15
	jpl i Lp24
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp25
	jpl i Lp24
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 1
	ldx ,b -126
	sta ,x 6
	saa -1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	saa 2
	sta ,x 10
	jpl i Lp23
	jpl i Lp24
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp25
	jpl i Lp24
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 1
	swap cld sa dd
	ldt Lp20
	ldx ,b -126
	stf ,x 6
	jpl i Lp10
	jpl i Lp24
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp25
	jpl i Lp24
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	jmp Lk3
Lp7:	.word _5INIT
Lp8:	.word Lt0
Lp9:	.word Lt1
Lp10:	.word Lr0
Lp11:	.word _5ERET
Lp12:	.word _5UTI4
Lp13:	.word Lt2
Lp14:	.word Lt3
Lp15:	.word Lr1
Lp16:	.word Lt4
Lp17:	.word Lt5
Lp18:	.word Lr2
Lp19:	.word Lt6
Lp20:	.word Lt7
Lp21:	.word Lt8
Lk3:
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 3
	ldx ,b -126
	sta ,x 6
	saa -1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	saa 4
	sta ,x 10
	jpl i Lp18
	jpl i Lp11
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp12
	jpl i Lp11
	jpl i Lp26
Lp22:	.word Lt9
Lp23:	.word Lr2
Lp24:	.word _5ERET
Lp25:	.word _5UTI4
Lp26:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
Lt2:
	.word 0x4937
Lt3:
Lt4:
	.word 0x4937
Lt5:
Lt6:
	.word 0x4937
Lt7:
	.word 0x6162
Lt8:
	.word 0x4937
Lt9:
