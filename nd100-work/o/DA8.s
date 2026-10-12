# module DA8: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# BIG
	.space 300
Lv3:			# NEG
	.space 7
Lv4:			# LONG
	.space 100
Lv5:			# S
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.word 0x696a
Lr0:			# HI
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	lda ,b -120
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# LO
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 4
	lda ,b -121
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# BHI
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 4
	lda ,b -120
	jpl i Lp5
Lp4:	.word _5ENTR
Lp5:	.word _5LEAV
Lr3:			# AT
Ll3:
	copy ad1 sl dx
	jpl i Lp6
	.word 5
	ldx ,b -122
	ldt ,b -121
	lbyt
	jpl i Lp7
Lp6:	.word _5ENTR
Lp7:	.word _5LEAV
Lr4:			# MID
Ll4:
	copy ad1 sl dx
	jpl i Lp8
	.word 6
	ldx ,b -122
	ldt ,b -121
	lbyt
	add ,b -118
	jpl i Lp9
Lp8:	.word _5ENTR
Lp9:	.word _5LEAV
Lr5:			# INAT
Ll5:
	copy ad1 sl dx
	jpl i Lp10
	.word 4
	sta ,b -119
	copy sa dx
	ldt ,b -122
	lbyt
	jpl i Lp11
Lp10:	.word _5ENTR
Lp11:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp12
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	lda Lp13
	swap cld sa dd
	ldt Lp14
	ldx ,b -126
	stf ,x 6
	jpl i Lp15
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	saa 3
	copy sa dd
	saa -3
	ldt Lp20
	ldx ,b -126
	stf ,x 6
	jpl i Lp21
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	saa 3
	copy sa dd
	saa -3
	ldt Lp20
	ldx ,b -126
	stf ,x 6
	jpl i Lp15
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	lda Lp24
	swap cld sa dd
	ldt Lp25
	ldx ,b -126
	stf ,x 6
	jpl i Lp26
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp34
	jpl i Lp35
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 9
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	jpl i Lp39
	jpl i Lp35
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp34
	jpl i Lp35
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 9
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda Lp31
	sta ,x 10
	jpl i Lp32
	jpl i Lp35
	sta i Lp17
	saa 1
	ldx ,b -126
	jmp Lk6
Lp12:	.word _5INIT
Lp13:	.word 299
Lp14:	.word Lv2
Lp15:	.word Lr0
Lp16:	.word _5ERET
Lp17:	.word Lv1
Lp18:	.word Lt0
Lp19:	.word _5UTI4
Lp20:	.word Lv3+3
Lp21:	.word Lr1
Lp22:	.word Lt1
Lp23:	.word Lt2
Lp24:	.word 199
Lp25:	.word Lv4
Lp26:	.word Lr2
Lp27:	.word Lt3
Lp28:	.word Lv5
Lp29:	.word Lr3
Lp30:	.word Lt4
Lp31:	.word 1000
Lp32:	.word Lr4
Lk6:
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	saa 9
	swap cld sa dd
	ldt Lp28
	ldx ,b -126
	stf ,x 6
	saa 4
	jpl i Lp36
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 4
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	jpl i Lp29
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp16
	jpl i Lp41
Lp33:	.word Lt5
Lp34:	.word _5UTI4
Lp35:	.word _5ERET
Lp36:	.word Lr5
Lp37:	.word Lt6
Lp38:	.word Lt7
Lp39:	.word Lr3
Lp40:	.word Lt8
Lp41:	.word _5QUIT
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
	.word 0x6865
	.word 0x6c6c
	.word 0x6f00
Lt8:
	.word 0x4936
