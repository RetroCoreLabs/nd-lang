# module RL05: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# K
	.space 1
Lr0:			# E1
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	lda ,b -122
	jaf Ll1
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -122
	aaa 1
	sta i Lp3
	jpl i Lp4
Lp0:	.word _5ENTR
Lp2:	.word _5ERET
Lp3:	.word Lv1
Lp4:	.word _5LEAV
Lr1:			# T1
Ll5:
	copy ad1 sl dx
	jpl i Lp5
	.word 2
	lda ,b -122
	sta ,b -121
	lda i Lp6
	.word 0154760
	ldt ,b -121
	rdiv st
	sta i Lp7
	copy ad1 st da
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	lda i Lp6
	.word 0154760
	ldt ,b -121
	rdiv st
	sta i Lp7
	copy sa dt
	lda ,b -121
	skp da lst st
	jmp Ll4
	saa 1
	sta i Lp6
Ll4:
Ll3:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	jpl i Lp13
Lp5:	.word _5ENTR
Lp6:	.word Lv1
Lp7:	.word Lv2
Lp8:	.word Lt0
Lp9:	.word _5UTI4
Lp10:	.word _5ERET
Lp12:	.word Lt1
Lp13:	.word _5LEAV
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lr2:			# V2
Ll6:
	copy ad1 sl dx
	jpl i Lp14
	.word 2
	lda ,b -122
	add ,b -121
	sta i Lp15
	jpl i Lp16
Lp14:	.word _5ENTR
Lp15:	.word Lv3
Lp16:	.word _5LEAV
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
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp18
	jpl i Lp19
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
	jpl i Lp22
	jpl i Lp19
	saa 100
	sta i Lp21
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp23
	jpl i Lp19
	lda i Lp21
	ldx ,b -126
	sta ,x 6
	lda i Lp21
	sta ,x 7
	jpl i Lp24
	jpl i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp26
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda i Lp21
	sta i Lp27
	ldx ,b -126
	sta ,x 6
	lda i Lp27
	sta ,x 7
	jpl i Lp24
	jpl i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp26
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda i Lp21
	jaf Ll8
	jpl i Lp30
Ll8:
Ll7:
	aaa 1
	sta i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	jpl i Lp30
Lp17:	.word _5INIT
Lp18:	.word Lr0
Lp19:	.word _5ERET
Lp20:	.word Lt2
Lp21:	.word Lv1
Lp22:	.word _5UTI4
Lp23:	.word Lr1
Lp24:	.word Lr2
Lp25:	.word Lt3
Lp26:	.word Lv3
Lp27:	.word Lv2
Lp28:	.word Lt4
Lp30:	.word _5QUIT
Lp31:	.word Lt5
Lt2:
	.word 0x4936
Lt3:
	.word 0x4936
Lt4:
	.word 0x4936
Lt5:
	.word 0x4936
