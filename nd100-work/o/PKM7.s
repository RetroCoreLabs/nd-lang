# module PKM7: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# I
	.space 1
Lv2:			# N
	.space 1
Lv3:			# F
	.space 1
Lv4:			# PA
	.space 2
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	blda 0 da
	saa 3
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp2
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 1
	blda 0 da
	saa 9
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp3
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 9
	sta i Lp4
	saa 3
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	ldt Lp5
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp6
	sta ,x 10
	jpl i Lp8
	jpl i Lp9
	lda i Lp4
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	ldt Lp10
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp6
	sta ,x 10
	jpl i Lp8
	jpl i Lp9
	ldx i Lp4
	aax 2
	copy sx da
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	ldt Lp12
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp6
	sta ,x 10
	jpl i Lp8
	jpl i Lp19
	stz i Lp14
	saa 3
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	ldt Lp15
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	jaz Ll1
	saa 1
	sta i Lp14
Ll1:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv4
Lp2:	.word 64765
Lp3:	.word 64765
Lp4:	.word Lv1
Lp5:	.word 55552
Lp6:	.word Lv3
Lp7:	.word Lt0
Lp8:	.word _5UTBO
Lp9:	.word _5ERET
Lp10:	.word 55552
Lp11:	.word Lt1
Lp12:	.word 55552
Lp13:	.word Lt2
Lp14:	.word Lv2
Lp15:	.word 55552
Lp17:	.word Lt3
Lk0:
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp9
	lda i Lp4
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	ldt Lp20
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	jaz Ll3
	saa 2
	sta i Lp14
Ll3:
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp9
	saa 4
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	ldt Lp23
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	jaf Ll5
	saa 3
	sta i Lp14
Ll5:
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp9
	lda i Lp4
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	ldt Lp26
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	bset bcm 0 da
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp6
	sta ,x 10
	jpl i Lp8
	jpl i Lp9
	jpl i Lp29
Lp18:	.word _5UTI4
Lp19:	.word _5ERET
Lp20:	.word 55552
Lp22:	.word Lt4
Lp23:	.word 55552
Lp25:	.word Lt5
Lp26:	.word 55552
Lp27:	.word Lt6
Lp29:	.word _5QUIT
Lt0:
	.word 0x4235
Lt1:
	.word 0x4235
Lt2:
	.word 0x4235
Lt3:
	.word 0x4934
Lt4:
	.word 0x4934
Lt5:
	.word 0x4934
Lt6:
	.word 0x4235
