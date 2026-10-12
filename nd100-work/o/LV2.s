# module LV2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lr0:			# IA
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 5
	ldx ,b -119
	lda ,x i ,b -122
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# BA
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 5
	ldx ,b -119
	ldt ,b -122
	lbyt
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# HB
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 4
	lda ,b -120
	jpl i Lp5
Lp4:	.word _5ENTR
Lp5:	.word _5LEAV
Lr3:			# LO
Ll3:
	copy ad1 sl dx
	jpl i Lp6
	.word 4
	lda ,b -121
	jpl i Lp7
Lp6:	.word _5ENTR
Lp7:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp8
	.word 18
	.word Lv0
	.word 301
	.word 0
	.word 0
	copy sb da
	aaa -116
	aaa -2
	sta ,b -122
	aaa 6
	sta ,b -121
	aaa 4
	sta ,b -120
	aaa 2
	sta ,b -119
	saa 7
	sax 3
	sta ,x i ,b -122
	saa 8
	sax 1
	sta ,x i ,b -120
	saa 112
	sax 4
	ldt ,b -121
	sbyt
	saa 113
	sax 2
	ldt ,b -119
	sbyt
	saa 3
	sta ,b -118
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 5
	copy sa dd
	saa 2
	ldt ,b -122
	ldx ,b -126
	stf ,x 6
	lda ,b -118
	sta ,x 9
	jpl i Lp10
	jpl i Lp11
	sta ,b -117
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -117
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
	saa 1
	swap cld sa dd
	ldt ,b -120
	ldx ,b -126
	stf ,x 6
	saa 1
	sta ,x 9
	jpl i Lp10
	jpl i Lp11
	sta ,b -117
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -117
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
	ldt Lp14
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 6
	swap cld sa dd
	ldt ,b -121
	ldx ,b -126
	stf ,x 6
	saa 4
	sta ,x 9
	jpl i Lp17
	jpl i Lp18
	sta ,b -117
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -117
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp19
	jpl i Lp18
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	jmp Lk4
Lp8:	.word _5INIT
Lp9:	.word Lt0
Lp10:	.word Lr0
Lp11:	.word _5ERET
Lp12:	.word _5UTI4
Lp13:	.word Lt1
Lp14:	.word Lt2
Lp15:	.word Lr1
Lk4:
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 2
	swap cld sa dd
	ldt ,b -119
	ldx ,b -126
	stf ,x 6
	saa 2
	sta ,x 9
	jpl i Lp15
	jpl i Lp11
	sta ,b -117
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -117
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
	ldt Lp20
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 6
	swap cld sa dd
	ldt ,b -121
	ldx ,b -126
	stf ,x 6
	jpl i Lp21
	jpl i Lp11
	sta ,b -117
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -117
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
	ldt Lp22
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 5
	copy sa dd
	saa 2
	ldt ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp23
	jpl i Lp11
	sta ,b -117
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -117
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
	ldt Lp24
	stf ,x 7
	ldd Lp25
	std ,x 10
	jpl i Lp12
	jpl i Lp11
	jpl i Lp26
Lp16:	.word Lt3
Lp17:	.word Lr1
Lp18:	.word _5ERET
Lp19:	.word _5UTI4
Lp20:	.word Lt4
Lp21:	.word Lr2
Lp22:	.word Lt5
Lp23:	.word Lr3
Lp24:	.word Lt6
Lp25:	.word 0
	.word 5
Lp26:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
Lt5:
	.word 0x4937
Lt6:
	.word 0x4937
