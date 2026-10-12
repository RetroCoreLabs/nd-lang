# module LG: ND-100 code for nd100-as, written by plancc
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
	sat 5
	copy dl
	ldd i Lp4
	skp da gre sl
	jmp Ll34
	skp da ueq sl
	skp dd mlst st
	jmp Ll1
Ll34:
	saa 1
	sta i Lp8
	jmp Ll0
Ll1:
	saa 2
	sta i Lp8
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	ldd Lp13
	copy sd dt
	copy sa dl
	ldd i Lp4
	skp dl gre sa
	jmp Ll35
	skp da ueq sl
	skp dt mlst sd
	jmp Ll3
Ll35:
	saa 1
	sta i Lp8
	jmp Ll2
Ll3:
	saa 2
	sta i Lp8
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	ldd i Lp2
	jaf Ll36
	skp dd ueq
	jmp Ll5
Ll36:
	saa 1
	sta i Lp8
	jmp Ll4
Ll5:
	saa 2
	sta i Lp8
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	ldd i Lp2
	jan Ll37
	skp da ueq
	skp mgre sd
	jmp Ll7
Ll37:
	saa 1
	sta i Lp8
	jmp Ll6
Ll7:
	saa 2
	sta i Lp8
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	ldd i Lp2
	skp gre sa
	jmp Ll38
	skp da ueq
	skp dd mgre
	jmp Ll9
Ll38:
	saa 1
	sta i Lp8
	jmp Ll8
Ll9:
	saa 2
	sta i Lp8
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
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
Lp6:	.word Lv3
Lp8:	.word Lv5
Lp10:	.word Lt0
Lp11:	.word _5UTI4
Lp12:	.word _5ERET
Lp13:	.word 0
	.word 300
Lp16:	.word Lt1
Lp19:	.word Lt2
Lp22:	.word Lt3
Lp25:	.word Lt4
Lk0:
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd Lp28
	skp da gre sl
	jmp Ll39
	skp da ueq sl
	skp dd mlst st
	jmp Ll11
Ll39:
	saa 1
	sta i Lp8
	jmp Ll10
Ll11:
	saa 2
	sta i Lp8
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	sat 7
	copy dl
	ldd i Lp4
	skp da eql sl
	jmp Ll40
	skp dd ueq st
	jmp Ll13
Ll40:
	saa 1
	sta i Lp8
	jmp Ll12
Ll13:
	saa 2
	sta i Lp8
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	sat -3
	copy cm1 dl
	ldd i Lp4
	skp da gre sl
	jmp Ll41
	skp da ueq sl
	skp dt mgre sd
	jmp Ll15
Ll41:
	saa 1
	sta i Lp8
	jmp Ll14
Ll15:
	saa 2
	sta i Lp8
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp dl gre sa
	jmp Ll43
	skp da ueq sl
	skp dd mgre st
	jmp Ll42
Ll43:
	lda i Lp8
	sat 1
	skp da eql st
	jmp Ll17
Ll42:
	saa 1
	sta i Lp8
	jmp Ll16
Ll17:
	saa 2
	sta i Lp8
Ll16:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp42
	skp dl gre sa
	jmp Ll44
	skp da ueq sl
	skp dt mlst sd
	jmp Ll19
Ll44:
	ldd i Lp44
	copy sd dt
	copy sa dl
	ldd i Lp45
	jmp Lk1
Lp28:	.word 0
	.word 0
Lp31:	.word Lt5
Lp34:	.word Lt6
Lp37:	.word Lt7
Lp41:	.word Lt8
Lp42:	.word Lv1
Lp44:	.word Lv3
Lp45:	.word Lv2
Lk1:
	skp da gre sl
	jmp Ll45
	skp da ueq sl
	skp dd mlst st
	jmp Ll19
Ll45:
	saa 1
	sta i Lp47
	jmp Ll18
Ll19:
	saa 2
	sta i Lp47
Ll18:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	lda i Lp47
	.word 0154760
	std ,x 10
	jpl i Lp50
	jpl i Lp51
	ldd i Lp45
	copy sd dt
	copy sa dl
	ldd i Lp42
	skp da eql sl
	jmp Ll47
	skp dd ueq st
	jmp Ll46
Ll47:
	ldd i Lp44
	copy sd dt
	copy sa dl
	ldd i Lp45
	skp da eql sl
	jmp Ll48
	skp dd ueq st
	jmp Ll21
Ll48:
Ll46:
	saa 1
	sta i Lp47
	jmp Ll20
Ll21:
	saa 2
	sta i Lp47
Ll20:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp55
	stf ,x 7
	lda i Lp47
	.word 0154760
	std ,x 10
	jpl i Lp50
	jpl i Lp51
	ldd i Lp45
	copy sd dt
	copy sa dl
	ldd i Lp42
	skp dl gre sa
	jmp Ll49
	skp da ueq sl
	skp dd mgre st
	jmp Ll23
Ll49:
	saa 1
	sta i Lp47
	jmp Ll22
Ll23:
	saa 2
	sta i Lp47
Ll22:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp58
	stf ,x 7
	lda i Lp47
	.word 0154760
	std ,x 10
	jpl i Lp50
	jpl i Lp51
	ldd i Lp42
	rinc dd
	radd adc da
	sat -1
	copy cm1 dl
	std ,b -122
	ldd i Lp45
	radd st dd
	radd adc sl da
	copy sd dt
	copy sa dl
	ldd ,b -122
	skp dl gre sa
	jmp Ll50
	skp da ueq sl
	skp dt mlst sd
	jmp Ll25
Ll50:
	saa 1
	sta i Lp47
	jmp Ll24
Ll25:
	saa 2
	sta i Lp47
Ll24:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp61
	stf ,x 7
	lda i Lp47
	.word 0154760
	std ,x 10
	jpl i Lp50
	jpl i Lp51
	ldd i Lp42
	copy sd dt
	copy sa dl
	ldd i Lp45
	radd st dd
	radd adc sl da
	std ,b -122
	ldd i Lp44
	copy sd dt
	copy sa dl
	ldd ,b -122
	jmp Lk2
Lp47:	.word Lv5
Lp49:	.word Lt9
Lp50:	.word _5UTI4
Lp51:	.word _5ERET
Lp55:	.word Lt10
Lp58:	.word Lt11
Lp61:	.word Lt12
Lk2:
	skp dl gre sa
	jmp Ll51
	skp da ueq sl
	skp dt mlst sd
	jmp Ll27
Ll51:
	saa 1
	sta i Lp47
	jmp Ll26
Ll27:
	saa 2
	sta i Lp47
Ll26:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	lda i Lp47
	.word 0154760
	std ,x 10
	jpl i Lp50
	jpl i Lp51
	ldd i Lp67
	copy sd dt
	copy sa dl
	ldd i Lp68
	radd st dd
	radd adc sl da
	copy sd dt
	copy sa dl
	ldd i Lp69
	skp dl gre sa
	jmp Ll52
	skp da ueq sl
	skp dt mlst sd
	jmp Ll29
Ll52:
	saa 1
	sta i Lp47
	jmp Ll28
Ll29:
	saa 2
	sta i Lp47
Ll28:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp72
	stf ,x 7
	lda i Lp47
	.word 0154760
	std ,x 10
	jpl i Lp50
	jpl i Lp51
	ldd i Lp67
	copy sd dt
	copy sa dl
	ldd i Lp69
	skp da gre sl
	jmp Ll55
	skp da ueq sl
	skp dd mlst st
	jmp Ll53
Ll55:
	saa 1
	jmp Ll54
Ll53:
	saa 0
Ll54:
	sta i Lp75
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp76
	stf ,x 7
	lda i Lp75
	sta ,x 10
	jpl i Lp77
	jpl i Lp51
	ldd i Lp67
	copy sd dt
	copy sa dl
	ldd i Lp69
	skp da ueq sl
	skp dd eql st
	jmp Ll56
	saa 1
	jmp Ll57
Ll56:
	saa 0
Ll57:
	sta i Lp75
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp80
	stf ,x 7
	lda i Lp75
	sta ,x 10
	jpl i Lp77
	jpl i Lp51
	ldd i Lp67
	copy sd dt
	copy sa dl
	ldd i Lp69
	skp dl gre sa
	jmp Ll60
	skp da ueq sl
	skp dd mgre st
	jmp Ll58
Ll60:
	saa 1
	jmp Ll59
Ll58:
	saa 0
Ll59:
	sta i Lp75
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp83
	stf ,x 7
	lda i Lp75
	sta ,x 10
	jpl i Lp77
	jpl i Lp51
Ll30:
	ldd i Lp68
	copy sd dt
	copy sa dl
	ldd i Lp67
	jmp Lk3
Lp64:	.word Lt13
Lp67:	.word Lv2
Lp68:	.word Lv3
Lp69:	.word Lv1
Lp72:	.word Lt14
Lp75:	.word Lv7
Lp76:	.word Lt15
Lp77:	.word _5UTBO
Lp80:	.word Lt16
Lp83:	.word Lt17
Lk3:
	skp da gre sl
	jmp Ll61
	skp da ueq sl
	skp dd mlst st
	jmp Ll31
Ll61:
	rinc dd
	radd adc da
	std i Lp67
	jmp Ll30
Ll31:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp85
	stf ,x 7
	ldd i Lp67
	std ,x 10
	jpl i Lp86
	jpl i Lp87
Ll32:
	sat -1
	copy cm1 dl
	ldd i Lp67
	radd st dd
	radd adc sl da
	std i Lp67
	sat 3
	copy dl
	skp dl gre sa
	jmp Ll62
	skp da ueq sl
	skp dt mlst sd
	jmp Ll33
Ll62:
	jmp Ll32
Ll33:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp89
	stf ,x 7
	ldd i Lp67
	std ,x 10
	jpl i Lp86
	jpl i Lp87
	jpl i Lp90
Lp85:	.word Lt18
Lp86:	.word _5UTI4
Lp87:	.word _5ERET
Lp89:	.word Lt19
Lp90:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
Lt2:
	.word 0x4934
Lt3:
	.word 0x4934
Lt4:
	.word 0x4934
Lt5:
	.word 0x4934
Lt6:
	.word 0x4934
Lt7:
	.word 0x4934
Lt8:
	.word 0x4934
Lt9:
	.word 0x4934
Lt10:
	.word 0x4934
Lt11:
	.word 0x4934
Lt12:
	.word 0x4934
Lt13:
	.word 0x4934
Lt14:
	.word 0x4934
Lt15:
	.word 0x4c34
Lt16:
	.word 0x4c34
Lt17:
	.word 0x4c34
Lt18:
	.word 0x4931
	.word 0x3100
Lt19:
	.word 0x4931
	.word 0x3100
