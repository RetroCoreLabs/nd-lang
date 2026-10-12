# module HN8: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# G
	.space 1
Lv3:			# HS
	.word 0x4849
	.word 0x5354
	.word 0x2d00
Lv4:			# HN
	.space 8
Lr0:			# OPN
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 5
	lda ,b -120
	ldt ,b -119
	skp dt lst sa
	jmp Ll1
	lda ,b -120
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -120
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word _5ERET
Lp3:	.word _5LEAV
Lr1:			# HIST
Ll13:
	copy ad1 sl dx
	jpl i Lp4
	.word 10
	saa 1
	sta ,b -119
Ll5:
	ldx ,b -119
	aax -1
	lda i Lp5
	add ,b -119
	aaa -1
	sta ,b -117
	ldt Lp6
	lbyt
	ldx ,b -117
	ldt Lp7
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	sat 5
	skp dx eql st
	jmp Ll5
Ll6:
Ll3:
Ll4:
	saa 48
	add ,b -122
	ldx i Lp5
	aax 5
	ldt Lp7
	sbyt
	stz ,b -120
	jmp Ll7
Ll8:
	copy sl dx
	stx ,b -117
	sta ,b -123
	saa 1
	sta ,b -118
	jmp i ,b -117
Ll7:
	stz ,b -118
	lda i Lp5
	aaa 5
	swap cld sa dd
	ldt Lp7
	stf ,b -116
	ldf ,b -116
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	jpl i Lp9
	jpl Ll8
	sta ,b -120
	lda ,b -118
	jaz Ll10
	jmp Ll11
Ll12:
	copy sl dx
	stx ,b -113
	sta ,b -123
	saa 1
	sta ,b -118
	jmp i ,b -113
Ll11:
	stz ,b -118
	lda i Lp5
	aaa 5
	swap cld sa dd
	ldt Lp7
	stf ,b -116
	ldf ,b -116
	ldx ,b -126
	stf ,x 6
	saa 20
	sta ,x 9
	jpl i Lp9
	jpl Ll12
	sta ,b -120
Ll10:
Ll9:
	lda ,b -120
	jpl i Lp12
Lp4:	.word _5ENTR
Lp5:	.word Lv1
Lp6:	.word Lv3
Lp7:	.word Lv4
Lp9:	.word Lr0
Lp12:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp13
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 2
	sta i Lp14
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp15
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp15
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	jpl i Lp21
Lp13:	.word _5INIT
Lp14:	.word Lv1
Lp15:	.word Lr1
Lp16:	.word _5ERET
Lp17:	.word Lv2
Lp18:	.word Lt0
Lp19:	.word _5UTI4
Lp20:	.word Lt1
Lp21:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
