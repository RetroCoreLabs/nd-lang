# module EG6: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# R
	.space 1
Lv3:			# BS
	.space 4
Lv4:			# P
	.space 8
Lr0:			# WNT
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	aaa 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# T
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 3
	stz i Lp3
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	jpl i Lp4
	jpl i Lp5
	ldx ,b -122
	aax 1
	.word 0154760
	ldt ,x i Lp6
	rdiv st
	sta i Lp3
	jpl i Lp7
Lp2:	.word _5ENTR
Lp3:	.word Lv2
Lp4:	.word Lr0
Lp5:	.word _5ERET
Lp6:	.word Lv4
Lp7:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp8
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	sax 2
	ldt Lp9
	sbyt
	saa 4
	sax 2
	sta ,x i Lp10
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	jpl i Lp11
	jpl i Lp12
	sta i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp13
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	jpl i Lp11
	jpl i Lp12
	sta i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp13
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	jpl i Lp17
Lp8:	.word _5INIT
Lp9:	.word Lv3
Lp10:	.word Lv4
Lp11:	.word Lr1
Lp12:	.word _5ERET
Lp13:	.word Lv1
Lp14:	.word Lt0
Lp15:	.word _5UTI4
Lp16:	.word Lt1
Lp17:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
