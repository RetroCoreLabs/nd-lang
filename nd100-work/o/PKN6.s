# module PKN6: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# F
	.space 1
Lv3:			# G
	.space 1
Lv4:			# VA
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
	sta i Lp1
	stz i Lp2
	saa 1
	ldx Lp3
	ldt ,x 0
	.word 0174376
	stt ,x 0
	blda 0 da
	ldt ,x 0
	.word 0176276
	stt ,x 0
	ldt ,x 0
	.word 0174176
	stt ,x 0
	ldt ,x 0
	.word 0174076
	stt ,x 0
	lda i Lp1
	blda 0 da
	ldt ,x 0
	.word 0176376
	stt ,x 0
	lda i Lp2
	blda 0 da
	ldt ,x 0
	.word 0176276
	stt ,x 0
	saa 1
	blda 0 da
	saa 3
	.word 0156774
	ldx Lp4
	radd sa dx
	.word 0156364
	shd 3
	ldt Lp5
	rsub sd dt
	lda ,x 0
	exr st
	sta ,x 0
	stz i Lp6
	ldx Lp3
	lda ,x 0
	.word 0175375
	jmp i Lp7
	lda i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv3
Lp2:	.word Lv2
Lp3:	.word Lv4
Lp4:	.word Lv5
Lp5:	.word 64765
Lp6:	.word Lv1
Lp7:	.word Ll1
Lk0:
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
Ll1:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldx Lp3
	lda ,x 0
	.word 0175075
	jmp i Lp11
	lda i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp6
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	jmp Lk1
Lp8:	.word Lt0
Lp9:	.word _5UTI4
Lp10:	.word _5ERET
Lp11:	.word Ll3
Lp12:	.word Lv1
Lk1:
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
Ll3:
Ll2:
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
	jpl i Lp9
	jpl i Lp10
	saa 3
	.word 0156774
	ldx Lp16
	radd sa dx
	.word 0156364
	ldt Lp17
	radd sd dt
	lda ,x 0
	exr st
	.word 0156561
	skp da ueq
	jmp i Lp18
	lda i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp12
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	jmp Lk2
Lp13:	.word Lt1
Lp16:	.word Lv5
Lp17:	.word 55552
Lp18:	.word Ll5
Lp19:	.word Lv1
Lk2:
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
	aaa 1
	sta i Lp19
Ll5:
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp22
	jpl i Lp23
Lp20:	.word Lt2
Lp21:	.word _5UTI4
Lp22:	.word _5ERET
Lp23:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
Lt2:
	.word 0x4934
