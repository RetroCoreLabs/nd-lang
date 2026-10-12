# module EE1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# LINEB
	.space 10
Lv2:			# J
	.space 1
Lv3:			# K
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 3
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 10
	sta i Lp1
	saa 14
	sta i Lp2
	saa 19
	swap cld sa dd
	ldt Lp3
	ldx ,b -126
	stf ,x 6
	saa 19
	swap cld sa dd
	ldt Lp4
	stf ,x 9
	ldd Lp5
	jpl i Lp6
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp2
	copy sa dd
	lda i Lp1
	ldt Lp4
	stf ,b -122
	ldf ,b -122
	stf ,x 10
	jpl i Lp9
	jpl i Lp7
	jpl i Lp10
Lp0:	.word _5INIT
Lp1:	.word Lv2
Lp2:	.word Lv3
Lp3:	.word Lt0
Lp4:	.word Lv1
Lp5:	.word 1
	.word 1
Lp6:	.word _5MOVE
Lp7:	.word _5ERET
Lp8:	.word Lt1
Lp9:	.word _5UTBY
Lp10:	.word _5QUIT
Lt0:
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.word 0x696a
	.word 0x6b6c
	.word 0x6d6e
	.word 0x6f70
	.word 0x7172
	.word 0x7374
Lt1:
	.word 0x4131
