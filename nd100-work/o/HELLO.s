# module HELLO: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# MSG
	.word 0x4845
	.word 0x4c4c
	.word 0x4f2c
	.word 0x2057
	.word 0x4f52
	.word 0x4c44
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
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
	saa 2
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	saa 11
	swap cld sa dd
	ldt Lp2
	stf ,x 10
	jpl i Lp3
	jpl i Lp4
	jpl i Lp5
Lp0:	.word _5INIT
Lp1:	.word Lt0
Lp2:	.word Lv1
Lp3:	.word _5UTBY
Lp4:	.word _5ERET
Lp5:	.word _5QUIT
Lt0:
	.word 0x4131
	.word 0x3200
