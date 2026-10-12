# module FI4: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# I
	.space 1
Lv3:			# ONE
	.space 1
Lv4:			# BUF
	.word 0x4142
	.word 0x4344
	.word 0x4546
	.word 0x4748
	.word 0x494a
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 3
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 2
	sta i Lp1
	copy sa dx
	ldt Lp2
	lbyt
	sta ,b -122
	stz ,b -121
Ll0:
	ldx ,b -121
	sat 0
	skp dt gre sx
	jmp Ll1
	lda ,b -122
	ldt Lp4
	sbyt
	copy ad1 sx da
	sta ,b -121
	jmp Ll0
Ll1:
	lda i Lp1
	aaa 1
	sta ,b -121
	lda i Lp5
	aaa -2
	sta ,b -120
	lda ,b -121
	sub ,b -120
	sta i Lp5
	stz ,b -121
Ll2:
	ldx ,b -121
	sat 0
	skp dt gre sx
	jmp Ll3
	saa 72
	ldt Lp4
	sbyt
	copy ad1 sx da
	sta ,b -121
	jmp Ll2
Ll3:
	lda i Lp1
	aaa 3
	sta ,b -121
	lda i Lp5
	aaa -4
	sta ,b -120
	lda ,b -121
	sub ,b -120
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp4
	stf ,x 10
	jpl i Lp8
	jpl i Lp9
	jpl i Lp10
Lp0:	.word _5INIT
Lp1:	.word Lv2
Lp2:	.word Lv4
Lp4:	.word Lv3
Lp5:	.word Lv1
Lp7:	.word Lt0
Lp8:	.word _5UTBY
Lp9:	.word _5ERET
Lp10:	.word _5QUIT
Lt0:
	.word 0x4131
