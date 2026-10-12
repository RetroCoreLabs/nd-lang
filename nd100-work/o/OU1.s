# module OU1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# U
	.space 1
Lv2:			# B
	.space 1
Lv3:			# W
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
	lda Lp1
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp3
	stf ,x 7
	lda i Lp2
	swap cld sa dd
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	lda Lp6
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp7
	swap cld sa dd
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	saa -5
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp2
	swap cld sa dd
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	jpl i Lp12
Lp0:	.word _5INIT
Lp1:	.word 60000
Lp2:	.word Lv1
Lp3:	.word Lt0
Lp4:	.word _5UTI4
Lp5:	.word _5ERET
Lp6:	.word 200
Lp7:	.word Lv2
Lp8:	.word Lt1
Lp9:	.word Lv3
Lp10:	.word Lt2
Lp11:	.word Lt3
Lp12:	.word _5QUIT
Lt0:
	.word 0x4938
Lt1:
	.word 0x4938
Lt2:
	.word 0x4938
Lt3:
	.word 0x4938
