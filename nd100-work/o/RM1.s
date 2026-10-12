# module RM1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# IA
	.space 4
Lv2:			# IB
	.space 4
Lv3:			# G
	.space 1
Lr0:			# LEAST
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	ldx ,b -122
	lda ,x i Lp1
	sta ,b -120
	ldt ,x i Lp2
	skp dt lst sa
	jmp Ll1
	lda ,x i Lp2
	sta ,b -120
Ll1:
Ll0:
	jpl i Lp4
Lp0:	.word _5ENTR
Lp1:	.word Lv1-1
Lp2:	.word Lv2-1
Lp4:	.word _5LEAV
Lr1:			# MOST
Ll5:
	copy ad1 sl dx
	jpl i Lp5
	.word 3
	ldx ,b -122
	lda ,x i Lp6
	sta ,b -120
	ldt ,x i Lp7
	skp da lst st
	jmp Ll4
	lda ,x i Lp7
	sta ,b -120
Ll4:
Ll3:
	aaa 1
	jpl i Lp9
Lp5:	.word _5ENTR
Lp6:	.word Lv1-1
Lp7:	.word Lv2-1
Lp9:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp10
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 5
	sax 2
	sta ,x i Lp11
	saa 3
	sax 2
	sta ,x i Lp12
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp13
	jpl i Lp14
	sta i Lp15
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp15
	.word 0154760
	std ,x 10
	jpl i Lp17
	jpl i Lp14
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp18
	jpl i Lp14
	sta i Lp15
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp15
	.word 0154760
	std ,x 10
	jpl i Lp17
	jpl i Lp14
	jpl i Lp20
Lp10:	.word _5INIT
Lp11:	.word Lv1-1
Lp12:	.word Lv2-1
Lp13:	.word Lr0
Lp14:	.word _5ERET
Lp15:	.word Lv3
Lp16:	.word Lt0
Lp17:	.word _5UTI4
Lp18:	.word Lr1
Lp19:	.word Lt1
Lp20:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
