# module LJ: ND-100 code for nd100-as, written by plancc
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
Lv8:			# U
	.space 1
Lv9:			# R4
	.space 2
Lv10:			# S4
	.space 2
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
	lda Lp1
	sta i Lp2
	ldd Lp3
	std i Lp4
	lda Lp5
	sta i Lp6
	ldd i Lp4
	copy sd da
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp2
	aaa 1
	.word 0154760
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
	jpl i Lp10
	jpl i Lp11
	lda i Lp2
	sha 1
	.word 0154760
	copy sd dt
	copy sa dl
	ldd i Lp4
	radd st dd
	radd adc sl da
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
	jpl i Lp10
	jpl i Lp11
	lda i Lp2
	sha 1
	.word 0154760
	copy sd dt
	copy sa dl
	ldd i Lp4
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
	jpl i Lp10
	jpl i Lp11
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp4
	radd st dd
	radd adc sl da
	copy sd da
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	ldd i Lp4
	copy sd da
	aaa 1
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp2
	.word 0154760
	std ,b -122
	ldd i Lp4
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd ,b -122
	radd st dd
	radd adc sl da
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 65236
Lp2:	.word Lv6
Lp3:	.word 1
	.word 4464
Lp4:	.word Lv1
Lp5:	.word 60000
Lp6:	.word Lv8
Lp7:	.word Lv5
Lp8:	.word Lt0
Lp9:	.word Lv3
Lp10:	.word _5UTI4
Lp11:	.word _5ERET
Lp12:	.word Lt1
Lp13:	.word Lt2
Lp14:	.word Lt3
Lp15:	.word Lt4
Lp16:	.word Lt5
Lk0:
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp2
	.word 0154760
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp4
	radd st dd
	radd adc sl da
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
	jpl i Lp10
	jpl i Lp11
	lda i Lp6
	swap cld sa dd
	std ,b -122
	ldd i Lp4
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd ,b -122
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
	jpl i Lp10
	jpl i Lp11
	lda i Lp2
	.word 0154760
	ldx ,b -126
	std ,x 6
	ldd i Lp4
	jpl i Lp22
	jpl i Lp11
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
	jpl i Lp10
	jpl i Lp11
	lda i Lp2
	.word 0154760
	std ,b -122
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp22
	jpl i Lp11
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
	jpl i Lp10
	jpl i Lp11
	lda i Lp2
	.word 0154760
	ldx ,b -126
	std ,x 6
	ldd i Lp4
	jpl i Lp25
	jpl i Lp11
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
	jpl i Lp10
	jpl i Lp11
	lda i Lp2
	.word 0154760
	std ,b -122
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp25
	jpl i Lp11
	std i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	ldd i Lp27
	std ,x 10
	jmp Lk1
Lp17:	.word Lt6
Lp20:	.word Lt7
Lp21:	.word Lt8
Lp22:	.word _5IMU
Lp23:	.word Lt9
Lp24:	.word Lt10
Lp25:	.word _5IDV
Lp26:	.word Lt11
Lp27:	.word Lv3
Lp28:	.word Lt12
Lk1:
	jpl i Lp29
	jpl i Lp30
	lda i Lp31
	sta i Lp32
	.word 0154760
	std i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	ldd i Lp27
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	lda i Lp34
	radd sa da
	swap cld sa dd
	std i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	ldd i Lp27
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	lda i Lp31
	add i Lp34
	.word 0154760
	std i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	ldd i Lp27
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	lda i Lp31
	.word 0154760
	std ,b -122
	ldd i Lp37
	copy sd dt
	copy sa dl
	ldd ,b -122
	skp da gre sl
	jmp Ll6
	skp da ueq sl
	skp dd mlst st
	jmp Ll1
Ll6:
	saa 1
	sta i Lp32
	jmp Ll0
Ll1:
	saa 2
	sta i Lp32
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp47
	jpl i Lp48
	lda i Lp34
	swap cld sa dd
	std ,b -122
	ldd i Lp37
	copy sd dt
	copy sa dl
	ldd ,b -122
	skp dl gre sa
	jmp Ll7
	skp da ueq sl
	skp dt mlst sd
	jmp Ll3
Ll7:
	saa 1
	sta i Lp32
	jmp Ll2
Ll3:
	saa 2
	sta i Lp32
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp47
	jpl i Lp48
	lda i Lp31
	aaa 1
	.word 0154760
	copy sd dt
	copy sa dl
	ldd i Lp37
	skp da ueq sl
	skp dd eql st
	jmp Ll5
	saa 1
	sta i Lp32
	jmp Ll4
Ll5:
	saa 2
	sta i Lp32
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	jmp Lk2
Lp29:	.word _5UTI4
Lp30:	.word _5ERET
Lp31:	.word Lv6
Lp32:	.word Lv5
Lp33:	.word Lt13
Lp34:	.word Lv8
Lp35:	.word Lt14
Lp36:	.word Lt15
Lp37:	.word Lv1
Lp40:	.word Lt16
Lp43:	.word Lt17
Lk2:
	ldt Lp46
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	ldd Lp49
	std i Lp50
	rinc dd
	radd adc da
	std i Lp50
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp51
	stf ,x 7
	ldd i Lp50
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	ldd Lp52
	std i Lp53
	copy sd dt
	copy sa dl
	ldd i Lp50
	radd st dd
	radd adc sl da
	std i Lp54
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp55
	stf ,x 7
	ldd i Lp54
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	ldd i Lp37
	copy sd da
	sta i Lp31
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp56
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	jpl i Lp57
Lp46:	.word Lt18
Lp47:	.word _5UTI4
Lp48:	.word _5ERET
Lp49:	.word 1
	.word 24464
Lp50:	.word Lv9
Lp51:	.word Lt19
Lp52:	.word 65535
	.word 5536
Lp53:	.word Lv10
Lp54:	.word Lv3
Lp55:	.word Lt20
Lp56:	.word Lt21
Lp57:	.word _5QUIT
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
	.word 0x4934
Lt17:
	.word 0x4934
Lt18:
	.word 0x4934
Lt19:
	.word 0x4931
	.word 0x3100
Lt20:
	.word 0x4931
	.word 0x3100
Lt21:
	.word 0x4938
