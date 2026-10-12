# module DF1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# Y
	.space 1
Lv3:			# IA
	.space 5
Lv4:			# S
	.space 5
Lv5:			# R1
	.space 2
Lv6:			# IP
	.space 1
Lr0:			# ADROF
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	sat 0
	sht shr 1
	lda ,b -122
	radd st da
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# DIF
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 3
	lda ,b -122
	sub ,b -121
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp4
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	sat 0
	sht shr 1
	lda Lp5
	radd st da
	sta i Lp6
	saa 9
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	jpl i Lp7
	jpl i Lp8
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp6
	sub i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	sat 2
	sht shr 1
	lda Lp5
	radd st da
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp9
	sub i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	sat 3
	sht shr 1
	lda Lp5
	radd st da
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp9
	sub i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp21
	lda Lp6
	sta i Lp9
	lda Lp6
	sta i Lp14
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp6
	sub i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp21
	lda Lp16
	aaa 2
	sta i Lp6
	lda Lp16
	aaa 4
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp9
	sub i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp21
	lda Lp18
	sta i Lp6
	lda Lp18
	aaa 1
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	lda i Lp9
	ldx ,b -126
	sta ,x 6
	lda i Lp6
	jmp Lk2
Lp4:	.word _5INIT
Lp5:	.word Lv4
Lp6:	.word Lv1
Lp7:	.word Lr0
Lp8:	.word _5ERET
Lp9:	.word Lv2
Lp10:	.word Lt0
Lp11:	.word _5UTI4
Lp12:	.word Lt1
Lp13:	.word Lt2
Lp14:	.word Lv6
Lp15:	.word Lt3
Lp16:	.word Lv3-1
Lp17:	.word Lt4
Lp18:	.word Lv5
Lp19:	.word Lt5
Lk2:
	sta ,x 7
	jpl i Lp20
	jpl i Lp8
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	sat 4
	sht shr 1
	lda Lp5
	radd st da
	ldx ,b -126
	sta ,x 6
	sat 0
	sht shr 1
	lda Lp5
	radd st da
	sta ,x 7
	jpl i Lp20
	jpl i Lp8
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	jpl i Lp24
Lp20:	.word Lr1
Lp21:	.word _5ERET
Lp22:	.word _5UTI4
Lp23:	.word Lt6
Lp24:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
Lt3:
	.word 0x4936
Lt4:
	.word 0x4936
Lt5:
	.word 0x4936
Lt6:
	.word 0x4936
