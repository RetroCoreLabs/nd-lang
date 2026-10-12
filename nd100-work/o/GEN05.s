# module GEN05: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lr0:			# R0
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 0
	saa 1
	sta i Lp1
	jpl i Lp2
Lp0:	.word _5ENTR
Lp1:	.word Lv1
Lp2:	.word _5LEAV
Lr1:			# R1
Ll1:
	copy ad1 sl dx
	jpl i Lp3
	.word 1
	lda ,b -122
	sta i Lp4
	jpl i Lp5
Lp3:	.word _5ENTR
Lp4:	.word Lv1
Lp5:	.word _5LEAV
Lr2:			# R3
Ll2:
	copy ad1 sl dx
	jpl i Lp6
	.word 3
	lda ,b -122
	add ,b -121
	add ,b -120
	sta i Lp7
	jpl i Lp8
Lp6:	.word _5ENTR
Lp7:	.word Lv1
Lp8:	.word _5LEAV
Lr3:			# RW
Ll3:
	copy ad1 sl dx
	jpl i Lp9
	.word 1
	saa 5
	sta ,b -122
	jpl i Lp10
Lp9:	.word _5ENTR
Lp10:	.word _5LEAV
Lr4:			# RRW
Ll4:
	copy ad1 sl dx
	jpl i Lp11
	.word 1
	lda ,b -122
	aaa 1
	sta ,b -122
	jpl i Lp12
Lp11:	.word _5ENTR
Lp12:	.word _5LEAV
Lr5:			# TWICE
Ll5:
	copy ad1 sl dx
	jpl i Lp13
	.word 1
	sta ,b -122
	sha 1
	jpl i Lp14
Lp13:	.word _5ENTR
Lp14:	.word _5LEAV
Lr6:			# LOC
Ll6:
	copy ad1 sl dx
	jpl i Lp15
	.word 5
	lda ,b -122
	sta ,b -120
	aaa 1
	sta ,b -119
	saa 3
	sta ,b -118
	lda ,b -119
	jpl i Lp16
Lp15:	.word _5ENTR
Lp16:	.word _5LEAV
Lr7:			# FAIL
Ll9:
	copy ad1 sl dx
	jpl i Lp17
	.word 1
	lda ,b -122
	jaf Ll8
	jpl i Lp19
Ll8:
Ll7:
	jpl i Lp20
Lp17:	.word _5ENTR
Lp19:	.word _5LEAV
Lp20:	.word _5ERET
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp21
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	jpl i Lp22
	jpl i Lp23
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp24
	jpl i Lp23
	saa 1
	ldx ,b -126
	sta ,x 6
	lda i Lp25
	sta ,x 7
	saa 3
	sta ,x 8
	jpl i Lp26
	jpl i Lp23
	jpl i Lp27
	jpl i Lp23
	ldx ,b -126
	lda ,x 6
	sta i Lp25
	lda i Lp28
	sta ,x 6
	jpl i Lp29
	jpl i Lp23
	ldx ,b -126
	lda ,x 6
	sta i Lp28
	lda i Lp25
	jpl i Lp30
	jpl i Lp23
	sta i Lp28
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp31
	jpl i Lp23
	sta i Lp25
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp31
	jpl i Lp23
	ldx ,b -126
	stz ,x 6
	jpl i Lp32
	jpl i Lp23
	jpl i Lp33
Lp21:	.word _5INIT
Lp22:	.word Lr0
Lp23:	.word _5ERET
Lp24:	.word Lr1
Lp25:	.word Lv1
Lp26:	.word Lr2
Lp27:	.word Lr3
Lp28:	.word Lv2
Lp29:	.word Lr4
Lp30:	.word Lr5
Lp31:	.word Lr6
Lp32:	.word Lr7
Lp33:	.word _5QUIT
