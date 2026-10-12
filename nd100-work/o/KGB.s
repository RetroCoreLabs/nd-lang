# module KGB: ND-100 code for nd100-as, written by plancc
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
	jpl i Lp5
	jpl i Lp6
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
	jpl i Lp5
	jpl i Lp6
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
	jpl i Lp5
	jpl i Lp6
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
	.word 0
Lp3:	.word Lv3
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word 0
	.word 0
Lp8:	.word Lt1
Lp9:	.word 0
	.word 0
Lp10:	.word Lt2
Lp11:	.word 0
	.word 0
Lp12:	.word Lt3
Lp13:	.word 0
	.word 0
Lp14:	.word Lt4
Lp15:	.word 0
	.word 0
Lp16:	.word Lt5
Lp17:	.word 0
	.word 1
Lp18:	.word Lt6
Lp19:	.word 0
	.word 2
Lp20:	.word Lt7
Lp21:	.word 0
	.word 1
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
	ldd Lp27
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp29
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp31
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp33
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp35
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp37
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp39
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	ldd i Lp41
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	ldd Lp42
	std i Lp41
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	ldd i Lp41
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	jpl i Lp44
Lp23:	.word _5UTI4
Lp24:	.word _5ERET
Lp25:	.word 0
	.word 0
Lp26:	.word Lt9
Lp27:	.word 0
	.word 1
Lp28:	.word Lt10
Lp29:	.word 0
	.word 2
Lp30:	.word Lt11
Lp31:	.word 0
	.word 1
Lp32:	.word Lt12
Lp33:	.word 32768
	.word 0
Lp34:	.word Lt13
Lp35:	.word 0
	.word 1
Lp36:	.word Lt14
Lp37:	.word 0
	.word 0
Lp38:	.word Lt15
Lp39:	.word 0
	.word 0
Lp40:	.word Lt16
Lp41:	.word Lv3
Lp42:	.word 0
	.word 1
Lp43:	.word Lt17
Lp44:	.word _5QUIT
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
Lt12:
	.word 0x4931
	.word 0x3200
Lt13:
	.word 0x4931
	.word 0x3200
Lt14:
	.word 0x4931
	.word 0x3200
Lt15:
	.word 0x4931
	.word 0x3200
Lt16:
	.word 0x4931
	.word 0x3200
Lt17:
	.word 0x4931
	.word 0x3200
