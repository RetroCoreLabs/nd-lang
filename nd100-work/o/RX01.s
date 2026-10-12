# module RX01: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# K
	.space 1
Lr0:			# RW
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	saa 5
	sta ,b -122
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# V
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 1
	lda i Lp3
	add ,b -122
	sta i Lp3
	jpl i Lp4
Lp2:	.word _5ENTR
Lp3:	.word Lv3
Lp4:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp5
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	jpl i Lp6
	jpl i Lp7
	ldx ,b -126
	lda ,x 6
	sta i Lp8
	saa 3
	sta ,x 6
	jpl i Lp9
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp7
	jpl i Lp6
	jpl i Lp7
	ldx ,b -126
	lda ,x 6
	sta i Lp8
	saa 5
	sta i Lp13
	saa 3
	sta ,x 6
	jpl i Lp9
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp20
	jpl i Lp21
	jpl i Lp22
	jpl i Lp21
	ldx ,b -126
	lda ,x 6
	sta i Lp8
	skp lst sa
	jmp Ll3
	saa 1
	sta i Lp13
Ll3:
Ll2:
	saa 3
	sta ,x 6
	jpl i Lp23
	jpl i Lp21
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp20
	jpl i Lp21
	jpl i Lp22
	jpl i Lp21
	ldx ,b -126
	lda ,x 6
	sta i Lp8
	skp lst sa
	jmp Ll5
	saa 1
	sta ,x 6
	jpl i Lp23
	jpl i Lp21
Ll5:
Ll4:
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp23
	jpl i Lp21
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp20
	jpl i Lp21
	jpl i Lp22
	jpl i Lp21
	ldx ,b -126
	lda ,x 6
	sta i Lp8
	lda i Lp11
	.word 0154760
	ldt i Lp8
	rdiv st
	sta i Lp13
	saa 3
	sta ,x 6
	jpl i Lp23
	jpl i Lp21
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	jmp Lk2
Lp5:	.word _5INIT
Lp6:	.word Lr0
Lp7:	.word _5ERET
Lp8:	.word Lv1
Lp9:	.word Lr1
Lp10:	.word Lt0
Lp11:	.word Lv3
Lp12:	.word _5UTI4
Lp13:	.word Lv2
Lp14:	.word Lt1
Lp16:	.word Lt2
Lp18:	.word Lt3
Lp19:	.word Lt4
Lk2:
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp7
	jpl i Lp6
	jpl i Lp7
	ldx ,b -126
	lda ,x 6
	sta i Lp8
	jpl i Lp6
	jpl i Lp7
	ldx ,b -126
	lda ,x 6
	sta i Lp13
	saa 3
	sta ,x 6
	jpl i Lp9
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp7
	jpl i Lp25
Lp20:	.word _5UTI4
Lp21:	.word _5ERET
Lp22:	.word Lr0
Lp23:	.word Lr1
Lp24:	.word Lt5
Lp25:	.word _5QUIT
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
