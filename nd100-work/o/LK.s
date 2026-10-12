# module LK: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A4
	.space 2
Lv2:			# B4
	.space 2
Lv3:			# X4
	.space 2
Lv4:			# D4
	.space 2
Lv5:			# V
	.space 1
Lv6:			# W
	.space 1
Lv7:			# I
	.space 1
Lv8:			# R1
	.space 6
Lv9:			# RP
	.space 1
Lv10:			# LA
	.space 8
Lv11:			# LZ
	.space 8
Lr0:			# ADD4
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 8
	ldd Lp1
	std ,b -116
	ldd ,b -122
	copy sd dt
	copy sa dl
	ldd ,b -120
	radd st dd
	radd adc sl da
	copy sd dt
	copy sa dl
	ldd ,b -116
	radd st dd
	radd adc sl da
	jpl i Lp2
Lp0:	.word _5ENTR
Lp1:	.word 0
	.word 0
Lp2:	.word _5LEAV
Lr1:			# TWICE
Ll1:
	copy ad1 sl dx
	jpl i Lp3
	.word 2
	std ,b -122
	copy sd dt
	copy sa dl
	ldd ,b -122
	radd st dd
	radd adc sl da
	jpl i Lp4
Lp3:	.word _5ENTR
Lp4:	.word _5LEAV
Lr2:			# LOW
Ll2:
	copy ad1 sl dx
	jpl i Lp5
	.word 5
	std ,b -121
	std ,b -119
	copy sd da
	add ,b -122
	jpl i Lp6
Lp5:	.word _5ENTR
Lp6:	.word _5LEAV
Lr3:			# SUM
Ll7:
	copy ad1 sl dx
	jpl i Lp7
	.word 9
	ldd Lp8
	std ,b -116
	lda ,b -121
	sta ,b -117
	lda ,b -120
	sta ,b -114
	copy sa dt
	lda ,b -117
	skp dt gre sa
	jmp Ll6
Ll5:
	lda ,b -117
	sha 1
	copy sa dx
	ldd ,x i ,b -122
	copy sd dt
	copy sa dl
	ldd ,b -116
	radd st dd
	radd adc sl da
	std ,b -116
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -114
	skp dx eql st
	jmp Ll5
Ll6:
Ll3:
Ll4:
	ldd ,b -116
	jpl i Lp10
Lp7:	.word _5ENTR
Lp8:	.word 0
	.word 0
Lp10:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp11
	.word 5
	.word Lv0
	.word 301
	.word 0
	.word 0
	ldd Lp12
	std i Lp13
	ldd Lp14
	std i Lp15
	saa 2
	sta i Lp16
	ldd i Lp13
	ldx ,b -126
	std ,x 6
	ldd Lp17
	std ,x 8
	jpl i Lp18
	jpl i Lp19
	rinc dd
	radd adc da
	std i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	ldd i Lp20
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	ldd i Lp13
	rinc dd
	radd adc da
	ldx ,b -126
	std ,x 6
	sat -1
	copy cm1 dl
	ldd i Lp15
	radd st dd
	radd adc sl da
	std ,x 8
	jpl i Lp18
	jpl i Lp19
	std i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	ldd i Lp20
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	ldd i Lp13
	rinc dd
	radd adc da
	jpl i Lp24
	jpl i Lp19
	std i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	ldd i Lp20
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	saa 3
	ldx ,b -126
	sta ,x 6
	ldd i Lp13
	jpl i Lp26
	jpl i Lp19
	sta i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	ldd Lp29
	ldx ,b -126
	std ,x 6
	ldd i Lp15
	std ,x 8
	jpl i Lp18
	jpl i Lp19
	std ,b -122
	rinc dd
	radd adc da
	std ,b -122
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	ldd ,b -122
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	ldd i Lp13
	jpl i Lp24
	jpl i Lp19
	ldx ,b -126
	std ,x 6
	copy sx da
	aaa 8
	sta ,b -126
	jmp Lk4
Lp11:	.word _5INIT
Lp12:	.word 1
	.word 34464
Lp13:	.word Lv1
Lp14:	.word 0
	.word 7
Lp15:	.word Lv2
Lp16:	.word Lv7
Lp17:	.word 0
	.word 5
Lp18:	.word Lr0
Lp19:	.word _5ERET
Lp20:	.word Lv3
Lp21:	.word Lt0
Lp22:	.word _5UTI4
Lp23:	.word Lt1
Lp24:	.word Lr1
Lp25:	.word Lt2
Lp26:	.word Lr2
Lp27:	.word Lv5
Lp28:	.word Lt3
Lp29:	.word 0
	.word 0
Lp30:	.word Lt4
Lk4:
	ldd i Lp15
	ldx ,b -126
	std ,x 6
	ldd Lp31
	std ,x 8
	jpl i Lp18
	jpl i Lp19
	std ,b -120
	lda ,b -126
	aaa -8
	sta ,b -126
	ldd ,b -120
	ldx ,b -126
	std ,x 8
	jpl i Lp18
	jpl i Lp19
	std i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	ldd i Lp20
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	ldd i Lp13
	ldx Lp36
	std ,x 1
	ldd ,x 1
	rinc dd
	radd adc da
	std ,x 4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	ldx Lp36
	ldd ,x 4
	ldx ,b -126
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda Lp36
	sta i Lp38
	copy sa dx
	ldd ,x 4
	copy sd dt
	copy sa dl
	ldd ,x 1
	radd st dd
	radd adc sl da
	std i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp39
	stf ,x 7
	ldd i Lp20
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	ldd i Lp15
	ldx i Lp38
	std ,x 1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	ldx i Lp38
	ldd ,x 1
	ldx ,b -126
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda i Lp16
	aaa 1
	sha 1
	sta ,b -118
	ldd i Lp13
	ldx ,b -118
	std ,x i Lp41
	lda i Lp16
	aaa 1
	sha 1
	copy sa dx
	ldd ,x i Lp41
	rinc dd
	radd adc da
	std ,b -120
	lda i Lp16
	sha 1
	sta ,b -118
	ldd ,b -120
	ldx ,b -118
	std ,x i Lp41
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp43
	sha 1
	copy sa dx
	ldd ,x i Lp41
	ldx ,b -126
	std ,x 10
	jpl i Lp35
	jpl i Lp33
	ldd i Lp44
	sax 2
	std ,x i Lp41
	sax 8
	std ,x i Lp41
	jmp Lk5
Lp31:	.word 0
	.word 1
Lp33:	.word _5ERET
Lp34:	.word Lt5
Lp35:	.word _5UTI4
Lp36:	.word Lv8
Lp37:	.word Lt6
Lp38:	.word Lv9
Lp39:	.word Lt7
Lp40:	.word Lt8
Lp41:	.word Lv10-2
Lp42:	.word Lt9
Lp43:	.word Lv7
Lp44:	.word Lv2
Lk5:
	saa 4
	copy sa dd
	saa 1
	ldt Lp41
	ldx ,b -126
	stf ,x 6
	jpl i Lp45
	jpl i Lp33
	std i Lp47
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp48
	stf ,x 7
	ldd i Lp47
	std ,x 10
	jpl i Lp35
	jpl i Lp33
	ldd i Lp50
	sax 0
	std ,x i Lp51
	lda i Lp43
	sha 1
	sta ,b -118
	sax 0
	ldd ,x i Lp51
	ldx ,b -118
	std ,x i Lp51
	lda i Lp43
	sha 1
	copy sa dx
	ldd ,x i Lp51
	copy sd dt
	copy sa dl
	sax 0
	ldd ,x i Lp51
	radd st dd
	radd adc sl da
	sax 6
	std ,x i Lp51
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp52
	stf ,x 7
	sax 6
	ldd ,x i Lp51
	ldx ,b -126
	std ,x 10
	jpl i Lp35
	jpl i Lp33
	saa 1
	sta i Lp43
Ll10:
	lda i Lp43
	sha 1
	copy sa dx
	ldd ,x i Lp41
	rinc dd
	radd adc da
	std ,b -120
	lda i Lp43
	aaa 1
	sha 1
	sta ,b -118
	ldd ,b -120
	ldx ,b -118
	std ,x i Lp41
	ldx i Lp43
	copy ad1 sx da
	sta i Lp43
	sat 3
	skp dx eql st
	jmp Ll10
Ll11:
Ll8:
Ll9:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp53
	stf ,x 7
	sax 8
	ldd ,x i Lp41
	ldx ,b -126
	std ,x 10
	jpl i Lp35
	jpl i Lp33
	lda i Lp43
	aaa -1
	sha 1
	sta ,b -118
	sax 0
	ldd ,x i Lp51
	copy sd dt
	copy sa dl
	ldx ,b -118
	ldd ,x i Lp41
	skp dl gre sa
	jmp Ll14
	skp da ueq sl
	skp dt mlst sd
	jmp Ll13
Ll14:
	saa 1
	sta i Lp55
	jmp Ll12
Ll13:
	saa 2
	sta i Lp55
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp57
	stf ,x 7
	lda i Lp55
	.word 0154760
	std ,x 10
	jpl i Lp62
	jpl i Lp60
	sax 6
	ldd ,x i Lp51
	ldx ,b -126
	std ,x 6
	sax 4
	ldd ,x i Lp58
	jmp Lk6
Lp45:	.word Lr3
Lp46:	.word _5ERET
Lp47:	.word Lv3
Lp48:	.word Lt10
Lp49:	.word _5UTI4
Lp50:	.word Lv1
Lp51:	.word Lv11
Lp52:	.word Lt11
Lp53:	.word Lt12
Lp55:	.word Lv5
Lp57:	.word Lt13
Lp58:	.word Lv10-2
Lk6:
	jpl i Lp59
	jpl i Lp46
	std i Lp47
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp61
	stf ,x 7
	ldd i Lp47
	std ,x 10
	jpl i Lp49
	jpl i Lp46
	jpl i Lp63
Lp59:	.word _5IMU
Lp60:	.word _5ERET
Lp61:	.word Lt14
Lp62:	.word _5UTI4
Lp63:	.word _5QUIT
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
	.word 0x4938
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
	.word 0x4934
Lt14:
	.word 0x4931
	.word 0x3100
