# module LC: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A4
	.space 2
Lv2:			# B4
	.space 2
Lv3:			# C4
	.space 2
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
	ldd Lp1
	std i Lp2
	ldd Lp3
	std i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp5
	jpl i Lp6
	std i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	ldd i Lp7
	std ,x 10
	jpl i Lp9
	jpl i Lp6
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp10
	jpl i Lp6
	std i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	ldd i Lp7
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp12
	jpl i Lp23
	std i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	ldd i Lp7
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	ldd Lp14
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp5
	jpl i Lp23
	std i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	ldd i Lp7
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	ldd Lp16
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp10
	jpl i Lp23
	std i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	ldd i Lp7
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	ldd Lp18
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp5
	jpl i Lp23
	std i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	ldd i Lp7
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	ldd Lp20
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp10
	jpl i Lp23
	std i Lp7
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 1
	.word 34464
Lp2:	.word Lv1
Lp3:	.word 0
	.word 7
Lp4:	.word Lv2
Lp5:	.word _5IMU
Lp6:	.word _5ERET
Lp7:	.word Lv3
Lp8:	.word Lt0
Lp9:	.word _5UTI4
Lp10:	.word _5IDV
Lp11:	.word Lt1
Lp12:	.word _5IMOD
Lp13:	.word Lt2
Lp14:	.word 0
	.word 3
Lp15:	.word Lt3
Lp16:	.word 0
	.word 3
Lp17:	.word Lt4
Lp18:	.word 0
	.word 2
Lp19:	.word Lt5
Lp20:	.word 0
	.word 0
Lk0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	ldd i Lp7
	std ,x 10
	jpl i Lp9
	jpl i Lp6
	jpl i Lp24
Lp21:	.word Lt6
Lp22:	.word _5UTI4
Lp23:	.word _5ERET
Lp24:	.word _5QUIT
Lt0:
	.word 0x4931
	.word 0x3000
Lt1:
	.word 0x4931
	.word 0x3000
Lt2:
	.word 0x4931
	.word 0x3000
Lt3:
	.word 0x4931
	.word 0x3000
Lt4:
	.word 0x4931
	.word 0x3000
Lt5:
	.word 0x4931
	.word 0x3000
Lt6:
	.word 0x4931
	.word 0x3000
