# module PKO2: ND-100 code for nd100-as, written by plancc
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
	.space 16
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 5
	sta i Lp1
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	ldt Lp3
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	sta i Lp4
	saa 1
	blda 0 da
	saa 100
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp5
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 1
	blda 0 da
	lda Lp6
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp7
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	lda Lp8
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	ldt Lp9
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	sta i Lp4
	lda i Lp1
	sha 1
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	ldt Lp10
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	sta i Lp4
	ldx i Lp1
	aax 1
	blda 0 da
	copy sx da
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp11
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	lda i Lp1
	sha 1
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp12
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	lda i Lp1
	sha 1
	sta ,b -122
	lda i Lp4
	blda 0 da
	lda ,b -122
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp13
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 1
	sta i Lp4
	saa 1
	blda 0 da
	saa 3
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp14
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv4
Lp3:	.word 55552
Lp4:	.word Lv3
Lp5:	.word 64765
Lp6:	.word 200
Lp7:	.word 64765
Lp8:	.word 200
Lp9:	.word 55552
Lp10:	.word 55552
Lp11:	.word 64765
Lp12:	.word 63613
Lp13:	.word 64765
Lp14:	.word 64765
Lk0:
	lda i Lp1
	sat 3
	skp dt lst sa
	jmp Ll0
	saa 1
	jmp Ll1
Ll0:
	saa 0
Ll1:
	blda 0 da
	sta ,b -122
	lda i Lp1
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp17
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 3
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	ldt Lp18
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp4
	sta ,x 10
	jpl i Lp20
	jpl i Lp21
	saa 5
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	ldt Lp22
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp4
	sta ,x 10
	jpl i Lp20
	jpl i Lp21
	saa 6
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	ldt Lp24
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp4
	sta ,x 10
	jpl i Lp20
	jpl i Lp21
	saa 10
	.word 0156774
	ldx Lp2
	radd sa dx
	.word 0156364
	ldt Lp26
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp4
	sta ,x 10
	jpl i Lp20
	jpl i Lp21
	jpl i Lp28
Lp17:	.word 64765
Lp18:	.word 55552
Lp19:	.word Lt0
Lp20:	.word _5UTBO
Lp21:	.word _5ERET
Lp22:	.word 55552
Lp23:	.word Lt1
Lp24:	.word 55552
Lp25:	.word Lt2
Lp26:	.word 55552
Lp27:	.word Lt3
Lp28:	.word _5QUIT
Lt0:
	.word 0x4232
Lt1:
	.word 0x4232
Lt2:
	.word 0x4232
Lt3:
	.word 0x4232
