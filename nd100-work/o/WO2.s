# module WO2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# M
	.space 1
Lv3:			# Y
	.space 1
Lv4:			# I
	.space 1
Lv5:			# B
	.space 1
Lv6:			# IA
	.space 5
Lv7:			# BS
	.word 0x6162
	.word 0x6364
	.word 0x6566
Lr0:			# PUT
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	lda ,b -121
	and Lp1
	sta ,b -120
	add ,b -122
	sta i Lp2
	jpl i Lp3
Lp0:	.word _5ENTR
Lp1:	.word 127
Lp2:	.word Lv3
Lp3:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp4
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	lda Lp5
	sta i Lp6
	lda Lp7
	sta i Lp8
	saa 2
	sta i Lp9
	saa 77
	sax 2
	sta ,x i Lp10
	lda i Lp6
	and Lp11
	sta i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp12
	swap cld sa dd
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda i Lp12
	and Lp16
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
	jpl i Lp14
	jpl i Lp15
	lda i Lp6
	ldx i Lp9
	and ,x i Lp10
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	ldx i Lp9
	lda ,x i Lp10
	and i Lp8
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	ldx i Lp9
	ldt Lp21
	lbyt
	and Lp22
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
	jpl i Lp14
	jpl i Lp15
	saa 3
	ldx ,b -126
	sta ,x 6
	lda Lp24
	sta ,x 7
	jpl i Lp25
	jpl i Lp15
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp17
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	jpl i Lp27
Lp4:	.word _5INIT
Lp5:	.word 1234
Lp6:	.word Lv1
Lp7:	.word 255
Lp8:	.word Lv2
Lp9:	.word Lv4
Lp10:	.word Lv6
Lp11:	.word 127
Lp12:	.word Lv5
Lp13:	.word Lt0
Lp14:	.word _5UTI4
Lp15:	.word _5ERET
Lp16:	.word 15
Lp17:	.word Lv3
Lp18:	.word Lt1
Lp19:	.word Lt2
Lp20:	.word Lt3
Lp21:	.word Lv7
Lp22:	.word 95
Lp23:	.word Lt4
Lp24:	.word 300
Lp25:	.word Lr0
Lp26:	.word Lt5
Lp27:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
Lt5:
	.word 0x4937
