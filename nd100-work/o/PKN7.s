# module PKN7: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# I
	.space 1
Lv2:			# F
	.space 1
Lv3:			# PS
	.word 0xb100
Lv4:			# PJ
	.word 0x1948
Lv5:			# PK
	.word 0x0002
	.word 0xe000
Lv6:			# PG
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
	stz i Lp1
Ll2:
	lda i Lp1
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
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda i Lp4
	sta ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx i Lp1
	copy ad1 sx da
	sta i Lp1
	sat 7
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	saa 3
	sta i Lp1
Ll6:
	lda i Lp1
	.word 0156774
	ldx Lp8
	radd sa dx
	.word 0156364
	ldt Lp9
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
	ldt Lp10
	stf ,x 7
	lda i Lp4
	sta ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx i Lp1
	copy ad1 sx da
	sta i Lp1
	sat 12
	skp dx eql st
	jmp Ll6
Ll7:
Ll4:
Ll5:
	saa 14
	sta i Lp1
Ll10:
	lda i Lp1
	.word 0156774
	ldx Lp11
	radd sa dx
	.word 0156364
	ldt Lp12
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
	ldt Lp13
	stf ,x 7
	lda i Lp4
	sta ,x 10
	jpl i Lp6
	jpl i Lp22
	ldx i Lp1
	copy ad1 sx da
	sta i Lp1
	sat 18
	skp dx eql st
	jmp Ll10
Ll11:
Ll8:
Ll9:
	saa 1
	blda 0 da
	saa 17
	.word 0156774
	ldx Lp14
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp15
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 1
	blda 0 da
	saa 32
	.word 0156774
	ldx Lp14
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp16
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 1
	blda 0 da
	saa 40
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv3
Lp3:	.word 55552
Lp4:	.word Lv2
Lp5:	.word Lt0
Lp6:	.word _5UTBO
Lp7:	.word _5ERET
Lp8:	.word Lv4
Lp9:	.word 55552
Lp10:	.word Lt1
Lp11:	.word Lv5
Lp12:	.word 55552
Lp13:	.word Lt2
Lp14:	.word Lv6-1
Lp15:	.word 64765
Lp16:	.word 64765
Lk0:
	.word 0156774
	ldx Lp14
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp17
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 17
	sta i Lp1
Ll14:
	lda i Lp1
	.word 0156774
	ldx Lp14
	radd sa dx
	.word 0156364
	ldt Lp18
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	jaz Ll17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp7
Ll17:
Ll16:
	ldx i Lp1
	copy ad1 sx da
	sta i Lp1
	sat 40
	skp dx eql st
	jmp Ll14
Ll15:
Ll12:
Ll13:
	jpl i Lp23
Lp17:	.word 64765
Lp18:	.word 55552
Lp20:	.word Lt3
Lp21:	.word _5UTI4
Lp22:	.word _5ERET
Lp23:	.word _5QUIT
Lt0:
	.word 0x4232
Lt1:
	.word 0x4232
Lt2:
	.word 0x4232
Lt3:
	.word 0x4933
