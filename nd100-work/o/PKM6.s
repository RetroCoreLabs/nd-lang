# module PKM6: ND-100 code for nd100-as, written by plancc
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
	.word 1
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
	saa 8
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
	saa 8
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp4
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 1
	blda 0 da
	saa 17
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp5
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 9
	sta i Lp6
	saa 1
	blda 0 da
	lda i Lp6
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp7
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	lda i Lp6
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp8
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 1
	sta i Lp9
	blda 0 da
	lda i Lp6
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp10
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	lda i Lp6
	sat 4
	skp dt lst sa
	jmp Ll6
	saa 1
	jmp Ll7
Ll6:
	saa 0
Ll7:
	ldx i Lp6
	aax 2
	blda 0 da
	sta ,b -122
	copy sx da
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp13
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	lda i Lp6
	sha 1
	sta ,b -122
	saa 1
	blda 0 da
	lda ,b -122
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv4
Lp2:	.word 64765
Lp3:	.word 64765
Lp4:	.word 63613
Lp5:	.word 64765
Lp6:	.word Lv1
Lp7:	.word 64765
Lp8:	.word 63613
Lp9:	.word Lv3
Lp10:	.word 64765
Lp13:	.word 64765
Lk0:
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp14
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	stz i Lp15
Ll2:
	lda i Lp15
	.word 0156774
	ldx Lp1
	radd sa dx
	.word 0156364
	ldt Lp16
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	jaz Ll5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp15
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp20
Ll5:
Ll4:
	ldx i Lp15
	copy ad1 sx da
	sta i Lp15
	sat 31
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	jpl i Lp21
Lp14:	.word 64765
Lp15:	.word Lv2
Lp16:	.word 55552
Lp18:	.word Lt0
Lp19:	.word _5UTI4
Lp20:	.word _5ERET
Lp21:	.word _5QUIT
Lt0:
	.word 0x4933
