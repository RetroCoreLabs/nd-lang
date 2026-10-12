# module BE02: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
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
Lr1:			# RRW
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 1
	lda ,b -122
	aaa 1
	sta ,b -122
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# MIX
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 3
	lda ,b -122
	sha 1
	sta ,b -121
	lda ,b -120
	add ,b -122
	sta ,b -120
	jpl i Lp5
Lp4:	.word _5ENTR
Lp5:	.word _5LEAV
Lr3:			# BOTH
Ll3:
	copy ad1 sl dx
	jpl i Lp6
	.word 2
	saa 9
	sta ,b -122
	saa 4
	jpl i Lp7
Lp6:	.word _5ENTR
Lp7:	.word _5LEAV
Lr4:			# USER
Ll4:
	copy ad1 sl dx
	jpl i Lp8
	.word 4
	lda ,b -122
	sta ,b -120
	ldx ,b -126
	sta ,x 6
	jpl i Lp9
	jpl i Lp10
	ldx ,b -126
	lda ,x 6
	sta ,b -120
	jpl i Lp11
	jpl i Lp10
	ldx ,b -126
	lda ,x 6
	sta ,b -119
	lda ,b -120
	sta ,x 6
	lda ,b -120
	sta ,x 8
	jpl i Lp12
	jpl i Lp10
	ldx ,b -126
	lda ,x 7
	sta ,b -119
	lda ,x 8
	sta ,b -120
	mpy Lp13
	add ,b -119
	jpl i Lp14
Lp8:	.word _5ENTR
Lp9:	.word Lr1
Lp10:	.word _5ERET
Lp11:	.word Lr0
Lp12:	.word Lr2
Lp13:	.word 100
Lp14:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp15
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	jpl i Lp16
	jpl i Lp17
	ldx ,b -126
	lda ,x 6
	sta i Lp18
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp18
	ldx ,b -126
	sta ,x 6
	jpl i Lp21
	jpl i Lp33
	ldx ,b -126
	lda ,x 6
	sta i Lp18
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	saa 7
	sta i Lp23
	saa 3
	ldx ,b -126
	sta ,x 6
	lda i Lp23
	sta ,x 8
	jpl i Lp24
	jpl i Lp33
	ldx ,b -126
	lda ,x 7
	sta i Lp18
	lda ,x 8
	sta i Lp23
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp23
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	jpl i Lp27
	jpl i Lp33
	sta ,b -121
	ldx ,b -126
	lda ,x 6
	sta i Lp18
	lda ,b -121
	sta i Lp23
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp23
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	saa 20
	ldx ,b -126
	sta ,x 6
	jpl i Lp30
	jpl i Lp33
	sta ,b -122
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda ,b -122
	.word 0154760
	jmp Lk5
Lp15:	.word _5INIT
Lp16:	.word Lr0
Lp17:	.word _5ERET
Lp18:	.word Lv1
Lp19:	.word Lt0
Lp20:	.word _5UTI4
Lp21:	.word Lr1
Lp22:	.word Lt1
Lp23:	.word Lv2
Lp24:	.word Lr2
Lp25:	.word Lt2
Lp26:	.word Lt3
Lp27:	.word Lr3
Lp28:	.word Lt4
Lp29:	.word Lt5
Lp30:	.word Lr4
Lp31:	.word Lt6
Lk5:
	std ,x 10
	jpl i Lp20
	jpl i Lp17
	jpl i Lp34
Lp32:	.word _5UTI4
Lp33:	.word _5ERET
Lp34:	.word _5QUIT
Lt0:
	.word 0x4938
Lt1:
	.word 0x4938
Lt2:
	.word 0x4938
Lt3:
	.word 0x4938
Lt4:
	.word 0x4938
Lt5:
	.word 0x4938
Lt6:
	.word 0x4938
