# module LA: ND-100 code for nd100-as, written by plancc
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
Lv5:			# I4
	.word 0x0001
	.word 0xe240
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
	ldd i Lp2
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd i Lp4
	radd st dd
	radd adc sl da
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp4
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp2
	radd st dd
	radd adc sl da
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	rinc dd
	radd adc da
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	sat -1
	copy cm1 dl
	ldd i Lp2
	radd st dd
	radd adc sl da
	std i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	ldd i Lp12
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	ldt Lp14+1
	radd st dd
	radd adc da
	add Lp14
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	copy cm1 ad1 sd dd
	copy adc cm1 sa da
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd Lp17
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 1
	.word 34464
Lp2:	.word Lv1
Lp3:	.word 0
	.word 5
Lp4:	.word Lv2
Lp5:	.word Lv3
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5ERET
Lp9:	.word Lt1
Lp10:	.word Lt2
Lp11:	.word Lt3
Lp12:	.word Lv4
Lp13:	.word Lt4
Lp14:	.word 1
	.word 4464
Lp15:	.word Lt5
Lp16:	.word Lt6
Lp17:	.word 0
	.word 0
Lk0:
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd Lp21
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp23
	std i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	ldd i Lp12
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd i Lp4
	radd st dd
	radd adc sl da
	std ,b -122
	ldd i Lp23
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd ,b -122
	radd st dd
	radd adc sl da
	std i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	ldd i Lp12
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd i Lp23
	radd st dd
	radd adc sl da
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp4
	radd st dd
	radd adc sl da
	std i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	ldd i Lp12
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	rinc dd
	radd adc da
	sat -2
	copy cm1 dl
	std ,b -122
	ldd i Lp4
	radd st dd
	radd adc sl da
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd ,b -122
	radd st dd
	radd adc sl da
	std i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	ldd i Lp12
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp28
	copy sd dt
	copy sa dl
	ldd i Lp28
	radd st dd
	radd adc sl da
	std i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	ldd i Lp30
	std ,x 10
	jmp Lk1
Lp18:	.word Lt7
Lp21:	.word 65535
	.word 65535
Lp22:	.word Lt8
Lp23:	.word Lv5
Lp24:	.word Lt9
Lp25:	.word Lt10
Lp26:	.word Lt11
Lp27:	.word Lt12
Lp28:	.word Lv1
Lp29:	.word Lt13
Lp30:	.word Lv4
Lk1:
	jpl i Lp31
	jpl i Lp32
	jpl i Lp33
Lp31:	.word _5UTI4
Lp32:	.word _5ERET
Lp33:	.word _5QUIT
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
Lt7:
	.word 0x4931
	.word 0x3000
Lt8:
	.word 0x4931
	.word 0x3000
Lt9:
	.word 0x4931
	.word 0x3000
Lt10:
	.word 0x4931
	.word 0x3000
Lt11:
	.word 0x4931
	.word 0x3000
Lt12:
	.word 0x4931
	.word 0x3000
Lt13:
	.word 0x4931
	.word 0x3000
