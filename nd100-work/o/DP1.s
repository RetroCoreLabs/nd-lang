# module DP1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.word 0x0001
Lr0:			# R1
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	lda i Lp1
	aaa 10
	jpl i Lp2
Lp0:	.word _5ENTR
Lp1:	.word Lv1
Lp2:	.word _5LEAV
Lv2:			# B
	.word 0x0002
Lv3:			# T1
	.word 0x7465
	.word 0x7874
	.word 0x206f
	.word 0x6e65
Lr1:			# R2
Ll1:
	copy ad1 sl dx
	jpl i Lp3
	.word 1
	lda i Lp4
	add i Lp5
	jpl i Lp6
Lp3:	.word _5ENTR
Lp4:	.word Lv1
Lp5:	.word Lv2
Lp6:	.word _5LEAV
Lv4:			# C
	.word 0x0003
Lv5:			# ARR
	.space 3
Lv6:			# ODD
	.word 0x0078
	.word 0x797a
Lr2:			# R3
Ll2:
	copy ad1 sl dx
	jpl i Lp7
	.word 2
	lda ,b -122
	add i Lp8
	jpl i Lp9
Lp7:	.word _5ENTR
Lp8:	.word Lv4
Lp9:	.word _5LEAV
Lv7:			# D
	.word 0x0004
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp10
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 7
	sax 2
	sta ,x i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	jpl i Lp13
	jpl i Lp14
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp15
	jpl i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	jpl i Lp17
	jpl i Lp29
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp15
	jpl i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 5
	ldx ,b -126
	sta ,x 6
	jpl i Lp19
	jpl i Lp29
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp15
	jpl i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp21
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	sax 2
	lda ,x i Lp11
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp15
	jpl i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	saa 7
	swap cld sa dd
	ldt Lp24
	stf ,x 10
	jpl i Lp28
	jpl i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	jmp Lk3
Lp10:	.word _5INIT
Lp11:	.word Lv5-1
Lp12:	.word Lt0
Lp13:	.word Lr0
Lp14:	.word _5ERET
Lp15:	.word _5UTI4
Lp16:	.word Lt1
Lp17:	.word Lr1
Lp18:	.word Lt2
Lp19:	.word Lr2
Lp20:	.word Lt3
Lp21:	.word Lv7
Lp22:	.word Lt4
Lp23:	.word Lt5
Lp24:	.word Lv3
Lp25:	.word _5UTBY
Lp26:	.word Lt6
Lk3:
	saa 3
	copy sa dd
	saa 1
	ldt Lp27
	stf ,x 10
	jpl i Lp25
	jpl i Lp14
	jpl i Lp30
Lp27:	.word Lv6
Lp28:	.word _5UTBY
Lp29:	.word _5ERET
Lp30:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
Lt5:
	.word 0x4138
Lt6:
	.word 0x4133
