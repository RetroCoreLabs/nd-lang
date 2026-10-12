# module N100F: ND-100 code for nd100-as, written by plancc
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
Lr1:			# MID
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 3
	lda ,b -122
	add ,b -120
	sta ,b -121
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# WW
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 3
	lda ,b -121
	aaa 1
	sta ,b -121
	saa 7
	sta ,b -122
	lda ,b -121
	sha 1
	jpl i Lp5
Lp4:	.word _5ENTR
Lp5:	.word _5LEAV
Lr3:			# FAIL
Ll5:
	copy ad1 sl dx
	jpl i Lp6
	.word 1
	lda ,b -122
	sat 5
	skp dt lst sa
	jmp Ll4
	saa 9
	jpl i Lp8
Ll4:
Ll3:
	lda ,b -122
	sta i Lp9
	jpl i Lp10
Lp6:	.word _5ENTR
Lp8:	.word _5ERET
Lp9:	.word Lv1
Lp10:	.word _5LEAV
Lr4:			# WRAP
Ll6:
	copy ad1 sl dx
	jpl i Lp11
	.word 4
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp12
	jpl i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 8
	jpl i Lp14
	jpl i Lp13
	ldx ,b -126
	lda ,x 7
	sta ,b -120
	lda ,b -122
	sta ,x 6
	copy sx da
	aaa 8
	sta ,b -126
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp15
	jpl i Lp13
	sta ,b -119
	lda ,b -126
	aaa -8
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 8
	jpl i Lp14
	jpl i Lp13
	ldx ,b -126
	lda ,x 7
	sta i Lp16
	add ,b -120
	jpl i Lp17
Lp11:	.word _5ENTR
Lp12:	.word Lr3
Lp13:	.word _5ERET
Lp14:	.word Lr1
Lp15:	.word Lr0
Lp16:	.word Lv1
Lp17:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp18
	.word 3
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	copy sx da
	aaa 8
	sta ,b -126
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp19
	jpl i Lp20
	sta ,b -120
	lda ,b -126
	aaa -8
	sta ,b -126
	lda ,b -120
	ldx ,b -126
	sta ,x 8
	jpl i Lp21
	jpl i Lp20
	ldx ,b -126
	lda ,x 7
	sta i Lp22
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp22
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp19
	jpl i Lp20
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 8
	jpl i Lp21
	jpl i Lp20
	ldx ,b -126
	lda ,x 7
	sta i Lp22
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp22
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 3
	sta i Lp26
	ldx ,b -126
	sta ,x 7
	jpl i Lp27
	jpl i Lp20
	sta ,b -120
	ldx ,b -126
	lda ,x 6
	sta i Lp22
	lda ,x 7
	sta i Lp26
	lda ,b -120
	sta i Lp28
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp22
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp26
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 4
	sta ,b -121
	ldx ,b -126
	sta ,x 7
	jpl i Lp27
	jpl i Lp20
	sta ,b -120
	ldx ,b -126
	lda ,x 6
	sta ,b -122
	jmp Lk5
Lp18:	.word _5INIT
Lp19:	.word Lr0
Lp20:	.word _5ERET
Lp21:	.word Lr1
Lp22:	.word Lv1
Lp23:	.word Lt0
Lp24:	.word _5UTI4
Lp25:	.word Lt1
Lp26:	.word Lv2
Lp27:	.word Lr2
Lp28:	.word Lv3
Lp29:	.word Lt2
Lp30:	.word Lt3
Lp31:	.word Lt4
Lk5:
	lda ,x 7
	sta ,b -121
	lda ,b -120
	aaa 1
	sta i Lp28
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda ,b -122
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda ,b -121
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	lda i Lp26
	ldx ,b -126
	sta ,x 7
	jpl i Lp27
	jpl i Lp20
	sta ,b -120
	ldx ,b -126
	lda ,x 6
	sta i Lp22
	lda ,x 7
	sta i Lp26
	copy sx da
	aaa -10
	sta ,b -126
	lda ,b -120
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp39
	stf ,x 7
	lda i Lp26
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp40
	jpl i Lp20
	sta i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp20
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp40
	jpl i Lp20
	sta i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp34
	jpl i Lp43
Lp32:	.word Lt5
Lp34:	.word _5ERET
Lp35:	.word Lt6
Lp36:	.word Lt7
Lp37:	.word Lt8
Lp39:	.word Lt9
Lp40:	.word Lr4
Lp41:	.word Lt10
Lp42:	.word Lt11
Lp43:	.word _5QUIT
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
Lt7:
	.word 0x4936
Lt8:
	.word 0x4936
Lt9:
	.word 0x4936
Lt10:
	.word 0x4936
Lt11:
	.word 0x4936
