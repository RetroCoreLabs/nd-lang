# module RL07: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lr0:			# TWO
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 8
	lda ,b -120
	add ,b -119
	add ,b -116
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# CUT
Ll3:
	copy ad1 sl dx
	jpl i Lp2
	.word 4
	lda ,b -122
	sta ,b -119
	saa 3
	add ,b -122
	ldt ,b -121
	skp dt lst sa
	jmp Ll2
	copy st da
	aaa -3
	sta ,b -119
Ll2:
Ll1:
	lda ,b -119
	jpl i Lp4
Lp2:	.word _5ENTR
Lp4:	.word _5LEAV
Lr2:			# PASS
Ll4:
	copy ad1 sl dx
	jpl i Lp5
	.word 8
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	aaa 1
	sta ,x 9
	ldf ,b -118
	stf ,x 10
	jpl i Lp6
	jpl i Lp7
	jpl i Lp8
Lp5:	.word _5ENTR
Lp6:	.word Lr0
Lp7:	.word _5ERET
Lp8:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp9
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 20
	ldx ,b -126
	sta ,x 6
	saa 10
	sta ,x 7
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
	saa 2
	swap cld sa dd
	ldt Lp15
	ldx ,b -126
	stf ,x 6
	saa 4
	sta ,x 9
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 10
	jpl i Lp17
	jpl i Lp11
	sta i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp12
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp11
	jpl i Lp19
Lp9:	.word _5INIT
Lp10:	.word Lr1
Lp11:	.word _5ERET
Lp12:	.word Lv1
Lp13:	.word Lt0
Lp14:	.word _5UTI4
Lp15:	.word Lt1
Lp16:	.word Lt2
Lp17:	.word Lr2
Lp18:	.word Lt3
Lp19:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x6162
	.word 0x6300
Lt2:
	.word 0x6465
Lt3:
	.word 0x4936
