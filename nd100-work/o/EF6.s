# module EF6: ND-100 code for nd100-as, written by plancc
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
	.word 7
	stz i Lp3
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	jpl i Lp4
	jpl i Lp5
	sta ,b -116
	copy sa dt
	ldx ,b -119
	ldt ,b -122
	lbyt
	ldt ,b -116
	skp da ueq st
	jmp Ll2
	saa 1
	sta i Lp3
Ll2:
Ll1:
	lda i Lp3
	jpl i Lp7
Lp2:	.word _5ENTR
Lp3:	.word Lv2
Lp4:	.word Lr0
Lp5:	.word _5ERET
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
	saa 7
	swap cld sa dd
	ldt Lp9
	ldx ,b -126
	stf ,x 6
	saa 2
	sta ,x 9
	saa 3
	sta ,x 10
	jpl i Lp10
	jpl i Lp11
	sta i Lp12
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
	jpl i Lp14
	jpl i Lp11
	jpl i Lp15
Lp8:	.word _5INIT
Lp9:	.word Lv3
Lp10:	.word Lr1
Lp11:	.word _5ERET
Lp12:	.word Lv1
Lp13:	.word Lt0
Lp14:	.word _5UTI4
Lp15:	.word _5QUIT
Lt0:
	.word 0x4937
