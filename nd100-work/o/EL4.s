# module EL4: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# SB
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.word 0x696a
Lv2:			# IA
	.space 20
Lv3:			# IB
	.space 10
Lv4:			# I
	.space 1
Lv5:			# J
	.space 1
Lv6:			# K
	.space 1
Lv7:			# X
	.space 1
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
	saa -1
	ldx i Lp1
	sta ,x i Lp2
	copy ad1 sx da
	sta i Lp1
	sat 19
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	stz i Lp1
Ll6:
	lda i Lp1
	mpy Lp3
	ldx i Lp1
	sta ,x i Lp4
	copy ad1 sx da
	sta i Lp1
	sat 9
	skp dx eql st
	jmp Ll6
Ll7:
Ll4:
Ll5:
	saa 2
	sta i Lp1
	saa 3
	sta i Lp5
	saa 4
	sta i Lp6
	saa 9
	sta i Lp7
	lda i Lp1
	add i Lp5
	copy sa dx
	stz ,x i Lp2
	lda i Lp1
	add i Lp6
	sta ,b -122
	saa 7
	ldx ,b -122
	sta ,x i Lp2
	lda i Lp5
	add i Lp6
	sta ,b -122
	lda i Lp7
	ldx ,b -122
	sta ,x i Lp2
	saa 2
	add i Lp1
	sta ,b -122
	lda Lp8
	ldx ,b -122
	sta ,x i Lp2
	lda i Lp1
	add i Lp5
	copy sa dx
	lda ,x i Lp4
	ldx i Lp1
	sta ,x i Lp2
	copy sx da
	add i Lp5
	ldx i Lp6
	aax -1
	stx ,b -122
	copy sa dx
	lda ,x i Lp4
	ldx ,b -122
	sta ,x i Lp2
	lda i Lp1
	add i Lp5
	sta ,b -122
	lda i Lp1
	mpy Lp9
	sta ,b -121
	ldx ,b -122
	lda ,x i Lp4
	ldx ,b -121
	sta ,x i Lp2
	ldx i Lp1
	lda ,x i Lp4
	aaa 1
	aax 9
	sta ,x i Lp2
	ldx i Lp1
	aax 10
	stx ,b -122
	ldx i Lp1
	ldt Lp10
	lbyt
	ldx ,b -122
	sta ,x i Lp2
	ldx i Lp1
	aax -1
	stx ,b -122
	ldx i Lp1
	aax 11
	stx ,b -121
	ldx ,b -122
	lda ,x i Lp4
	ldx ,b -121
	sta ,x i Lp2
	lda i Lp5
	add i Lp6
	aaa -1
	ldx i Lp6
	aax 10
	stx ,b -122
	copy sa dx
	lda ,x i Lp4
	ldx ,b -122
	sta ,x i Lp2
	lda i Lp5
	add i Lp6
	aaa 8
	sta ,b -122
	ldx i Lp5
	lda ,x i Lp4
	ldx ,b -122
	sta ,x i Lp2
	lda i Lp7
	aaa 70
	sta ,b -122
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv4
Lp2:	.word Lv2
Lp3:	.word 3
Lp4:	.word Lv3
Lp5:	.word Lv5
Lp6:	.word Lv6
Lp7:	.word Lv7
Lp8:	.word 300
Lp9:	.word 5
Lp10:	.word Lv1
Lk0:
	lda i Lp5
	add i Lp6
	aaa 9
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	sta ,x i Lp2
	saa 1
	add i Lp1
	sta ,b -122
	ldx i Lp7
	lda ,x i Lp4
	ldx ,b -122
	sta ,x i Lp2
	stz i Lp1
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	ldx i Lp1
	lda ,x i Lp2
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	ldx i Lp1
	copy ad1 sx da
	sta i Lp1
	sat 19
	skp dx eql st
	jmp Ll10
Ll11:
Ll8:
Ll9:
	jpl i Lp14
Lp11:	.word Lt0
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp14:	.word _5QUIT
Lt0:
	.word 0x4934
