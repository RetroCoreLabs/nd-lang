# module ELC: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# SA
	.word 0x4142
	.word 0x4344
	.word 0x4546
	.word 0x4748
	.word 0x494a
	.word 0x4b4c
	.word 0x4d4e
	.word 0x4f50
	.word 0x5152
	.word 0x5354
	.word 0x5556
	.word 0x5758
	.word 0x595a
	.word 0x6162
	.word 0x6364
Lv2:			# SB
	.word 0x4142
	.word 0x4344
	.word 0x4546
	.word 0x4748
	.word 0x494a
	.word 0x4b4c
	.word 0x4d4e
	.word 0x4f50
	.word 0x5152
	.word 0x5354
	.word 0x5556
	.word 0x5758
	.word 0x595a
	.word 0x6162
	.word 0x6364
Lv3:			# IA
	.space 20
Lv4:			# IB
	.space 20
Lv5:			# I
	.space 1
Lv6:			# J
	.space 1
Lv7:			# K
	.space 1
Lv8:			# X
	.space 1
Lv9:			# R
	.space 1
Lr0:			# LX
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	saa 3
	sta ,b -120
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	lda ,b -120
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	saa 1
	ldx ,b -120
	sta ,x i Lp4
	copy sx da
	aaa 5
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	saa 65
	ldx ,b -122
	ldt Lp6
	sbyt
	copy sx da
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	ldx ,b -120
	lda ,x i Lp4
	sta ,b -119
	copy sx da
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	saa 2
	ldx ,b -122
	sta ,x i Lp10
	copy sx da
	sha 1
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	ldx ,b -120
	aax 1
	saa 7
	sta ,x i Lp4
	lda ,b -120
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	lda ,b -119
	add i Lp8
	jpl i Lp13
Lp0:	.word _5ENTR
Lp1:	.word Lt0
Lp2:	.word _5UTI4
Lp3:	.word _5ERET
Lp4:	.word Lv3
Lp5:	.word Lt1
Lp6:	.word Lv2
Lp7:	.word Lt2
Lp8:	.word Lv9
Lp9:	.word Lt3
Lp10:	.word Lv4
Lp11:	.word Lt4
Lp12:	.word Lt5
Lp13:	.word _5LEAV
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
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp14
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp15
Ll3:
	lda i Lp15
	mpy Lp16
	ldx i Lp15
	sta ,x i Lp17
	copy sx da
	mpy Lp18
	sta ,b -122
	saa 60
	sub ,b -122
	ldx i Lp15
	sta ,x i Lp19
	copy ad1 sx da
	sta i Lp15
	sat 19
	skp dx eql st
	jmp Ll3
Ll4:
Ll1:
Ll2:
	saa 2
	sta i Lp15
	saa 3
	sta i Lp20
	saa 4
	sta i Lp21
	saa 70
	sta i Lp22
	stz i Lp23
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp24
	jpl i Lp25
	sta i Lp23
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
	jpl i Lp27
	jpl i Lp25
	jpl i Lp28
Lp14:	.word _5INIT
Lp15:	.word Lv5
Lp16:	.word 3
Lp17:	.word Lv3
Lp18:	.word 3
Lp19:	.word Lv4
Lp20:	.word Lv6
Lp21:	.word Lv7
Lp22:	.word Lv8
Lp23:	.word Lv9
Lp24:	.word Lr0
Lp25:	.word _5ERET
Lp26:	.word Lt6
Lp27:	.word _5UTI4
Lp28:	.word _5QUIT
Lt6:
	.word 0x4934
