# module EL3: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# SA
	.space 15
Lv2:			# SB
	.space 15
Lv3:			# DIGITS
	.word 0x3031
	.word 0x3233
	.word 0x3435
	.word 0x3637
	.word 0x3839
Lv4:			# IA
	.space 10
Lv5:			# I
	.space 1
Lv6:			# J
	.space 1
Lv7:			# K
	.space 1
Lv8:			# X
	.space 1
Lv9:			# V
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
	saa 46
	ldx i Lp1
	ldt Lp2
	sbyt
	copy sx da
	aaa 65
	ldx i Lp1
	ldt Lp3
	sbyt
	copy ad1 sx da
	sta i Lp1
	sat 29
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	stz i Lp1
Ll6:
	lda i Lp1
	mpy Lp4
	ldx i Lp1
	sta ,x i Lp5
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
	sta i Lp6
	saa 4
	sta i Lp7
	saa 9
	sta i Lp8
	saa 47
	sta i Lp9
	lda i Lp1
	add i Lp6
	sta ,b -122
	saa 65
	ldx ,b -122
	ldt Lp2
	sbyt
	lda i Lp1
	add i Lp7
	copy sa dx
	ldt Lp2
	saa 0
	sbyt
	lda i Lp8
	aaa 60
	sta ,b -122
	lda i Lp1
	sha 1
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	ldt Lp2
	sbyt
	saa 2
	add i Lp1
	sta ,b -122
	saa 1
	ldx ,b -122
	ldt Lp2
	sbyt
	lda i Lp1
	add i Lp6
	copy sa dx
	ldt Lp3
	lbyt
	ldx i Lp1
	ldt Lp2
	sbyt
	copy sx da
	add i Lp6
	ldx i Lp7
	aax -1
	stx ,b -122
	copy sa dx
	ldt Lp3
	lbyt
	ldx ,b -122
	ldt Lp2
	sbyt
	lda i Lp1
	add i Lp6
	sta ,b -122
	lda i Lp1
	mpy Lp10
	sta ,b -121
	ldx ,b -122
	ldt Lp3
	lbyt
	ldx ,b -121
	ldt Lp2
	sbyt
	ldx i Lp1
	ldt Lp3
	lbyt
	aaa 1
	aax 9
	ldt Lp2
	sbyt
	ldx i Lp1
	lda ,x i Lp5
	aaa 80
	aax 10
	ldt Lp2
	sbyt
	ldx i Lp1
	aax -1
	stx ,b -122
	ldx i Lp1
	aax 11
	stx ,b -121
	ldx ,b -122
	ldt Lp3
	lbyt
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv5
Lp2:	.word Lv1
Lp3:	.word Lv2
Lp4:	.word 3
Lp5:	.word Lv4
Lp6:	.word Lv6
Lp7:	.word Lv7
Lp8:	.word Lv8
Lp9:	.word Lv9
Lp10:	.word 5
Lk0:
	ldx ,b -121
	ldt Lp2
	sbyt
	lda i Lp6
	add i Lp7
	aaa -1
	ldx i Lp7
	aax 10
	stx ,b -122
	copy sa dx
	ldt Lp3
	lbyt
	ldx ,b -122
	ldt Lp2
	sbyt
	lda i Lp6
	add i Lp7
	aaa 8
	sta ,b -122
	ldx i Lp6
	ldt Lp3
	lbyt
	ldx ,b -122
	ldt Lp2
	sbyt
	lda i Lp8
	aaa 70
	sta ,b -122
	lda i Lp6
	add i Lp7
	aaa 9
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	ldt Lp2
	sbyt
	lda i Lp9
	.word 0154760
	sat 10
	rdiv st
	copy sd da
	ldx i Lp7
	aax 13
	stx ,b -122
	copy sa dx
	ldt Lp11
	lbyt
	ldx ,b -122
	ldt Lp2
	sbyt
	lda i Lp9
	.word 0154760
	sat 10
	rdiv st
	sta ,b -122
	lda i Lp1
	add i Lp6
	aaa 13
	sta ,b -121
	ldx ,b -122
	ldt Lp11
	lbyt
	ldx ,b -121
	ldt Lp2
	sbyt
	lda i Lp1
	add i Lp6
	aaa 14
	sta ,b -122
	lda i Lp8
	ldx ,b -122
	ldt Lp2
	sbyt
	saa 2
	add i Lp8
	sta ,b -122
	ldx i Lp8
	ldt Lp3
	lbyt
	ldx ,b -122
	ldt Lp2
	sbyt
	saa 121
	sax 4
	ldt Lp2
	sbyt
	saa 122
	sax 6
	ldt Lp2
	sbyt
	saa 120
	sax 19
	ldt Lp2
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	saa 29
	swap cld sa dd
	ldt Lp2
	stf ,x 10
	jpl i Lp13
	jpl i Lp14
	jpl i Lp15
Lp11:	.word Lv3
Lp12:	.word Lt0
Lp13:	.word _5UTBY
Lp14:	.word _5ERET
Lp15:	.word _5QUIT
Lt0:
	.word 0x4133
	.word 0x3000
