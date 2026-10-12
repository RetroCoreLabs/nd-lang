# module LU: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# R4
	.space 2
Lv2:			# Q4
	.space 2
Lv3:			# U
	.space 1
Lv4:			# U2
	.space 1
Lv5:			# B
	.space 1
Lv6:			# B2
	.space 1
Lv7:			# V
	.space 1
Lv8:			# W
	.space 1
Lv9:			# A4
	.space 2
Lv10:			# X4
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
	ldd Lp1
	std i Lp2
	ldd Lp3
	std i Lp4
	lda Lp5
	sta i Lp6
	saa 3
	sta i Lp7
	saa -5
	sta i Lp8
	ldd Lp9
	std i Lp10
	lda Lp11
	sta i Lp12
	saa 9
	sta i Lp13
	lda i Lp8
	.word 0154760
	std ,b -122
	lda i Lp6
	swap cld sa dd
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp14
	jpl i Lp15
	copy sd da
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp6
	swap cld sa dd
	ldt i Lp8
	rdiv st
	copy sd da
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp8
	.word 0154760
	std ,b -122
	lda i Lp6
	swap cld sa dd
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp20
	jpl i Lp15
	copy sd da
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp6
	swap cld sa dd
	std ,b -122
	lda i Lp7
	swap cld sa dd
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp20
	jpl i Lp15
	copy sd da
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp6
	swap cld sa dd
	sat 7
	rdiv st
	copy sd da
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 1
	.word 24464
Lp2:	.word Lv1
Lp3:	.word 0
	.word 7
Lp4:	.word Lv2
Lp5:	.word 60000
Lp6:	.word Lv3
Lp7:	.word Lv4
Lp8:	.word Lv8
Lp9:	.word 1
	.word 34464
Lp10:	.word Lv9
Lp11:	.word 200
Lp12:	.word Lv5
Lp13:	.word Lv6
Lp14:	.word _5IDV
Lp15:	.word _5ERET
Lp16:	.word Lv7
Lp17:	.word Lt0
Lp18:	.word _5UTI4
Lp19:	.word Lt1
Lp20:	.word _5IMOD
Lp21:	.word Lt2
Lp22:	.word Lt3
Lp23:	.word Lt4
Lk0:
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp12
	swap cld sa dd
	ldt i Lp8
	rdiv st
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp12
	swap cld sa dd
	ldt i Lp8
	rdiv st
	copy sd da
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp12
	swap cld sa dd
	sat 7
	rdiv st
	copy sd da
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp8
	.word 0154760
	ldt i Lp12
	rdiv st
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp12
	swap cld sa dd
	ldt i Lp13
	rdiv st
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp12
	swap cld sa dd
	ldt i Lp13
	rdiv st
	copy sd da
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp32
	swap cld sa dd
	sat 7
	rdiv st
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jmp Lk1
Lp26:	.word Lt5
Lp27:	.word Lt6
Lp28:	.word Lt7
Lp29:	.word Lt8
Lp30:	.word Lt9
Lp31:	.word Lt10
Lp32:	.word Lv3
Lp33:	.word Lt11
Lp34:	.word Lv7
Lk1:
	jpl i Lp35
	jpl i Lp36
	lda i Lp37
	.word 0154760
	sat 7
	rdiv st
	copy sd da
	sta i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp35
	jpl i Lp36
	ldd i Lp39
	copy sd dt
	copy sa dl
	ldd i Lp40
	skp da mgre sl
	jmp Ll22
	skp da ueq sl
	skp dt mgre sd
	jmp Ll1
Ll22:
	saa 1
	sta i Lp34
	jmp Ll0
Ll1:
	saa 2
	sta i Lp34
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp35
	jpl i Lp36
	ldd i Lp39
	copy sd dt
	copy sa dl
	ldd i Lp40
	skp dl mgre sa
	jmp Ll23
	skp da ueq sl
	skp dd mgre st
	jmp Ll3
Ll23:
	saa 1
	sta i Lp34
	jmp Ll2
Ll3:
	saa 2
	sta i Lp34
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp46
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp35
	jpl i Lp36
	ldd i Lp39
	copy sd dt
	copy sa dl
	ldd i Lp40
	skp da eql sl
	jmp Ll24
	skp dd ueq st
	jmp Ll5
Ll24:
	saa 1
	sta i Lp34
	jmp Ll4
Ll5:
	saa 2
	sta i Lp34
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp35
	jpl i Lp36
	ldd i Lp40
	skp mgre sa
	jmp Ll25
	skp da ueq
	skp mlst sd
	jmp Ll7
Ll25:
	saa 1
	sta i Lp34
	jmp Ll6
Ll7:
	saa 2
	sta i Lp34
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp52
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp35
	jpl i Lp36
	ldd i Lp40
	jmp Lk2
Lp35:	.word _5UTI4
Lp36:	.word _5ERET
Lp37:	.word Lv8
Lp38:	.word Lt12
Lp39:	.word Lv2
Lp40:	.word Lv1
Lp43:	.word Lt13
Lp46:	.word Lt14
Lp49:	.word Lt15
Lp52:	.word Lt16
Lk2:
	jan Ll26
	skp da ueq
	skp dd mlst
	jmp Ll9
Ll26:
	saa 1
	sta i Lp54
	jmp Ll8
Ll9:
	saa 2
	sta i Lp54
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp56
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp35
	jpl i Lp36
	ldd i Lp40
	skp mgre sa
	jmp Ll27
	skp da ueq
	skp dd mgre
	jmp Ll11
Ll27:
	saa 1
	sta i Lp54
	jmp Ll10
Ll11:
	saa 2
	sta i Lp54
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp61
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp35
	jpl i Lp36
	ldd i Lp40
	jan Ll28
	skp da ueq
	skp mgre sd
	jmp Ll13
Ll28:
	saa 1
	sta i Lp54
	jmp Ll12
Ll13:
	saa 2
	sta i Lp54
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp35
	jpl i Lp36
	ldd i Lp40
	jaf Ll29
	skp dd ueq
	jmp Ll15
Ll29:
	saa 1
	sta i Lp54
	jmp Ll14
Ll15:
	saa 2
	sta i Lp54
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp67
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp35
	jpl i Lp36
	ldd i Lp40
	copy sd dt
	copy sa dl
	ldd i Lp68
	skp da mgre sl
	jmp Ll30
	skp da ueq sl
	skp dd mlst st
	jmp Ll17
Ll30:
	saa 1
	sta i Lp54
	jmp Ll16
Ll17:
	saa 2
	sta i Lp54
Ll16:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp71
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp35
	jpl i Lp36
	ldd i Lp40
	rinc dd
	radd adc da
	std ,b -122
	ldd i Lp39
	copy sd dt
	copy sa dl
	ldd ,b -122
	skp dl mgre sa
	jmp Ll31
	skp da ueq sl
	skp dt mlst sd
	jmp Ll19
Ll31:
	saa 1
	jmp Lk3
Lp54:	.word Lv7
Lp56:	.word Lt17
Lp61:	.word Lt18
Lp64:	.word Lt19
Lp67:	.word Lt20
Lp68:	.word Lv9
Lp71:	.word Lt21
Lk3:
	sta i Lp54
	jmp Ll18
Ll19:
	saa 2
	sta i Lp54
Ll18:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp74
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp75
	jpl i Lp76
	ldd i Lp77
	copy sd dt
	copy sa dl
	ldd Lp78
	skp da mgre sl
	jmp Ll32
	skp da ueq sl
	skp dd mlst st
	jmp Ll21
Ll32:
	saa 1
	sta i Lp54
	jmp Ll20
Ll21:
	saa 2
	sta i Lp54
Ll20:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp81
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp75
	jpl i Lp76
	jpl i Lp82
Lp74:	.word Lt22
Lp75:	.word _5UTI4
Lp76:	.word _5ERET
Lp77:	.word Lv1
Lp78:	.word 0
	.word 5
Lp81:	.word Lt23
Lp82:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
Lt5:
	.word 0x4937
Lt6:
	.word 0x4937
Lt7:
	.word 0x4937
Lt8:
	.word 0x4937
Lt9:
	.word 0x4937
Lt10:
	.word 0x4937
Lt11:
	.word 0x4937
Lt12:
	.word 0x4937
Lt13:
	.word 0x4934
Lt14:
	.word 0x4934
Lt15:
	.word 0x4934
Lt16:
	.word 0x4934
Lt17:
	.word 0x4934
Lt18:
	.word 0x4934
Lt19:
	.word 0x4934
Lt20:
	.word 0x4934
Lt21:
	.word 0x4934
Lt22:
	.word 0x4934
Lt23:
	.word 0x4934
