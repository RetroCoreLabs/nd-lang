# module RL03: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# K
	.space 1
Lr0:			# R1
Ll6:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	lda ,b -122
	ldt ,b -121
	skp da lst st
	jmp Ll1
	saa 5
	sta ,b -120
	jmp Ll0
Ll1:
	saa 6
	sta ,b -120
Ll0:
	aaa 1
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp3
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	lda ,b -122
	ldt ,b -121
	skp da lst st
	jmp Ll3
	saa 5
	sta ,b -120
	jmp Ll2
Ll3:
	saa 6
	sta ,b -119
Ll2:
	lda ,b -120
	aaa 1
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	lda ,b -122
	jaf Ll5
	jpl i Lp10
Ll5:
Ll4:
	aaa 1
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	jpl i Lp10
Lp0:	.word _5ENTR
Lp3:	.word Lt0
Lp4:	.word _5UTI4
Lp5:	.word _5ERET
Lp8:	.word Lt1
Lp10:	.word _5LEAV
Lp11:	.word Lv1
Lp12:	.word Lt2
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
	jpl i Lp13
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 40
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	jpl i Lp14
	jpl i Lp15
	ldx ,b -126
	stz ,x 6
	saa 3
	sta ,x 7
	jpl i Lp14
	jpl i Lp15
	jpl i Lp16
Lp13:	.word _5INIT
Lp14:	.word Lr0
Lp15:	.word _5ERET
Lp16:	.word _5QUIT
