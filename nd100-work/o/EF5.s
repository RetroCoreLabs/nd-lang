# module EF5: ND-100 code for nd100-as, written by plancc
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
Ll3:
	copy ad1 sl dx
	jpl i Lp2
	.word 9
	copy sb da
	aaa -117
	sta ,b -118
	stz i Lp3
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	jpl i Lp4
	jpl i Lp5
	sta ,b -119
	ldx ,b -122
	ldt Lp6
	lbyt
	sax 1
	ldt ,b -118
	sbyt
	ldx ,b -122
	ldt ,b -118
	lbyt
	ldt ,b -119
	skp da ueq st
	jmp Ll2
	saa 1
	sta i Lp3
Ll2:
Ll1:
	lda i Lp3
	jpl i Lp8
Lp2:	.word _5ENTR
Lp3:	.word Lv2
Lp4:	.word Lr0
Lp5:	.word _5ERET
Lp6:	.word Lv3
Lp8:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp9
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	sax 2
	ldt Lp10
	sbyt
	saa 4
	sax 2
	sta ,x i Lp11
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	jpl i Lp12
	jpl i Lp13
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp13
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	jpl i Lp12
	jpl i Lp13
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp13
	jpl i Lp18
Lp9:	.word _5INIT
Lp10:	.word Lv3
Lp11:	.word Lv4
Lp12:	.word Lr1
Lp13:	.word _5ERET
Lp14:	.word Lv1
Lp15:	.word Lt0
Lp16:	.word _5UTI4
Lp17:	.word Lt1
Lp18:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
