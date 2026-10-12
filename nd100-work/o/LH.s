# module LH: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A4
	.space 2
Lv2:			# B4
	.space 2
Lv3:			# C4
	.space 2
Lv4:			# D4
	.space 2
Lv5:			# V
	.space 1
Lv6:			# W
	.space 1
Lv7:			# P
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
	ldd Lp1
	std i Lp2
	ldd Lp3
	std i Lp4
	ldd Lp5
	std i Lp6
	ldd i Lp2
	rinc dd
	radd adc da
	std ,b -122
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp7
	jpl i Lp8
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	ldd i Lp4
	rinc dd
	radd adc da
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp7
	jpl i Lp8
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	ldd i Lp2
	rinc dd
	radd adc da
	std ,b -122
	ldd i Lp4
	rinc dd
	radd adc da
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp7
	jpl i Lp8
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp7
	jpl i Lp8
	copy sd dt
	copy sa dl
	ldd i Lp6
	radd st dd
	radd adc sl da
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp7
	jpl i Lp8
	copy sd dt
	copy sa dl
	ldd i Lp6
	radd st dd
	radd adc sl da
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 1
	.word 34464
Lp2:	.word Lv1
Lp3:	.word 0
	.word 7
Lp4:	.word Lv2
Lp5:	.word 0
	.word 9
Lp6:	.word Lv4
Lp7:	.word _5IMU
Lp8:	.word _5ERET
Lp9:	.word Lv3
Lp10:	.word Lt0
Lp11:	.word _5UTI4
Lp12:	.word Lt1
Lp13:	.word Lt2
Lp14:	.word Lt3
Lp15:	.word Lt4
Lk0:
	jpl i Lp11
	jpl i Lp8
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp18
	jpl i Lp8
	std ,b -122
	ldd i Lp6
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp7
	jpl i Lp8
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	ldd i Lp6
	ldx ,b -126
	std ,x 6
	ldd i Lp4
	jpl i Lp7
	jpl i Lp8
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp2
	radd st dd
	radd adc sl da
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp6
	radd st dd
	radd adc sl da
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp22
	jpl i Lp8
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp7
	jpl i Lp8
	std ,b -122
	ldd i Lp6
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp18
	jpl i Lp8
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	ldd i Lp2
	ldx ,b -126
	std ,x 6
	ldd Lp25
	jpl i Lp7
	jpl i Lp8
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	ldd i Lp27
	ldx ,b -126
	std ,x 6
	ldd Lp28
	jpl i Lp18
	jpl i Lp32
	std i Lp29
	saa 1
	jmp Lk1
Lp17:	.word _5ERET
Lp18:	.word _5IDV
Lp20:	.word Lt5
Lp21:	.word Lt6
Lp22:	.word _5IMOD
Lp23:	.word Lt7
Lp24:	.word Lt8
Lp25:	.word 0
	.word 3
Lp26:	.word Lt9
Lp27:	.word Lv2
Lp28:	.word 0
	.word 100
Lp29:	.word Lv3
Lk1:
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	ldd i Lp29
	std ,x 10
	jpl i Lp31
	jpl i Lp17
	ldd i Lp33
	ldx ,b -126
	std ,x 6
	ldd i Lp33
	jpl i Lp34
	jpl i Lp17
	std i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	ldd i Lp29
	std ,x 10
	jpl i Lp31
	jpl i Lp17
	ldd Lp36
	std i Lp27
	ldx ,b -126
	std ,x 6
	ldd i Lp33
	jpl i Lp18
	jpl i Lp17
	std i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	ldd i Lp29
	std ,x 10
	jpl i Lp31
	jpl i Lp17
	ldd i Lp27
	ldx ,b -126
	std ,x 6
	ldd i Lp33
	jpl i Lp22
	jpl i Lp17
	std i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	ldd i Lp29
	std ,x 10
	jpl i Lp31
	jpl i Lp17
	ldd Lp41
	ldx ,b -126
	std ,x 6
	ldd i Lp33
	jpl i Lp18
	jpl i Lp17
	std i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	ldd i Lp29
	std ,x 10
	jpl i Lp31
	jpl i Lp17
	ldd i Lp33
	copy cm1 ad1 sd dd
	copy adc cm1 sa da
	std ,b -122
	ldd i Lp27
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp18
	jpl i Lp17
	std i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	ldd i Lp29
	std ,x 10
	jpl i Lp31
	jpl i Lp17
	jpl i Lp44
Lp30:	.word Lt10
Lp31:	.word _5UTI4
Lp32:	.word _5ERET
Lp33:	.word Lv1
Lp34:	.word _5IMU
Lp35:	.word Lt11
Lp36:	.word 0
	.word 0
Lp38:	.word Lt12
Lp40:	.word Lt13
Lp41:	.word 0
	.word 0
Lp42:	.word Lt14
Lp43:	.word Lt15
Lp44:	.word _5QUIT
Lt0:
	.word 0x4931
	.word 0x3100
Lt1:
	.word 0x4931
	.word 0x3100
Lt2:
	.word 0x4931
	.word 0x3100
Lt3:
	.word 0x4931
	.word 0x3100
Lt4:
	.word 0x4931
	.word 0x3100
Lt5:
	.word 0x4931
	.word 0x3100
Lt6:
	.word 0x4931
	.word 0x3100
Lt7:
	.word 0x4931
	.word 0x3100
Lt8:
	.word 0x4931
	.word 0x3100
Lt9:
	.word 0x4931
	.word 0x3100
Lt10:
	.word 0x4931
	.word 0x3100
Lt11:
	.word 0x4931
	.word 0x3100
Lt12:
	.word 0x4931
	.word 0x3100
Lt13:
	.word 0x4931
	.word 0x3100
Lt14:
	.word 0x4931
	.word 0x3100
Lt15:
	.word 0x4931
	.word 0x3100
