# module EM1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# TL
	.space 1
Lv2:			# AT
	.space 1
Lv3:			# K
	.space 1
Lv4:			# BUF
	.space 5
Lv5:			# IA
	.space 10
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
	lda Lp1
	sta i Lp2
	saa 2
	sta i Lp3
	lda i Lp2
	.word 0154760
	sat 7
	rdiv st
	copy sd da
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp4
	.word 0154760
	ldt i Lp3
	rdiv st
	copy sd da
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
	jpl i Lp6
	jpl i Lp7
	saa -7
	sta i Lp4
	.word 0154760
	sat 3
	rdiv st
	copy sd da
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp2
	.word 0154760
	ldt Lp10
	rdiv st
	copy sd da
	aaa 1
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp3
	aaa 3
	sta ,b -122
	lda i Lp2
	.word 0154760
	ldt ,b -122
	rdiv st
	copy sd da
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	jpl i Lp13
Lp0:	.word _5INIT
Lp1:	.word 300
Lp2:	.word Lv1
Lp3:	.word Lv2
Lp4:	.word Lv3
Lp5:	.word Lt0
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word Lt1
Lp9:	.word Lt2
Lp10:	.word 256
Lp11:	.word Lt3
Lp12:	.word Lt4
Lp13:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
Lt3:
	.word 0x4936
Lt4:
	.word 0x4936
