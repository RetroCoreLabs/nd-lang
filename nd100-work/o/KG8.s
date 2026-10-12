# module KG8: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# L4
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
	saa 1
	sta i Lp1
	ldd Lp2
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp7
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp9
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp11
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp13
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp15
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	ldd Lp17
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	ldd Lp19
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	ldd Lp21
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 0
	.word 2
Lp3:	.word Lv3
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word 0
	.word 7
Lp8:	.word Lt1
Lp9:	.word 0
	.word 5
Lp10:	.word Lt2
Lp11:	.word 65535
	.word 65529
Lp12:	.word Lt3
Lp13:	.word 65535
	.word 65529
Lp14:	.word Lt4
Lp15:	.word 0
	.word 4
Lp16:	.word Lt5
Lp17:	.word 0
	.word 10
Lp18:	.word Lt6
Lp19:	.word 0
	.word 16
Lp20:	.word Lt7
Lp21:	.word 1
	.word 0
Lp22:	.word Lt8
Lk0:
	jpl i Lp5
	jpl i Lp6
	ldd Lp25
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jmp Ll1
	saa 1
	sta i Lp28
	jmp Ll0
Ll1:
	saa 2
	sta i Lp28
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 3
	sta i Lp28
Ll3:
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jpl i Lp32
Lp23:	.word _5UTI4
Lp24:	.word _5ERET
Lp25:	.word 65535
	.word 65535
Lp26:	.word Lt9
Lp28:	.word Lv2
Lp30:	.word Lt10
Lp31:	.word Lt11
Lp32:	.word _5QUIT
Lt0:
	.word 0x4931
	.word 0x3200
Lt1:
	.word 0x4931
	.word 0x3200
Lt2:
	.word 0x4931
	.word 0x3200
Lt3:
	.word 0x4931
	.word 0x3200
Lt4:
	.word 0x4931
	.word 0x3200
Lt5:
	.word 0x4931
	.word 0x3200
Lt6:
	.word 0x4931
	.word 0x3200
Lt7:
	.word 0x4931
	.word 0x3200
Lt8:
	.word 0x4931
	.word 0x3200
Lt9:
	.word 0x4931
	.word 0x3200
Lt10:
	.word 0x4931
	.word 0x3200
Lt11:
	.word 0x4931
	.word 0x3200
