# module PKO3: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# F
	.space 1
Lv3:			# VA
	.space 1
Lv4:			# VB
	.space 1
Lv5:			# PA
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
	ldx Lp1
	ldt ,x 0
	.word 0174376
	stt ,x 0
	blda 0 da
	ldt ,x 0
	.word 0176276
	stt ,x 0
	saa 1
	ldx Lp2
	ldt ,x 0
	.word 0174376
	stt ,x 0
	sta i Lp3
	saa 1
	ldx Lp1
	ldt ,x 0
	.word 0174376
	stt ,x 0
	saa 1
	sta i Lp4
	saa 1
	ldx Lp2
	ldt ,x 0
	.word 0174276
	stt ,x 0
	ldx Lp1
	ldt ,x 0
	.word 0174176
	stt ,x 0
	blda 0 da
	ldt ,x 0
	.word 0176276
	stt ,x 0
	saa 1
	blda 0 da
	saa 3
	.word 0156774
	ldx Lp5
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp6
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	saa 1
	ldx Lp1
	ldt ,x 0
	.word 0174376
	stt ,x 0
	saa 1
	sad shr 3
	lda ,x 0
	sha rot 1
	sad 3
	sha rot 12
	sta ,x 0
	saa 1
	ldt ,x 0
	.word 0174276
	stt ,x 0
	lda ,x 0
	.word 0175375
	jmp Ll1
	saa 1
	ldx Lp2
	ldt ,x 0
	.word 0174376
	stt ,x 0
Ll1:
Ll0:
	saa 1
	ldx Lp2
	ldt ,x 0
	.word 0174276
	stt ,x 0
	ldx Lp1
	lda ,x 0
	sha 1
	sha zin shr 13
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldx Lp2
	lda ,x 0
	.word 0175275
	jmp Ll3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	ldd Lp13
	std ,x 10
	jpl i Lp9
	jpl i Lp10
Ll3:
Ll2:
	jpl i Lp14
Lp0:	.word _5INIT
Lp1:	.word Lv3
Lp2:	.word Lv4
Lp3:	.word Lv2
Lp4:	.word Lv1
Lp5:	.word Lv5
Lp6:	.word 64765
Lp8:	.word Lt0
Lp9:	.word _5UTI4
Lp10:	.word _5ERET
Lp12:	.word Lt1
Lp13:	.word 0
	.word 7
Lp14:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
