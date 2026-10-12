# module ELA: ND-100 code for nd100-as, written by plancc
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
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp1
Ll2:
	lda i Lp1
	mpy Lp2
	ldx i Lp1
	sta ,x i Lp3
	copy sx da
	mpy Lp4
	sta ,b -122
	saa 60
	sub ,b -122
	ldx i Lp1
	sta ,x i Lp5
	copy ad1 sx da
	sta i Lp1
	sat 19
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	saa 2
	sta i Lp1
	saa 3
	sta i Lp6
	saa 4
	sta i Lp7
	saa 70
	sta i Lp8
	stz i Lp9
	.word 0154760
	ldx i Lp1
	ldt Lp10
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	rdiv st
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp1
	add i Lp6
	sta ,b -122
	lda i Lp8
	.word 0154760
	ldx ,b -122
	ldt Lp10
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	rdiv st
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp17
	jpl i Lp18
	saa 100
	swap cld sa dd
	ldx i Lp1
	ldt Lp10
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	rdiv st
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp17
	jpl i Lp18
	ldx i Lp1
	aax -1
	lda i Lp8
	.word 0154760
	ldt Lp10
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	rdiv st
	copy sd da
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv5
Lp2:	.word 3
Lp3:	.word Lv3
Lp4:	.word 3
Lp5:	.word Lv4
Lp6:	.word Lv6
Lp7:	.word Lv7
Lp8:	.word Lv8
Lp9:	.word Lv9
Lp10:	.word Lv2
Lp11:	.word Lt0
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp14:	.word Lt1
Lp15:	.word Lt2
Lp16:	.word Lt3
Lk0:
	jpl i Lp12
	jpl i Lp13
	ldx i Lp7
	aax 1
	lda i Lp8
	.word 0154760
	ldt Lp19
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	rdiv st
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp8
	aaa 1
	sta ,b -122
	lda i Lp1
	add i Lp6
	sta ,b -121
	lda ,b -122
	.word 0154760
	ldx ,b -121
	ldt Lp10
	sta ,b -121
	lbyt
	copy sa dt
	lda ,b -121
	rdiv st
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	jpl i Lp22
Lp17:	.word _5UTI4
Lp18:	.word _5ERET
Lp19:	.word Lv1
Lp20:	.word Lt4
Lp21:	.word Lt5
Lp22:	.word _5QUIT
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
