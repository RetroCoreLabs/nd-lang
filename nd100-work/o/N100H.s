# module N100H: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# K
	.space 1
Lr0:			# ONE
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	aaa 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# BOTH
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 2
	saa 9
	sta ,b -122
	saa 4
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# WV
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 2
	lda ,b -121
	aaa 2
	sta ,b -122
	jpl i Lp5
Lp4:	.word _5ENTR
Lp5:	.word _5LEAV
Lr3:			# IW
Ll3:
	copy ad1 sl dx
	jpl i Lp6
	.word 2
	sta ,b -121
	sta ,b -122
	lda ,b -121
	aaa 1
	jpl i Lp7
Lp6:	.word _5ENTR
Lp7:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp8
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	jpl i Lp9
	jpl i Lp10
	sta ,b -121
	ldx ,b -126
	lda ,x 6
	sta i Lp11
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	lda ,b -126
	aaa 7
	sta ,b -126
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp10
	sta ,b -121
	lda ,b -126
	aaa -7
	sta ,b -126
	lda ,b -121
	ldx ,b -126
	sta ,x 7
	jpl i Lp15
	jpl i Lp10
	ldx ,b -126
	lda ,x 6
	sta i Lp16
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	lda i Lp11
	aaa 1
	jpl i Lp18
	jpl i Lp10
	sta ,b -121
	ldx ,b -126
	lda ,x 6
	sta i Lp19
	lda ,b -121
	sta ,b -122
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda ,b -122
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp10
	copy sa dt
	saa 3
	skp dt lst sa
	jmp Ll5
	saa 1
	sta i Lp19
Ll5:
Ll4:
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp10
	copy sa dt
	saa 5
	skp dt lst sa
	jmp Ll7
	saa 2
	sta i Lp19
Ll7:
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp26
	jpl i Lp27
	stz i Lp11
	stz i Lp16
	saa 1
	jmp Lk4
Lp8:	.word _5INIT
Lp9:	.word Lr1
Lp10:	.word _5ERET
Lp11:	.word Lv1
Lp12:	.word Lt0
Lp13:	.word _5UTI4
Lp14:	.word Lr0
Lp15:	.word Lr2
Lp16:	.word Lv2
Lp17:	.word Lt1
Lp18:	.word Lr3
Lp19:	.word Lv3
Lp20:	.word Lt2
Lp21:	.word Lt3
Lp24:	.word Lt4
Lk4:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	saa 3
	sta i Lp11
	sta ,b -122
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda ,b -122
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp10
	sta ,b -121
	saa 9
	sub ,b -121
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp10
	sta ,b -121
	saa 40
	.word 0154760
	ldt ,b -121
	rdiv st
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp10
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp10
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp10
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	jpl i Lp33
Lp25:	.word Lt5
Lp26:	.word _5UTI4
Lp27:	.word _5ERET
Lp28:	.word Lt6
Lp30:	.word Lt7
Lp31:	.word Lt8
Lp32:	.word Lt9
Lp33:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
Lt2:
	.word 0x4934
Lt3:
	.word 0x4934
Lt4:
	.word 0x4934
Lt5:
	.word 0x4934
Lt6:
	.word 0x4934
Lt7:
	.word 0x4934
Lt8:
	.word 0x4934
Lt9:
	.word 0x4934
