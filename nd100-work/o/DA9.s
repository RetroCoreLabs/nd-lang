# module DA9: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# I
	.space 1
Lv2:			# J
	.space 1
Lv3:			# X
	.space 1
Lv4:			# IA
	.word 0x000a
	.word 0x0014
	.word 0x001e
	.word 0x0028
	.word 0x0032
Lv5:			# IZ
	.space 5
Lv6:			# S
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.word 0x696a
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
	saa 2
	sta i Lp1
	saa 3
	sta i Lp2
	copy sa dx
	lda ,x i Lp3
	ldx i Lp1
	sta ,x i Lp4
	lda ,x i Lp4
	aaa 1
	sta ,x i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	sax 2
	lda ,x i Lp4
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	saa 66
	ldx i Lp1
	ldt Lp8
	sbyt
	aax 1
	ldt Lp8
	lbyt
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
	jpl i Lp6
	jpl i Lp7
	ldx i Lp1
	ldt Lp8
	lbyt
	aaa 1
	ldt Lp8
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp8
	stf ,x 10
	jpl i Lp12
	jpl i Lp7
	jpl i Lp13
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv2
Lp3:	.word Lv4-1
Lp4:	.word Lv5
Lp5:	.word Lt0
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word Lv6
Lp9:	.word Lv3
Lp10:	.word Lt1
Lp11:	.word Lt2
Lp12:	.word _5UTBY
Lp13:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4131
	.word 0x3000
