# module LN: ND-100 code for nd100-as, written by plancc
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
Lv8:			# E4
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
	std i Lp3
	ldd i Lp2
	rinc dd
	radd adc da
	std i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	ldd i Lp4
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd Lp8
	std i Lp2
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd i Lp3
	radd st dd
	radd adc sl da
	std i Lp4
	rinc dd
	radd adc da
	std i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	ldd i Lp10
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd i Lp2
	std i Lp4
	std i Lp10
	ldd i Lp4
	copy sd dt
	copy sa dl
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
	jpl i Lp6
	jpl i Lp7
	ldd i Lp2
	std i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp3
	radd st dd
	radd adc sl da
	std i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	ldd i Lp12
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd i Lp2
	std i Lp4
	ldd i Lp3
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
	ldt Lp15
	stf ,x 7
	ldd i Lp12
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd i Lp2
	std i Lp4
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp3
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 1
	.word 34464
Lp2:	.word Lv1
Lp3:	.word Lv2
Lp4:	.word Lv3
Lp5:	.word Lt0
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word 0
	.word 5
Lp9:	.word Lt1
Lp10:	.word Lv4
Lp11:	.word Lt2
Lp12:	.word Lv8
Lp13:	.word Lt3
Lp14:	.word Lt4
Lp15:	.word Lt5
Lk0:
	radd st dd
	radd adc sl da
	std i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	ldd i Lp12
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd i Lp2
	std i Lp4
	ldd i Lp3
	copy sd dt
	copy sa dl
	ldd i Lp4
	skp dl gre sa
	jmp Ll6
	skp da ueq sl
	skp dt mlst sd
	jmp Ll1
Ll6:
	saa 1
	sta i Lp20
Ll1:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd i Lp2
	std i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp3
	skp dl gre sa
	jmp Ll7
	skp da ueq sl
	skp dt mlst sd
	jmp Ll3
Ll7:
	saa 1
	sta i Lp20
Ll3:
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd i Lp3
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp dl gre sa
	jmp Ll8
	skp da ueq sl
	skp dt mlst sd
	jmp Ll5
Ll8:
	ldd Lp25
	std i Lp4
	jmp Ll4
Ll5:
	ldd Lp27
	std i Lp4
Ll4:
	ldd i Lp4
	rinc dd
	radd adc da
	std i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	ldd i Lp10
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd i Lp3
	radd st dd
	radd adc sl da
	std i Lp4
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd i Lp3
	radd st dd
	radd adc sl da
	std i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	ldd i Lp10
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd i Lp30
	std i Lp31
	ldd i Lp32
	ldx ,b -126
	std ,x 6
	ldd i Lp31
	jpl i Lp33
	jpl i Lp18
	std i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp35
	jmp Lk1
Lp16:	.word Lt6
Lp18:	.word _5ERET
Lp20:	.word Lv5
Lp21:	.word Lt7
Lp23:	.word Lt8
Lp25:	.word 0
	.word 6
Lp27:	.word 0
	.word 7
Lp28:	.word Lt9
Lp29:	.word Lt10
Lp30:	.word Lv1
Lp31:	.word Lv3
Lp32:	.word Lv2
Lp33:	.word _5IMU
Lp34:	.word Lv8
Lp35:	.word Lt11
Lk1:
	stf ,x 7
	ldd i Lp34
	std ,x 10
	jpl i Lp36
	jpl i Lp18
	ldd i Lp30
	std i Lp31
	ldx ,b -126
	std ,x 6
	ldd i Lp32
	jpl i Lp33
	jpl i Lp18
	std i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp39
	stf ,x 7
	ldd i Lp34
	std ,x 10
	jpl i Lp36
	jpl i Lp18
	ldd i Lp30
	std i Lp31
	copy sd da
	sta i Lp20
	ldd i Lp31
	rinc dd
	radd adc da
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp36
	jpl i Lp18
	saa 3
	sta i Lp20
	.word 0154760
	std i Lp30
	lda i Lp20
	aaa 1
	sta i Lp42
	ldd i Lp30
	rinc dd
	radd adc da
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp36
	jpl i Lp18
	ldd i Lp30
	std i Lp31
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp44
	stf ,x 7
	ldd i Lp31
	std ,x 10
	jpl i Lp36
	jpl i Lp18
	ldd i Lp30
	std i Lp31
	copy cm1 ad1 sd dd
	copy adc cm1 sa da
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp45
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp36
	jpl i Lp18
	ldd Lp46
	std i Lp30
	ldd Lp47
	std i Lp32
	ldd i Lp30
	std i Lp31
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp48
	stf ,x 7
	ldd i Lp31
	std ,x 10
	jpl i Lp36
	jpl i Lp18
	jpl i Lp49
Lp36:	.word _5UTI4
Lp39:	.word Lt12
Lp40:	.word Lv4
Lp41:	.word Lt13
Lp42:	.word Lv6
Lp43:	.word Lt14
Lp44:	.word Lt15
Lp45:	.word Lt16
Lp46:	.word 0
	.word 0
Lp47:	.word 0
	.word 0
Lp48:	.word Lt17
Lp49:	.word _5QUIT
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
	.word 0x4934
Lt8:
	.word 0x4934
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
