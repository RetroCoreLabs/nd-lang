# module LR: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A4
	.space 2
Lv2:			# B4
	.space 2
Lv3:			# X4
	.space 2
Lv4:			# V
	.space 1
Lv5:			# I
	.space 1
Lv6:			# R1
	.space 5
Lv7:			# LA
	.space 8
Lr0:			# SAME
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	ldd ,b -122
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# ADD4
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 6
	ldd ,b -122
	copy sd dt
	copy sa dl
	ldd ,b -120
	radd st dd
	radd adc sl da
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp4
	.word 3
	.word Lv0
	.word 301
	.word 0
	.word 0
	ldd Lp5
	std i Lp6
	ldd Lp7
	std i Lp8
	saa 2
	sta i Lp9
	ldd i Lp6
	sax 2
	std ,x i Lp10
	sax 4
	std ,x i Lp10
	sax 6
	std ,x i Lp10
	ldx Lp11
	std ,x 1
	std ,x 3
	ldd i Lp6
	copy sd dt
	copy sa dl
	ldd i Lp8
	radd st dd
	radd adc sl da
	ldt Lp12+1
	radd st dd
	radd adc da
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	ldd i Lp6
	copy sd dt
	copy sa dl
	ldd i Lp8
	radd st dd
	radd adc sl da
	ldt Lp17+1
	radd st dd
	radd adc da
	add Lp17
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	ldd i Lp6
	copy sd dt
	copy sa dl
	ldd i Lp8
	radd st dd
	radd adc sl da
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd Lp19
	radd st dd
	radd adc sl da
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	ldd i Lp6
	rinc dd
	radd adc da
	copy sd dt
	copy sa dl
	ldx Lp11
	ldd ,x 1
	radd st dd
	radd adc sl da
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp9
	sha 1
	sta ,b -122
	ldd i Lp8
	ldx ,b -126
	std ,x 6
	jpl i Lp22
	jpl i Lp16
	copy sd dt
	copy sa dl
	ldx ,b -122
	ldd ,x i Lp10
	radd st dd
	radd adc sl da
	std i Lp13
	jmp Lk2
Lp4:	.word _5INIT
Lp5:	.word 1
	.word 34464
Lp6:	.word Lv1
Lp7:	.word 0
	.word 7
Lp8:	.word Lv2
Lp9:	.word Lv5
Lp10:	.word Lv7-2
Lp11:	.word Lv6
Lp12:	.word 0
	.word 5
Lp13:	.word Lv3
Lp14:	.word Lt0
Lp15:	.word _5UTI4
Lp16:	.word _5ERET
Lp17:	.word 1
	.word 4464
Lp18:	.word Lt1
Lp19:	.word 0
	.word 5
Lp20:	.word Lt2
Lp21:	.word Lt3
Lp22:	.word Lr0
Lk2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	ldd i Lp6
	rinc dd
	radd adc da
	std ,b -121
	lda i Lp9
	sha 1
	sta ,b -122
	ldd ,b -121
	copy sd dt
	copy sa dl
	ldx ,b -122
	ldd ,x i Lp10
	radd st dd
	radd adc sl da
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	sat 127
	copy dl
	ldd i Lp6
	radd st dd
	radd adc sl da
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	ldd Lp28
	copy sd dt
	copy sa dl
	ldd i Lp6
	radd st dd
	radd adc sl da
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	ldd Lp30
	copy sd dt
	copy sa dl
	ldd i Lp6
	radd st dd
	radd adc sl da
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	ldd Lp32
	copy sd dt
	copy sa dl
	ldd i Lp6
	radd st dd
	radd adc sl da
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	sat 127
	copy dl
	ldd i Lp34
	radd st dd
	radd adc sl da
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldd Lp37
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp34
	jmp Lk3
Lp23:	.word Lt4
Lp24:	.word _5UTI4
Lp25:	.word _5ERET
Lp26:	.word Lt5
Lp27:	.word Lt6
Lp28:	.word 0
	.word 128
Lp29:	.word Lt7
Lp30:	.word 65535
	.word 65408
Lp31:	.word Lt8
Lp32:	.word 65535
	.word 65407
Lp33:	.word Lt9
Lp34:	.word Lv1
Lp35:	.word Lt10
Lp36:	.word Lv3
Lp37:	.word 65535
	.word 65408
Lk3:
	radd st dd
	radd adc sl da
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	sat 0
	copy dl
	ldd i Lp34
	radd st dd
	radd adc sl da
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldd i Lp34
	ldt Lp42+1
	radd st dd
	radd adc da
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
	jpl i Lp24
	jpl i Lp25
	ldd i Lp34
	ldx ,b -126
	std ,x 6
	copy sx da
	aaa 8
	sta ,b -126
	ldd i Lp44
	ldx ,b -126
	std ,x 6
	ldd i Lp34
	jpl i Lp45
	jpl i Lp25
	std ,b -121
	lda ,b -126
	aaa -8
	sta ,b -126
	ldd ,b -121
	ldx ,b -126
	std ,x 8
	jpl i Lp46
	jpl i Lp25
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp47
	stf ,x 7
	ldd i Lp36
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldd i Lp44
	ldx ,b -126
	std ,x 6
	ldd i Lp34
	jpl i Lp45
	jpl i Lp25
	ldx ,b -126
	std ,x 6
	ldd i Lp44
	std ,x 8
	jpl i Lp46
	jpl i Lp25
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
	jpl i Lp24
	jpl i Lp25
	ldd i Lp44
	ldx ,b -126
	std ,x 6
	ldd i Lp34
	jpl i Lp45
	jpl i Lp25
	std ,b -121
	ldd i Lp44
	ldx ,b -126
	std ,x 6
	ldd ,b -121
	jpl i Lp45
	jpl i Lp40
	std i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	ldd i Lp50
	std ,x 10
	jpl i Lp39
	jpl i Lp40
	ldd i Lp44
	ldx ,b -126
	std ,x 6
	jmp Lk4
Lp38:	.word Lt11
Lp39:	.word _5UTI4
Lp40:	.word _5ERET
Lp41:	.word Lt12
Lp42:	.word 0
	.word 0
Lp43:	.word Lt13
Lp44:	.word Lv2
Lp45:	.word _5IMU
Lp46:	.word Lr1
Lp47:	.word Lt14
Lp48:	.word Lt15
Lp49:	.word Lt16
Lp50:	.word Lv3
Lk4:
	ldd i Lp44
	jpl i Lp45
	jpl i Lp40
	ldx ,b -126
	std ,x 6
	ldd i Lp53
	jpl i Lp45
	jpl i Lp40
	std i Lp50
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp54
	stf ,x 7
	ldd i Lp50
	std ,x 10
	jpl i Lp39
	jpl i Lp40
	lda i Lp56
	sha 1
	sta ,b -122
	lda i Lp56
	aaa 1
	sha 1
	copy sa dx
	ldd ,x i Lp57
	ldx ,b -126
	std ,x 6
	ldx ,b -122
	ldd ,x i Lp57
	jpl i Lp58
	jpl i Lp40
	std i Lp50
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp59
	stf ,x 7
	ldd i Lp50
	std ,x 10
	jpl i Lp39
	jpl i Lp40
	ldd i Lp44
	ldx ,b -126
	std ,x 6
	ldx Lp60
	ldd ,x 1
	jpl i Lp61
	jpl i Lp40
	std i Lp50
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp62
	stf ,x 7
	ldd i Lp50
	std ,x 10
	jpl i Lp39
	jpl i Lp40
	lda i Lp56
	sha 1
	copy sa dx
	ldd ,x i Lp57
	ldt Lp63+1
	radd st dd
	radd adc da
	std i Lp50
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	ldd i Lp50
	std ,x 10
	jpl i Lp39
	jpl i Lp40
	ldd i Lp53
	std i Lp44
	lda i Lp56
	sha 1
	sta ,b -122
	ldd i Lp44
	ldx ,b -122
	std ,x i Lp57
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp65
	stf ,x 7
	ldd i Lp50
	std ,x 10
	jpl i Lp39
	jpl i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp66
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	ldd i Lp44
	ldx ,b -126
	std ,x 6
	ldd i Lp53
	jpl i Lp45
	jpl i Lp52
	std ,b -121
	lda ,b -126
	aaa -10
	sta ,b -126
	ldd ,b -121
	ldx ,b -126
	jmp Lk5
Lp52:	.word _5ERET
Lp53:	.word Lv1
Lp54:	.word Lt17
Lp56:	.word Lv5
Lp57:	.word Lv7-2
Lp58:	.word _5IDV
Lp59:	.word Lt18
Lp60:	.word Lv6
Lp61:	.word _5IMOD
Lp62:	.word Lt19
Lp63:	.word 0
	.word 5
Lp64:	.word Lt20
Lp65:	.word Lt21
Lp66:	.word Lt22
Lk5:
	std ,x 10
	jpl i Lp67
	jpl i Lp52
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp69
	stf ,x 7
	ldd i Lp53
	copy sd dt
	copy sa dl
	ldd i Lp70
	radd st dd
	radd adc sl da
	std ,x 10
	jpl i Lp67
	jpl i Lp52
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp71
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	ldd i Lp53
	ldx ,b -126
	std ,x 6
	jpl i Lp72
	jpl i Lp52
	std ,b -121
	lda ,b -126
	aaa -10
	sta ,b -126
	ldd ,b -121
	ldx ,b -126
	std ,x 10
	jpl i Lp67
	jpl i Lp52
	sat 127
	copy dl
	ldd i Lp70
	skp dl gre sa
	jmp Ll14
	skp da ueq sl
	skp dt mlst sd
	jmp Ll3
Ll14:
	saa 1
	sta i Lp74
	jmp Ll2
Ll3:
	saa 2
	sta i Lp74
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp76
	stf ,x 7
	lda i Lp74
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp52
	ldd Lp77
	copy sd dt
	copy sa dl
	ldd i Lp70
	skp dl gre sa
	jmp Ll15
	skp da ueq sl
	skp dt mlst sd
	jmp Ll5
Ll15:
	saa 1
	sta i Lp74
	jmp Ll4
Ll5:
	saa 2
	sta i Lp74
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp80
	stf ,x 7
	lda i Lp74
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp52
	ldd Lp81
	copy sd dt
	copy sa dl
	ldd i Lp70
	skp dl gre sa
	jmp Ll16
	skp da ueq sl
	skp dt mlst sd
	jmp Ll7
Ll16:
	saa 1
	sta i Lp74
	jmp Ll6
Ll7:
	saa 2
	sta i Lp74
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp84
	stf ,x 7
	lda i Lp74
	.word 0154760
	std ,x 10
	jpl i Lp89
	jpl i Lp90
	ldd Lp85
	copy sd dt
	copy sa dl
	ldd i Lp70
	jmp Lk6
Lp67:	.word _5UTI4
Lp68:	.word _5ERET
Lp69:	.word Lt23
Lp70:	.word Lv2
Lp71:	.word Lt24
Lp72:	.word Lr0
Lp74:	.word Lv4
Lp76:	.word Lt25
Lp77:	.word 0
	.word 128
Lp80:	.word Lt26
Lp81:	.word 65535
	.word 65408
Lp84:	.word Lt27
Lp85:	.word 65535
	.word 65407
Lk6:
	skp dl gre sa
	jmp Ll17
	skp da ueq sl
	skp dt mlst sd
	jmp Ll9
Ll17:
	saa 1
	sta i Lp74
	jmp Ll8
Ll9:
	saa 2
	sta i Lp74
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp88
	stf ,x 7
	lda i Lp74
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	ldd i Lp70
	ldx ,b -126
	std ,x 6
	ldd i Lp91
	jpl i Lp92
	jpl i Lp68
	std ,b -121
	ldd i Lp70
	copy sd dt
	copy sa dl
	ldd ,b -121
	skp dl gre sa
	jmp Ll18
	skp da ueq sl
	skp dt mlst sd
	jmp Ll11
Ll18:
	saa 1
	sta i Lp74
	jmp Ll10
Ll11:
	saa 2
	sta i Lp74
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp95
	stf ,x 7
	lda i Lp74
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	ldd i Lp91
	ldx ,b -126
	std ,x 6
	jpl i Lp72
	jpl i Lp68
	std ,b -121
	ldd i Lp70
	ldx ,b -126
	std ,x 6
	jpl i Lp72
	jpl i Lp68
	copy sd dt
	copy sa dl
	ldd ,b -121
	skp da ueq sl
	skp dd eql st
	jmp Ll13
	saa 1
	sta i Lp74
	jmp Ll12
Ll13:
	saa 2
	sta i Lp74
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp99
	stf ,x 7
	lda i Lp74
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	jpl i Lp100
Lp88:	.word Lt28
Lp89:	.word _5UTI4
Lp90:	.word _5ERET
Lp91:	.word Lv1
Lp92:	.word _5IMU
Lp95:	.word Lt29
Lp99:	.word Lt30
Lp100:	.word _5QUIT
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
Lt20:
	.word 0x4931
	.word 0x3100
Lt21:
	.word 0x4931
	.word 0x3100
Lt22:
	.word 0x4931
	.word 0x3100
Lt23:
	.word 0x4931
	.word 0x3100
Lt24:
	.word 0x4931
	.word 0x3100
Lt25:
	.word 0x4934
Lt26:
	.word 0x4934
Lt27:
	.word 0x4934
Lt28:
	.word 0x4934
Lt29:
	.word 0x4934
Lt30:
	.word 0x4934
