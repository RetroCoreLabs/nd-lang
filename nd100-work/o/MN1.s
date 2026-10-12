# module MN1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
	.space 8
	.globl _LONGPRO
	.stabs "_LONGPRO",0x2a,0,0,0
_LONGPRO:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp2
	stf ,x 10
	jpl i Lp3
	jpl i Lp4
	jpl i Lp5
Lp0:	.word _5INIT
Lp1:	.word Lt0
Lp2:	.word Lt1
Lp3:	.word _5UTBY
Lp4:	.word _5ERET
Lp5:	.word _5QUIT
Lt0:
	.word 0x4100
Lt1:
	.word 0x4f4b
