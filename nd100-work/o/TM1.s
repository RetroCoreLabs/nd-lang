# module TM1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# B6
	.space 3
Lv2:			# B3
	.space 2
Lv3:			# B8
	.space 4
Lv4:			# SRC
	.word 0x7778
	.word 0x797a
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 5
	swap cld sa dd
	ldt Lp1
	ldx ,b -126
	stf ,x 6
	saa 5
	swap cld sa dd
	ldt Lp2
	stf ,x 9
	ldd Lp3
	jpl i Lp4
	jpl i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	saa 5
	swap cld sa dd
	ldt Lp2
	stf ,x 10
	jpl i Lp7
	jpl i Lp5
	saa 1
	swap cld sa dd
	ldt Lp8
	ldx ,b -126
	stf ,x 6
	saa 5
	swap cld sa dd
	ldt Lp2
	stf ,x 9
	ldd Lp9
	jpl i Lp4
	jpl i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	saa 5
	swap cld sa dd
	ldt Lp2
	stf ,x 10
	jpl i Lp25
	jpl i Lp23
	saa 7
	swap cld sa dd
	ldt Lp11
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt Lp12
	stf ,x 9
	ldd Lp13
	jpl i Lp22
	jpl i Lp23
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	saa 2
	swap cld sa dd
	ldt Lp12
	stf ,x 10
	jpl i Lp25
	jpl i Lp23
	saa 7
	swap cld sa dd
	ldt Lp15
	ldx ,b -126
	stf ,x 6
	saa 7
	swap cld sa dd
	ldt Lp16
	stf ,x 9
	ldd Lp17
	jpl i Lp22
	jpl i Lp23
	saa 3
	swap cld sa dd
	ldt Lp18
	ldx ,b -126
	stf ,x 6
	saa 7
	swap cld sa dd
	ldt Lp16
	stf ,x 9
	ldd Lp19
	jpl i Lp22
	jpl i Lp23
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	saa 7
	swap cld sa dd
	ldt Lp16
	stf ,x 10
	jpl i Lp25
	jpl i Lp23
	saa 5
	swap cld sa dd
	ldt Lp2
	ldx ,b -126
	stf ,x 6
	saa 2
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lt0
Lp2:	.word Lv1
Lp3:	.word 1
	.word 1
Lp4:	.word _5MOVE
Lp5:	.word _5ERET
Lp6:	.word Lt1
Lp7:	.word _5UTBY
Lp8:	.word Lt2
Lp9:	.word 1
	.word 1
Lp10:	.word Lt3
Lp11:	.word Lt4
Lp12:	.word Lv2
Lp13:	.word 1
	.word 1
Lp14:	.word Lt5
Lp15:	.word Lt6
Lp16:	.word Lv3
Lp17:	.word 1
	.word 1
Lp18:	.word Lv4
Lp19:	.word 1
	.word 1
Lp20:	.word Lt7
Lk0:
	swap cld sa dd
	ldt Lp12
	stf ,x 9
	ldd Lp21
	jpl i Lp4
	jpl i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	saa 2
	swap cld sa dd
	ldt Lp12
	stf ,x 10
	jpl i Lp7
	jpl i Lp5
	jpl i Lp26
Lp21:	.word 1
	.word 1
Lp22:	.word _5MOVE
Lp23:	.word _5ERET
Lp24:	.word Lt8
Lp25:	.word _5UTBY
Lp26:	.word _5QUIT
Lt0:
	.word 0x6162
	.word 0x6364
	.word 0x6566
Lt1:
	.word 0x4100
Lt2:
	.word 0x4142
Lt3:
	.word 0x4100
Lt4:
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
Lt5:
	.word 0x4100
Lt6:
	.word 0x3132
	.word 0x3334
	.word 0x3536
	.word 0x3738
Lt7:
	.word 0x4100
Lt8:
	.word 0x4100
