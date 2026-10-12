# module BE04: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lr0:			# FAIL
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	lda ,b -122
	jaf Ll1
	jpl i Lp2
Ll1:
Ll0:
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word _5LEAV
Lp3:	.word _5ERET
Lr1:			# MID
Ll3:
	copy ad1 sl dx
	jpl i Lp4
	.word 1
	saa 1
	sta i Lp5
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp6
	jpl i Lp7
	saa 2
	sta i Lp5
	jpl i Lp8
Lp4:	.word _5ENTR
Lp5:	.word Lv1
Lp6:	.word Lr0
Lp7:	.word _5ERET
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
	ldx ,b -126
	stz ,x 6
	jpl i Lp10
	jpl i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp13
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp11
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp10
	jpl i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp13
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp11
	jpl i Lp16
Lp9:	.word _5INIT
Lp10:	.word Lr1
Lp11:	.word _5ERET
Lp12:	.word Lt0
Lp13:	.word Lv1
Lp14:	.word _5UTI4
Lp15:	.word Lt1
Lp16:	.word _5QUIT
Lt0:
	.word 0x4938
Lt1:
	.word 0x4938
