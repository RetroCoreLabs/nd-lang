# module LF: ND-100 code for nd100-as, written by plancc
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
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	ldd Lp1
	std i Lp2
	ldd Lp3
	std i Lp4
	ldd i Lp2
	ldt Lp5+1
	radd st dd
	radd adc da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd i Lp2
	ldt Lp10+1
	radd st dd
	radd adc da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd i Lp2
	ldt Lp12+1
	radd st dd
	radd adc da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd i Lp2
	ldt Lp14+1
	radd st dd
	radd adc da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd i Lp2
	ldt Lp16+1
	radd st dd
	radd adc da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd i Lp2
	ldt Lp18+1
	radd st dd
	radd adc da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd i Lp2
	ldt Lp20+1
	radd st dd
	radd adc da
	add Lp20
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	sat -5
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 1
	.word 34464
Lp2:	.word Lv1
Lp3:	.word 0
	.word 7
Lp4:	.word Lv2
Lp5:	.word 0
	.word 5
Lp6:	.word Lv3
Lp7:	.word Lt0
Lp8:	.word _5UTI4
Lp9:	.word _5ERET
Lp10:	.word 0
	.word 127
Lp11:	.word Lt1
Lp12:	.word 0
	.word 128
Lp13:	.word Lt2
Lp14:	.word 0
	.word 300
Lp15:	.word Lt3
Lp16:	.word 0
	.word 32768
Lp17:	.word Lt4
Lp18:	.word 0
	.word 65535
Lp19:	.word Lt5
Lp20:	.word 1
	.word 0
Lp21:	.word Lt6
Lk0:
	copy cm1 dl
	ldd i Lp2
	radd st dd
	radd adc sl da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd Lp25
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp2
	radd st dd
	radd adc sl da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd Lp27
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp2
	radd st dd
	radd adc sl da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd Lp29
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp2
	radd st dd
	radd adc sl da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd Lp31
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp2
	radd st dd
	radd adc sl da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	sat 5
	copy dl
	ldd i Lp2
	radd st dd
	radd adc sl da
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	ldd Lp34
	copy sd dt
	copy sa dl
	ldd i Lp35
	radd st dd
	radd adc sl da
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	ldd i Lp35
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd Lp38
	radd st dd
	radd adc sl da
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	jmp Lk1
Lp22:	.word Lt7
Lp23:	.word _5UTI4
Lp24:	.word _5ERET
Lp25:	.word 0
	.word 128
Lp26:	.word Lt8
Lp27:	.word 0
	.word 129
Lp28:	.word Lt9
Lp29:	.word 0
	.word 300
Lp30:	.word Lt10
Lp31:	.word 1
	.word 4464
Lp32:	.word Lt11
Lp33:	.word Lt12
Lp34:	.word 1
	.word 4464
Lp35:	.word Lv1
Lp36:	.word Lv3
Lp37:	.word Lt13
Lp38:	.word 0
	.word 5
Lk1:
	swap cld sa dd
	ldt Lp39
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	ldd i Lp35
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd Lp42
	radd st dd
	radd adc sl da
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	ldd i Lp35
	ldt Lp44+1
	radd st dd
	radd adc da
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp45
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	sat 1
	copy dl
	ldd i Lp35
	radd st dd
	radd adc sl da
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp46
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	ldd i Lp35
	copy cm1 ad1 sd dd
	copy adc cm1 sa da
	copy sd dt
	copy sa dl
	ldd i Lp47
	radd st dd
	radd adc sl da
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp48
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	ldd i Lp47
	copy cm1 ad1 sd dd
	copy adc cm1 sa da
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp35
	radd st dd
	radd adc sl da
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp23
	jpl i Lp24
	jpl i Lp50
Lp39:	.word Lt14
Lp42:	.word 1
	.word 4464
Lp43:	.word Lt15
Lp44:	.word 0
	.word 2
Lp45:	.word Lt16
Lp46:	.word Lt17
Lp47:	.word Lv2
Lp48:	.word Lt18
Lp49:	.word Lt19
Lp50:	.word _5QUIT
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
Lt16:
	.word 0x4931
	.word 0x3100
Lt17:
	.word 0x4931
	.word 0x3100
Lt18:
	.word 0x4931
	.word 0x3100
Lt19:
	.word 0x4931
	.word 0x3100
