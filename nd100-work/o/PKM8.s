# module PKM8: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# PA
	.space 2
Lv3:			# PB
	.space 2
Lr0:			# TST
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 5
	lda ,b -119
	.word 0156774
	ldx ,b -122
	radd sa dx
	.word 0156364
	ldt Lp1
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	jaz Ll1
	saa 1
	jpl i Lp3
Ll1:
Ll0:
	saa 0
	jpl i Lp3
Lp0:	.word _5ENTR
Lp1:	.word 55552
Lp3:	.word _5LEAV
Lr1:			# STT
Ll3:
	copy ad1 sl dx
	jpl i Lp4
	.word 4
	saa 1
	blda 0 da
	lda ,b -119
	.word 0156774
	ldx ,b -122
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp5
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	ldx ,b -119
	aax 1
	copy sx da
	.word 0156774
	ldx ,b -122
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp6
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 1
	blda 0 da
	saa 2
	.word 0156774
	ldx ,b -122
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp7
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	jpl i Lp8
Lp4:	.word _5ENTR
Lp5:	.word 64765
Lp6:	.word 63613
Lp7:	.word 64765
Lp8:	.word _5LEAV
Lr2:			# BND
Ll4:
	copy ad1 sl dx
	jpl i Lp9
	.word 4
	lda ,b -121
	mpy Lp10
	add ,b -120
	jpl i Lp11
Lp9:	.word _5ENTR
Lp10:	.word 100
Lp11:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp12
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	blda 0 da
	saa 20
	.word 0156774
	ldx Lp13
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp14
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 31
	swap cld sa dd
	ldt Lp13
	ldx ,b -126
	stf ,x 6
	saa 20
	sta ,x 9
	jpl i Lp15
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	saa 16
	copy sa dd
	saa 1
	ldt Lp20
	ldx ,b -126
	stf ,x 6
	saa 7
	sta ,x 9
	jpl i Lp21
	jpl i Lp26
	saa 16
	copy sa dd
	saa 1
	ldt Lp20
	ldx ,b -126
	stf ,x 6
	saa 7
	sta ,x 9
	jpl i Lp15
	jpl i Lp26
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp26
	saa 16
	copy sa dd
	saa 1
	ldt Lp20
	ldx ,b -126
	stf ,x 6
	saa 8
	sta ,x 9
	jpl i Lp15
	jpl i Lp26
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp26
	saa 16
	copy sa dd
	saa 1
	ldt Lp20
	ldx ,b -126
	stf ,x 6
	saa 2
	sta ,x 9
	jpl i Lp15
	jpl i Lp26
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp26
	saa 16
	copy sa dd
	saa 1
	ldt Lp20
	jmp Lk3
Lp12:	.word _5INIT
Lp13:	.word Lv2
Lp14:	.word 64765
Lp15:	.word Lr0
Lp16:	.word _5ERET
Lp17:	.word Lv1
Lp18:	.word Lt0
Lp19:	.word _5UTI4
Lp20:	.word Lv3
Lp21:	.word Lr1
Lp22:	.word Lt1
Lp23:	.word Lt2
Lp24:	.word Lt3
Lk3:
	ldx ,b -126
	stf ,x 6
	jpl i Lp25
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	saa 31
	swap cld sa dd
	ldt Lp13
	ldx ,b -126
	stf ,x 6
	jpl i Lp25
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	jpl i Lp30
Lp25:	.word Lr2
Lp26:	.word _5ERET
Lp27:	.word Lt4
Lp28:	.word _5UTI4
Lp29:	.word Lt5
Lp30:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
Lt2:
	.word 0x4934
Lt3:
	.word 0x4934
Lt4:
	.word 0x4936
Lt5:
	.word 0x4936
