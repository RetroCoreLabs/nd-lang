# module DR7: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# I
	.space 1
Lv3:			# P1
	.space 1
Lv4:			# Q1
	.space 1
Lv5:			# P2
	.space 2
Lv6:			# Q2
	.space 2
Lv7:			# P3
	.space 3
Lv8:			# Q3
	.space 3
Lv9:			# P5
	.space 5
Lv10:			# Q5
	.space 5
Lv11:			# PP
	.space 1
Lv12:			# PQ
	.space 1
Lv13:			# PA
	.space 3
Lr0:			# SUMA
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda i ,b -122
	ldx ,b -122
	add ,x 2
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# CP
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 13
	lda i ,b -122
	sta ,b -117
	ldd i ,b -121
	std ,b -116
	ldf i ,b -120
	stf ,b -114
	ldf ,b -114
	stf i ,b -119
	lda ,b -114
	sta ,b -111
	lda ,b -114
	aaa 1
	sta ,b -110
	saa 5
	sta ,b -113
	lda ,b -113
	sta ,b -111
	lda ,b -113
	add ,b -112
	sta ,b -110
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	jpl i Lp3
	jpl i Lp4
	add ,b -111
	add ,b -110
	jpl i Lp5
Lp2:	.word _5ENTR
Lp3:	.word Lr0
Lp4:	.word _5ERET
Lp5:	.word _5LEAV
Lr2:			# CP5
Ll2:
	copy ad1 sl dx
	jpl i Lp6
	.word 8
	ldx ,b -122
	ldf ,x 0
	stf ,b -119
	ldd ,x 3
	std ,b -116
	ldx ,b -121
	ldf ,b -119
	stf ,x 0
	ldd ,b -116
	std ,x 3
	lda ,b -115
	jpl i Lp7
Lp6:	.word _5ENTR
Lp7:	.word _5LEAV
Lr3:			# PTST
Ll5:
	copy ad1 sl dx
	jpl i Lp8
	.word 2
	lda ,b -122
	jaf Ll4
	saa 1
	jpl i Lp10
Ll4:
Ll3:
	ldx ,b -122
	lda ,x 1
	jpl i Lp10
Lp8:	.word _5ENTR
Lp10:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp11
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	ldx Lp12
	sta ,x 0
	saa 2
	ldx Lp13
	sta ,x 1
	saa 3
	ldx Lp14
	sta ,x 2
	saa 5
	ldx Lp15
	sta ,x 4
	lda Lp12
	ldx ,b -126
	sta ,x 6
	lda Lp13
	sta ,x 7
	lda Lp14
	sta ,x 8
	lda Lp16
	sta ,x 9
	jpl i Lp17
	jpl i Lp18
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp18
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	ldx Lp16
	lda ,x 2
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp21
	jpl i Lp32
	lda Lp15
	ldx ,b -126
	sta ,x 6
	lda Lp23
	sta ,x 7
	jpl i Lp24
	jpl i Lp32
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp32
	ldx Lp14
	stz ,x 0
	stz ,x 1
	lda ,x 0
	sta ,x 1
	lda Lp14
	sta i Lp26
	lda Lp16
	sta i Lp27
	ldx i Lp26
	ldf ,x 0
	ldx i Lp27
	stf ,x 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	lda i Lp26
	ldx ,b -126
	sta ,x 6
	jpl i Lp31
	jpl i Lp32
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp33
	jpl i Lp32
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	jmp Lk4
Lp11:	.word _5INIT
Lp12:	.word Lv3
Lp13:	.word Lv5
Lp14:	.word Lv7
Lp15:	.word Lv9
Lp16:	.word Lv8
Lp17:	.word Lr1
Lp18:	.word _5ERET
Lp19:	.word Lv1
Lp20:	.word Lt0
Lp21:	.word _5UTI4
Lp22:	.word Lt1
Lp23:	.word Lv10
Lp24:	.word Lr2
Lp25:	.word Lt2
Lp26:	.word Lv11
Lp27:	.word Lv12
Lp28:	.word Lt3
Lp29:	.word Lr3
Lp30:	.word Lt4
Lk4:
	copy sa dx
	stz ,x 6
	jpl i Lp29
	jpl i Lp18
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp21
	jpl i Lp18
	lda Lp19
	sax 1
	sta ,x i Lp34
	saa 1
	sta i Lp35
	saa 9
	ldx i Lp35
	ldx ,x i Lp34
	sta ,x 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp18
	jpl i Lp37
Lp31:	.word Lr3
Lp32:	.word _5ERET
Lp33:	.word _5UTI4
Lp34:	.word Lv13
Lp35:	.word Lv2
Lp36:	.word Lt5
Lp37:	.word _5QUIT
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
