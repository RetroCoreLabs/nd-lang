# module EL2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# I
	.space 1
Lv2:			# K
	.space 1
Lv3:			# N
	.space 1
Lv4:			# IA
	.space 10
Lv5:			# IB
	.space 10
Lv6:			# SA
	.space 5
Lv7:			# SB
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
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp1
Ll2:
	ldx i Lp1
	aax 2
	stx ,b -122
	ldx i Lp1
	ldt Lp2
	lbyt
	ldx ,b -122
	ldt Lp3
	sbyt
	ldx i Lp1
	copy ad1 sx da
	sta i Lp1
	sat 3
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	stz i Lp1
Ll6:
	saa 2
	add i Lp1
	sta ,b -122
	ldx i Lp1
	ldt Lp2
	lbyt
	ldx ,b -122
	ldt Lp3
	sbyt
	ldx i Lp1
	copy ad1 sx da
	sta i Lp1
	sat 3
	skp dx eql st
	jmp Ll6
Ll7:
Ll4:
Ll5:
	saa 2
	sta i Lp4
	saa 5
	sax 2
	sta ,x i Lp5
	ldx i Lp4
	aax 1
	stx ,b -122
	ldx i Lp4
	lda ,x i Lp5
	ldx ,b -122
	sta ,x i Lp6
	saa 3
	sta i Lp7
	copy sa dx
	aax -1
	stx ,b -122
	ldx i Lp4
	aax 2
	stx ,b -121
	ldx ,b -122
	lda ,x i Lp5
	ldx ,b -121
	sta ,x i Lp6
	ldx i Lp4
	aax 5
	stx ,b -122
	ldx i Lp7
	ldt Lp2
	lbyt
	ldx ,b -122
	ldt Lp3
	sbyt
	sax 3
	lda ,x i Lp6
	sax 4
	add ,x i Lp6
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
	jpl i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp3
	stf ,x 10
	jpl i Lp12
	jpl i Lp10
	jpl i Lp13
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv7
Lp3:	.word Lv6
Lp4:	.word Lv3
Lp5:	.word Lv4
Lp6:	.word Lv5
Lp7:	.word Lv2
Lp8:	.word Lt0
Lp9:	.word _5UTI4
Lp10:	.word _5ERET
Lp11:	.word Lt1
Lp12:	.word _5UTBY
Lp13:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4100
