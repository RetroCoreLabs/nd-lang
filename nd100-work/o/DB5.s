# module DB5: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# P
	.space 1
Lv2:			# Q
	.space 1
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
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2
	stf ,x 7
	lda i Lp1
	sta ,x 10
	jpl i Lp3
	jpl i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda i Lp6
	sta ,x 10
	jpl i Lp3
	jpl i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	saa 1
	sta ,x 10
	jpl i Lp3
	jpl i Lp4
	jpl i Lp8
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lt0
Lp3:	.word _5UTBO
Lp4:	.word _5ERET
Lp5:	.word Lt1
Lp6:	.word Lv2
Lp7:	.word Lt2
Lp8:	.word _5QUIT
Lt0:
	.word 0x4235
Lt1:
	.word 0x4235
Lt2:
	.word 0x4235
