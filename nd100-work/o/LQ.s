# module LQ: ND-100 code for nd100-as, written by plancc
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
Lv6:			# I
	.space 1
Lv7:			# R1
	.space 5
Lv8:			# LA
	.space 8
Lr0:			# SAME
Ll4:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	ldd ,b -122
	skp da ueq
	skp dd eql
	jmp Ll1
	ldd Lp2
	jpl i Lp3
Ll1:
Ll0:
	ldd ,b -122
	jan Ll5
	skp da ueq
	skp dd mlst
	jmp Ll3
Ll5:
	ldd Lp5
	jpl i Lp3
Ll3:
Ll2:
	ldd ,b -122
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word 0
	.word 0
Lp3:	.word _5LEAV
Lp5:	.word 0
	.word 5
Lr1:			# WR
Ll6:
	copy ad1 sl dx
	jpl i Lp6
	.word 6
	ldd ,b -120
	std ,b -118
	ldd Lp7
	std ,b -122
	ldd ,b -118
	rinc dd
	radd adc da
	std ,b -120
	jpl i Lp8
Lp6:	.word _5ENTR
Lp7:	.word 1
	.word 12241
Lp8:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp9
	.word 8
	.word Lv0
	.word 301
	.word 0
	.word 0
	ldd Lp10
	std i Lp11
	ldd Lp12
	std i Lp13
	ldd Lp14
	std i Lp15
	saa 2
	sta i Lp16
	ldd Lp17
	std ,b -122
	ldd Lp18
	std ,b -120
	ldd i Lp11
	sax 2
	std ,x i Lp19
	sax 4
	std ,x i Lp19
	sax 6
	std ,x i Lp19
	ldx Lp20
	std ,x 1
	std ,x 3
	ldd i Lp11
	rinc dd
	radd adc da
	std ,b -118
	ldd i Lp13
	ldt Lp21+1
	radd st dd
	radd adc da
	copy sd dt
	copy sa dl
	ldd ,b -118
	radd st dd
	radd adc sl da
	std i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	ldd i Lp22
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldd i Lp11
	copy sd dt
	copy sa dl
	ldd i Lp13
	radd st dd
	radd adc sl da
	sat -5
	copy cm1 dl
	radd st dd
	radd adc sl da
	std i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	ldd i Lp22
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldd i Lp11
	copy sd dt
	copy sa dl
	ldd i Lp13
	radd st dd
	radd adc sl da
	ldt Lp27+1
	radd st dd
	radd adc da
	std i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	ldd i Lp22
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldd i Lp11
	copy sd dt
	copy sa dl
	ldd i Lp13
	radd st dd
	radd adc sl da
	std ,b -118
	ldd Lp29
	ldx ,b -126
	std ,x 6
	ldd ,b -118
	jpl i Lp30
	jpl i Lp25
	std i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	ldd i Lp22
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldd i Lp11
	copy sd dt
	copy sa dl
	jmp Lk2
Lp9:	.word _5INIT
Lp10:	.word 1
	.word 34464
Lp11:	.word Lv1
Lp12:	.word 0
	.word 7
Lp13:	.word Lv2
Lp14:	.word 0
	.word 9
Lp15:	.word Lv4
Lp16:	.word Lv6
Lp17:	.word 0
	.word 11
Lp18:	.word 0
	.word 13
Lp19:	.word Lv8-2
Lp20:	.word Lv7
Lp21:	.word 0
	.word 2
Lp22:	.word Lv3
Lp23:	.word Lt0
Lp24:	.word _5UTI4
Lp25:	.word _5ERET
Lp26:	.word Lt1
Lp27:	.word 0
	.word 5
Lp28:	.word Lt2
Lp29:	.word 0
	.word 5
Lp30:	.word _5IMU
Lp31:	.word Lt3
Lk2:
	ldd i Lp13
	radd st dd
	radd adc sl da
	std ,b -118
	ldd i Lp15
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd ,b -118
	radd st dd
	radd adc sl da
	std i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	ldd i Lp22
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldd i Lp11
	copy sd dt
	copy sa dl
	ldd i Lp13
	radd st dd
	radd adc sl da
	copy sd dt
	copy sa dl
	ldd i Lp15
	radd st dd
	radd adc sl da
	std i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	ldd i Lp22
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp16
	sha 1
	sta ,b -116
	ldx Lp20
	ldd ,x 1
	copy sd dt
	copy sa dl
	ldx ,b -116
	ldd ,x i Lp19
	radd st dd
	radd adc sl da
	std i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	ldd i Lp22
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp16
	sha 1
	copy sa dx
	ldd ,x i Lp19
	copy sd dt
	copy sa dl
	ldd i Lp11
	radd st dd
	radd adc sl da
	std i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	ldd i Lp22
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp16
	sha 1
	copy sa dx
	ldd ,x i Lp19
	copy sd dt
	copy sa dl
	ldd i Lp11
	radd st dd
	radd adc sl da
	std i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	ldd i Lp22
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldx Lp20
	ldd ,x 1
	copy sd dt
	copy sa dl
	ldd i Lp39
	radd st dd
	radd adc sl da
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
	jpl i Lp33
	jpl i Lp34
	ldx Lp42
	ldd ,x 1
	copy sd dt
	copy sa dl
	ldd i Lp39
	radd st dd
	radd adc sl da
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk3
Lp32:	.word Lt4
Lp33:	.word _5UTI4
Lp34:	.word _5ERET
Lp35:	.word Lt5
Lp36:	.word Lt6
Lp37:	.word Lt7
Lp38:	.word Lt8
Lp39:	.word Lv1
Lp40:	.word Lv3
Lp41:	.word Lt9
Lp42:	.word Lv7
Lk3:
	saa 2
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	sax 2
	ldd ,x i Lp46
	copy sd dt
	copy sa dl
	ldd i Lp39
	radd st dd
	radd adc sl da
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp47
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	sax 2
	ldd ,x i Lp46
	copy sd dt
	copy sa dl
	ldd i Lp39
	radd st dd
	radd adc sl da
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp48
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	ldd ,b -122
	copy sd dt
	copy sa dl
	ldd i Lp39
	radd st dd
	radd adc sl da
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	ldd i Lp39
	copy sd dt
	copy sa dl
	ldd ,b -122
	radd st dd
	radd adc sl da
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp50
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	ldd ,b -122
	copy sd dt
	copy sa dl
	ldd ,b -120
	radd st dd
	radd adc sl da
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp51
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	ldd i Lp39
	ldt Lp52+1
	radd st dd
	radd adc da
	add Lp52
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp53
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	sat -127
	copy cm1 dl
	ldd i Lp39
	radd st dd
	radd adc sl da
	std i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk4
Lp43:	.word Lt10
Lp46:	.word Lv8-2
Lp47:	.word Lt11
Lp48:	.word Lt12
Lp49:	.word Lt13
Lp50:	.word Lt14
Lp51:	.word Lt15
Lp52:	.word 65535
	.word 65531
Lp53:	.word Lt16
Lk4:
	saa 2
	swap cld sa dd
	ldt Lp54
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	sat 5
	copy dl
	ldd i Lp58
	radd st dd
	radd adc sl da
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp59
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	ldd i Lp58
	ldt Lp60+1
	radd st dd
	radd adc da
	add Lp60
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp61
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	lda i Lp62
	sha 1
	sta ,b -116
	ldd i Lp63
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldx ,b -116
	ldd ,x i Lp46
	radd st dd
	radd adc sl da
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	lda i Lp62
	sha 1
	copy sa dx
	ldd ,x i Lp46
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp63
	radd st dd
	radd adc sl da
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp65
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	lda i Lp62
	sha 1
	sta ,b -116
	sax 2
	ldd ,x i Lp46
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldx ,b -116
	ldd ,x i Lp46
	radd st dd
	radd adc sl da
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp66
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	ldd ,b -120
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd ,b -122
	radd st dd
	radd adc sl da
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp67
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jmp Lk5
Lp54:	.word Lt17
Lp55:	.word Lv3
Lp56:	.word _5UTI4
Lp57:	.word _5ERET
Lp58:	.word Lv1
Lp59:	.word Lt18
Lp60:	.word 1
	.word 1
Lp61:	.word Lt19
Lp62:	.word Lv6
Lp63:	.word Lv2
Lp64:	.word Lt20
Lp65:	.word Lt21
Lp66:	.word Lt22
Lp67:	.word Lt23
Lk5:
	jpl i Lp56
	jpl i Lp57
	ldd i Lp63
	ldx ,b -126
	std ,x 6
	jpl i Lp70
	jpl i Lp57
	copy sd dt
	copy sa dl
	ldd i Lp58
	radd st dd
	radd adc sl da
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp71
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	ldd i Lp63
	ldx ,b -126
	std ,x 6
	jpl i Lp70
	jpl i Lp57
	copy sd dt
	copy sa dl
	ldd i Lp58
	radd st dd
	radd adc sl da
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp72
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	ldd i Lp58
	ldx ,b -126
	std ,x 6
	jpl i Lp70
	jpl i Lp57
	std ,b -118
	ldd i Lp63
	ldx ,b -126
	std ,x 6
	jpl i Lp70
	jpl i Lp57
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd ,b -118
	radd st dd
	radd adc sl da
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp73
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	lda i Lp62
	sha 1
	copy sa dx
	ldd ,x i Lp74
	copy sd dt
	copy sa dl
	ldd ,b -122
	radd st dd
	radd adc sl da
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp75
	stf ,x 7
	ldd i Lp55
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	lda i Lp62
	sha 1
	sta ,b -116
	lda i Lp62
	aaa 1
	sha 1
	sta ,b -115
	ldx ,b -116
	ldd ,x i Lp74
	copy sd dt
	copy sa dl
	ldx ,b -115
	ldd ,x i Lp74
	radd st dd
	radd adc sl da
	std i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp76
	stf ,x 7
	ldd i Lp77
	std ,x 10
	jpl i Lp68
	jpl i Lp69
	ldx Lp78
	ldd ,x 3
	jmp Lk6
Lp68:	.word _5UTI4
Lp69:	.word _5ERET
Lp70:	.word Lr0
Lp71:	.word Lt24
Lp72:	.word Lt25
Lp73:	.word Lt26
Lp74:	.word Lv8-2
Lp75:	.word Lt27
Lp76:	.word Lt28
Lp77:	.word Lv3
Lp78:	.word Lv7
Lk6:
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd ,x 1
	radd st dd
	radd adc sl da
	std i Lp77
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp79
	stf ,x 7
	ldd i Lp77
	std ,x 10
	jpl i Lp68
	jpl i Lp69
	lda i Lp82
	sha 1
	copy sa dx
	ldd ,x i Lp74
	copy cm1 ad1 sd dd
	copy adc cm1 sa da
	std i Lp77
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp83
	stf ,x 7
	ldd i Lp77
	std ,x 10
	jpl i Lp68
	jpl i Lp69
	lda i Lp82
	sha 1
	sta ,b -116
	ldd i Lp84
	ldx ,b -126
	std ,x 6
	ldx ,b -116
	ldd ,x i Lp74
	jpl i Lp85
	jpl i Lp69
	std i Lp77
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp86
	stf ,x 7
	ldd i Lp77
	std ,x 10
	jpl i Lp68
	jpl i Lp69
	lda i Lp82
	sha 1
	copy sa dx
	ldd ,x i Lp74
	ldx ,b -126
	std ,x 6
	ldd i Lp84
	jpl i Lp85
	jpl i Lp69
	std i Lp77
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp87
	stf ,x 7
	ldd i Lp77
	std ,x 10
	jpl i Lp68
	jpl i Lp69
	ldd i Lp88
	copy sd dt
	copy sa dl
	ldd i Lp84
	radd st dd
	radd adc sl da
	sat 5
	copy dl
	skp dl gre sa
	jmp Ll21
	skp da ueq sl
	skp dt mlst sd
	jmp Ll8
Ll21:
	saa 1
	sta i Lp90
	jmp Ll7
Ll8:
	saa 2
	sta i Lp90
Ll7:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp92
	stf ,x 7
	lda i Lp90
	.word 0154760
	std ,x 10
	jpl i Lp68
	jpl i Lp69
	ldd Lp93
	copy sd dt
	copy sa dl
	ldd i Lp84
	skp dl gre sa
	jmp Ll22
	skp da ueq sl
	skp dt mlst sd
	jmp Ll10
Ll22:
	saa 1
	sta i Lp90
	jmp Ll9
Ll10:
	saa 2
	sta i Lp90
Ll9:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp96
	stf ,x 7
	lda i Lp90
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	lda i Lp82
	jmp Lk7
Lp79:	.word Lt29
Lp80:	.word _5UTI4
Lp81:	.word _5ERET
Lp82:	.word Lv6
Lp83:	.word Lt30
Lp84:	.word Lv2
Lp85:	.word _5IMU
Lp86:	.word Lt31
Lp87:	.word Lt32
Lp88:	.word Lv1
Lp90:	.word Lv5
Lp92:	.word Lt33
Lp93:	.word 65535
	.word 65336
Lp96:	.word Lt34
Lk7:
	sha 1
	copy sa dx
	ldd ,x i Lp97
	skp da ueq
	skp dd eql
	jmp Ll12
	saa 1
	sta i Lp90
	jmp Ll11
Ll12:
	saa 2
	sta i Lp90
Ll11:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp100
	stf ,x 7
	lda i Lp90
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	lda i Lp82
	sha 1
	sta ,b -116
	ldd i Lp84
	copy sd dt
	copy sa dl
	ldx ,b -116
	ldd ,x i Lp97
	skp dl gre sa
	jmp Ll23
	skp da ueq sl
	skp dt mlst sd
	jmp Ll14
Ll23:
	saa 1
	sta i Lp90
	jmp Ll13
Ll14:
	saa 2
	sta i Lp90
Ll13:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp105
	stf ,x 7
	lda i Lp90
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	lda i Lp82
	sha 1
	copy sa dx
	ldd ,x i Lp97
	copy sd dt
	copy sa dl
	ldd i Lp84
	skp dl gre sa
	jmp Ll24
	skp da ueq sl
	skp dt mlst sd
	jmp Ll16
Ll24:
	saa 1
	sta i Lp90
	jmp Ll15
Ll16:
	saa 2
	sta i Lp90
Ll15:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp108
	stf ,x 7
	lda i Lp90
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	ldd ,b -120
	copy sd dt
	copy sa dl
	ldd ,b -122
	skp da gre sl
	jmp Ll25
	skp da ueq sl
	skp dd mlst st
	jmp Ll18
Ll25:
	saa 1
	sta i Lp90
	jmp Ll17
Ll18:
	saa 2
	sta i Lp90
Ll17:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp111
	stf ,x 7
	lda i Lp90
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	ldd i Lp84
	ldx ,b -126
	std ,x 6
	jpl i Lp112
	jpl i Lp81
	std ,b -118
	ldd i Lp84
	copy sd dt
	copy sa dl
	ldd ,b -118
	skp da ueq sl
	skp dd eql st
	jmp Ll20
	saa 1
	sta i Lp90
	jmp Ll19
Ll20:
	saa 2
	sta i Lp115
	jmp Lk8
Lp97:	.word Lv8-2
Lp100:	.word Lt35
Lp105:	.word Lt36
Lp108:	.word Lt37
Lp111:	.word Lt38
Lp112:	.word Lr0
Lp115:	.word Lv5
Lk8:
Ll19:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp116
	stf ,x 7
	lda i Lp115
	.word 0154760
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp119
	sha 1
	sta ,b -116
	ldd Lp120
	ldx ,b -116
	std ,x i Lp97
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp121
	stf ,x 7
	sax 4
	ldd ,x i Lp97
	ldx ,b -126
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp119
	aaa 1
	sha 1
	sta ,b -116
	ldd Lp122
	ldx ,b -116
	std ,x i Lp97
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp123
	stf ,x 7
	sax 6
	ldd ,x i Lp97
	ldx ,b -126
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp119
	sha 1
	sta ,b -116
	sax 2
	ldd ,x i Lp97
	ldx ,b -116
	std ,x i Lp97
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp124
	stf ,x 7
	sax 4
	ldd ,x i Lp97
	ldx ,b -126
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	ldd ,b -120
	ldx ,b -126
	std ,x 8
	jpl i Lp125
	jpl i Lp118
	ldx ,b -126
	ldd ,x 6
	std ,b -122
	ldd ,x 8
	std ,b -120
	saa 1
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp126
	stf ,x 7
	ldd ,b -122
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp127
	stf ,x 7
	ldd ,b -120
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp119
	sha 1
	copy sa dx
	ldd ,x i Lp97
	ldx ,b -126
	std ,x 6
	jpl i Lp112
	jpl i Lp132
	std ,b -118
	lda i Lp119
	aaa 1
	sha 1
	sta ,b -116
	ldd ,b -118
	ldx ,b -116
	std ,x i Lp97
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp129
	stf ,x 7
	sax 6
	ldd ,x i Lp130
	ldx ,b -126
	std ,x 10
	jmp Lk9
Lp116:	.word Lt39
Lp117:	.word _5UTI4
Lp118:	.word _5ERET
Lp119:	.word Lv6
Lp120:	.word 0
	.word 0
Lp121:	.word Lt40
Lp122:	.word 0
	.word 5
Lp123:	.word Lt41
Lp124:	.word Lt42
Lp125:	.word Lr1
Lp126:	.word Lt43
Lp127:	.word Lt44
Lp129:	.word Lt45
Lp130:	.word Lv8-2
Lk9:
	jpl i Lp117
	jpl i Lp118
	ldd Lp133
	ldx ,b -126
	std ,x 6
	jpl i Lp134
	jpl i Lp118
	std i Lp135
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp136
	stf ,x 7
	ldd i Lp135
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	ldd Lp137
	ldx ,b -126
	std ,x 6
	jpl i Lp134
	jpl i Lp118
	std i Lp135
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp138
	stf ,x 7
	ldd i Lp135
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp139
	.word 0154760
	ldx ,b -126
	std ,x 6
	jpl i Lp134
	jpl i Lp118
	std i Lp135
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp140
	stf ,x 7
	ldd i Lp135
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	ldd i Lp141
	std ,b -122
	std ,b -120
	ldd ,b -122
	rinc dd
	radd adc da
	std i Lp135
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp142
	stf ,x 7
	ldd i Lp135
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp139
	.word 0154760
	std ,b -122
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp143
	stf ,x 7
	ldd ,b -122
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	jpl i Lp144
Lp132:	.word _5ERET
Lp133:	.word 0
	.word 0
Lp134:	.word Lr0
Lp135:	.word Lv3
Lp136:	.word Lt46
Lp137:	.word 65535
	.word 65529
Lp138:	.word Lt47
Lp139:	.word Lv5
Lp140:	.word Lt48
Lp141:	.word Lv1
Lp142:	.word Lt49
Lp143:	.word Lt50
Lp144:	.word _5QUIT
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
	.word 0x4931
	.word 0x3100
Lt26:
	.word 0x4931
	.word 0x3100
Lt27:
	.word 0x4931
	.word 0x3100
Lt28:
	.word 0x4931
	.word 0x3100
Lt29:
	.word 0x4931
	.word 0x3100
Lt30:
	.word 0x4931
	.word 0x3100
Lt31:
	.word 0x4931
	.word 0x3100
Lt32:
	.word 0x4931
	.word 0x3100
Lt33:
	.word 0x4934
Lt34:
	.word 0x4934
Lt35:
	.word 0x4934
Lt36:
	.word 0x4934
Lt37:
	.word 0x4934
Lt38:
	.word 0x4934
Lt39:
	.word 0x4934
Lt40:
	.word 0x4931
	.word 0x3100
Lt41:
	.word 0x4931
	.word 0x3100
Lt42:
	.word 0x4931
	.word 0x3100
Lt43:
	.word 0x4931
	.word 0x3100
Lt44:
	.word 0x4931
	.word 0x3100
Lt45:
	.word 0x4931
	.word 0x3100
Lt46:
	.word 0x4931
	.word 0x3100
Lt47:
	.word 0x4931
	.word 0x3100
Lt48:
	.word 0x4931
	.word 0x3100
Lt49:
	.word 0x4931
	.word 0x3100
Lt50:
	.word 0x4931
	.word 0x3100
