# module EM2: ND-100 code for nd100-as, written by plancc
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
	.word 0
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
	ldt Lp4
	rdiv st
	ldx i Lp3
	ldt Lp5
	sbyt
	lda i Lp2
	.word 0154760
	ldt Lp6
	rdiv st
	copy sd da
	aax 1
	ldt Lp5
	sbyt
	sax 2
	ldt Lp5
	lbyt
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp17
	sax 3
	ldt Lp5
	lbyt
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp17
	saa 65
	ldx i Lp3
	ldt Lp5
	sbyt
	aax 1
	ldt Lp5
	saa 0
	sbyt
	ldx i Lp3
	aax 2
	saa 67
	ldt Lp5
	sbyt
	ldx i Lp3
	aax 3
	lda i Lp7
	ldt Lp5
	sbyt
	lda i Lp7
	aaa 1
	ldx i Lp3
	ldt Lp5
	sbyt
	aax 1
	stz ,x i Lp12
	saa 7
	ldx i Lp3
	sta ,x i Lp12
	aax 1
	lda i Lp7
	sta ,x i Lp12
	aaa 1
	ldx i Lp3
	aax 2
	sta ,x i Lp12
	ldx i Lp3
	aax 3
	lda Lp13
	sta ,x i Lp12
	lda i Lp2
	ldx i Lp3
	sta ,x i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	sax 4
	lda ,x i Lp12
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp9
	jpl i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp5
	stf ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 300
Lp2:	.word Lv1
Lp3:	.word Lv2
Lp4:	.word 256
Lp5:	.word Lv4
Lp6:	.word 256
Lp7:	.word Lv3
Lp8:	.word Lt0
Lp9:	.word _5UTI4
Lp10:	.word _5ERET
Lp11:	.word Lt1
Lp12:	.word Lv5
Lp13:	.word 300
Lp14:	.word Lt2
Lp15:	.word Lt3
Lk0:
	jpl i Lp16
	jpl i Lp10
	jpl i Lp18
Lp16:	.word _5UTBY
Lp17:	.word _5ERET
Lp18:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
Lt3:
	.word 0x4100
