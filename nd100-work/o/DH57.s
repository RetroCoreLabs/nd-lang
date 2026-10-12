# module DH57: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# A
	.space 1
Lv3:			# B
	.space 1
Lr0:			# CALLEE
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	aaa 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# FAR
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 3
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp3
	jpl i Lp4
	sta ,b -120
	lda i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	aaa 1
	sta i Lp5
	lda ,b -120
	jmp Lk1
Lp2:	.word _5ENTR
Lp3:	.word Lr0
Lp4:	.word _5ERET
Lp5:	.word Lv3
Lk1:
	jpl i Lp6
Lp6:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp7
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp8
	stz i Lp9
	saa 3
	ldx ,b -126
	sta ,x 6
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
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp11
	jpl i Lp16
Lp7:	.word _5INIT
Lp8:	.word Lv2
Lp9:	.word Lv3
Lp10:	.word Lr1
Lp11:	.word _5ERET
Lp12:	.word Lv1
Lp13:	.word Lt0
Lp14:	.word _5UTI4
Lp15:	.word Lt1
Lp16:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
