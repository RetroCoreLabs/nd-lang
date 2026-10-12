# module RX02: ND-100 code for nd100-as, written by plancc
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
Lr2:			# R1
Ll4:
	copy ad1 sl dx
	jpl i Lp5
	.word 3
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp6
	jpl i Lp7
	jpl i Lp8
	jpl i Lp7
	ldx ,b -126
	lda ,x 6
	sta ,b -121
	sta i Lp9
	lda ,b -121
	sta ,x 6
	jpl i Lp6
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
	jpl i Lp8
	jpl i Lp7
	ldx ,b -126
	lda ,x 6
	sta ,b -121
Ll2:
	lda ,b -121
	sat 8
	skp da lst st
	jmp Ll3
	ldx ,b -126
	sta ,x 6
	jpl i Lp6
	jpl i Lp7
	lda ,b -121
	aaa 1
	sta ,b -121
	jmp Ll2
Ll3:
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
	jpl i Lp12
	jpl i Lp7
	jpl i Lp8
	jpl i Lp7
	ldx ,b -126
	lda ,x 6
	sta ,b -120
	sta ,x 6
	jpl i Lp6
	jpl i Lp7
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	jpl i Lp6
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp7
	jpl i Lp16
Lp5:	.word _5ENTR
Lp6:	.word Lr1
Lp7:	.word _5ERET
Lp8:	.word Lr0
Lp9:	.word Lv1
Lp10:	.word Lt0
Lp11:	.word Lv3
Lp12:	.word _5UTI4
Lp14:	.word Lt1
Lp15:	.word Lt2
Lp16:	.word _5LEAV
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp17
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp18
	jpl i Lp19
	jpl i Lp20
Lp17:	.word _5INIT
Lp18:	.word Lr2
Lp19:	.word _5ERET
Lp20:	.word _5QUIT
