# module PW1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# B1
	.space 155
Lv2:			# B2
	.space 155
Lv3:			# B3
	.space 201
Lv4:			# IA
	.space 310
Lv5:			# X
	.space 1
Lr0:			# SUB
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	lda ,b -120
	sta i Lp1
	jpl i Lp2
Lp0:	.word _5ENTR
Lp1:	.word Lv5
Lp2:	.word _5LEAV
Lr1:			# SIA
Ll1:
	copy ad1 sl dx
	jpl i Lp3
	.word 3
	lda ,b -120
	sta i Lp4
	jpl i Lp5
Lp3:	.word _5ENTR
Lp4:	.word Lv5
Lp5:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp6
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	lda Lp7
	swap cld sa dd
	ldt Lp8
	ldx ,b -126
	stf ,x 6
	jpl i Lp9
	jpl i Lp10
	lda Lp7
	swap cld sa dd
	ldt Lp8
	ldx ,b -126
	stf ,x 6
	jpl i Lp9
	jpl i Lp10
	lda Lp11
	swap cld sa dd
	ldt Lp12
	ldx ,b -126
	stf ,x 6
	jpl i Lp9
	jpl i Lp10
	lda Lp13
	sta i Lp14
	lda Lp11
	swap cld sa dd
	ldt Lp12
	ldx ,b -126
	stf ,x 6
	jpl i Lp9
	jpl i Lp10
	lda Lp15
	swap cld sa dd
	ldt Lp16
	ldx ,b -126
	stf ,x 6
	jpl i Lp17
	jpl i Lp10
	lda Lp18
	swap cld sa dd
	ldt Lp19
	ldx ,b -126
	stf ,x 6
	jpl i Lp9
	jpl i Lp10
	lda Lp18
	swap cld sa dd
	ldt Lp19
	ldx ,b -126
	stf ,x 6
	jpl i Lp9
	jpl i Lp10
	lda i Lp14
	add Lp20
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp10
	jpl i Lp23
Lp6:	.word _5INIT
Lp7:	.word 309
Lp8:	.word Lv1
Lp9:	.word Lr0
Lp10:	.word _5ERET
Lp11:	.word 309
Lp12:	.word Lv2
Lp13:	.word 309
Lp14:	.word Lv5
Lp15:	.word 309
Lp16:	.word Lv4
Lp17:	.word Lr1
Lp18:	.word 400
Lp19:	.word Lv3
Lp20:	.word 309
Lp21:	.word Lt0
Lp22:	.word _5UTI4
Lp23:	.word _5QUIT
Lt0:
	.word 0x4936
