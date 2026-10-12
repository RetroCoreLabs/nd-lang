# module MD2: ND-100 code for nd100-as, written by plancc
	.text
	.globl _HI10
	.stabs "_HI10",0xa4,0,0,-10
_HI10:
Lv0:			# HI10
	.word 0x0001
	.word 0x0002
	.word 0x0003
	.globl _BT2
	.stabs "_BT2",0xa4,0,0,-1
_BT2:
Lv1:			# BT2
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.globl _REC1
_REC1:
Lv2:			# REC1
	.space 3
	.globl _M2D
	.stabs "_M2D",0xa4,0,0,-4
_M2D:
Lv3:			# M2D
	.space 6
	.globl _PTR
_PTR:
Lv4:			# PTR
	.space 1
	.globl _SV
_SV:
Lv5:			# SV
	.word 0x0004
	.globl _GQ
_GQ:
Lv6:			# GQ
	.space 1
	.globl _NEG
	.stabs "_NEG",0xa4,0,0,2
_NEG:
Lv7:			# NEG
	.word 0x0005
	.word 0x0006
	.word 0x0007
	.word 0x0008
	.globl _BT0
_BT0:
Lv8:			# BT0
	.word 0x7778
	.word 0x797a
	.globl _SELF
_SELF:
Lr0:			# SELF
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	jaf Ll1
	lda i Lp2
	jpl i Lp3
Ll1:
Ll0:
	lda ,b -122
	aaa -1
	ldx ,b -126
	sta ,x 6
	jpl Ll2
	jpl i Lp4
	sax 10
	add ,x i Lp5
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word Lv5
Lp3:	.word _5LEAV
Lp4:	.word _5ERET
Lp5:	.word Lv0-10
	.globl _USER
_USER:
Lr1:			# USER
Ll3:
	copy ad1 sl dx
	jpl i Lp6
	.word 1
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl i Lp8
	sax -1
	add ,x i Lp9
	jpl i Lp10
Lp6:	.word _5ENTR
Lp7:	.word Lr0
Lp8:	.word _5ERET
Lp9:	.word Lv7+2
Lp10:	.word _5LEAV
	.globl _SETP
_SETP:
Lr2:			# SETP
Ll4:
	copy ad1 sl dx
	jpl i Lp11
	.word 0
	lda Lp12
	sta i Lp13
	saa 7
	ldx Lp12
	sta ,x 1
	jpl i Lp14
Lp11:	.word _5ENTR
Lp12:	.word Lv2
Lp13:	.word Lv4
Lp14:	.word _5LEAV
