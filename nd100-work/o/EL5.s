# module EL5: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# SA
	.word 0x4142
	.word 0x4344
	.word 0x4546
	.word 0x4748
	.word 0x494a
	.word 0x4b4c
	.word 0x4d4e
	.word 0x4f50
	.word 0x5152
	.word 0x5354
	.word 0x5556
	.word 0x5758
	.word 0x595a
	.word 0x6162
	.word 0x6364
Lv2:			# SB
	.word 0x4142
	.word 0x4344
	.word 0x4546
	.word 0x4748
	.word 0x494a
	.word 0x4b4c
	.word 0x4d4e
	.word 0x4f50
	.word 0x5152
	.word 0x5354
	.word 0x5556
	.word 0x5758
	.word 0x595a
	.word 0x6162
	.word 0x6364
Lv3:			# IA
	.space 20
Lv4:			# IB
	.space 20
Lv5:			# I
	.space 1
Lv6:			# J
	.space 1
Lv7:			# K
	.space 1
Lv8:			# X
	.space 1
Lv9:			# R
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
	stz i Lp1
Ll2:
	lda i Lp1
	mpy Lp2
	ldx i Lp1
	sta ,x i Lp3
	copy sx da
	mpy Lp4
	sta ,b -122
	saa 60
	sub ,b -122
	ldx i Lp1
	sta ,x i Lp5
	copy ad1 sx da
	sta i Lp1
	sat 19
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	saa 2
	sta i Lp1
	saa 3
	sta i Lp6
	saa 4
	sta i Lp7
	saa 70
	sta i Lp8
	stz i Lp9
	ldx i Lp1
	ldt Lp10
	lbyt
	ldx i Lp7
	ldt Lp11
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da ueq st
	jmp Ll5
	lda i Lp9
	aaa 1
	sta i Lp9
Ll5:
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	ldx i Lp7
	aax 1
	stx ,b -122
	ldx i Lp1
	ldt Lp10
	lbyt
	ldx ,b -122
	ldt Lp11
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da eql st
	jmp Ll7
	lda i Lp9
	aaa 1
	sta i Lp9
Ll7:
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda i Lp7
	sha 1
	sta ,b -122
	ldx i Lp1
	ldt Lp10
	lbyt
	ldx ,b -122
	ldt Lp11
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da mlst st
	jmp Ll9
	lda i Lp9
	aaa 1
	sta i Lp9
Ll9:
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda i Lp6
	add i Lp7
	aaa 1
	sta ,b -122
	ldx i Lp1
	ldt Lp10
	lbyt
	ldx ,b -122
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv5
Lp2:	.word 3
Lp3:	.word Lv3
Lp4:	.word 3
Lp5:	.word Lv4
Lp6:	.word Lv6
Lp7:	.word Lv7
Lp8:	.word Lv8
Lp9:	.word Lv9
Lp10:	.word Lv2
Lp11:	.word Lv1
Lp13:	.word Lt0
Lp14:	.word _5UTI4
Lp15:	.word _5ERET
Lp17:	.word Lt1
Lp19:	.word Lt2
Lk0:
	ldt Lp11
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp dt mlst sa
	jmp Ll11
	lda i Lp9
	aaa 1
	sta i Lp9
Ll11:
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	ldx i Lp1
	aax -1
	ldt Lp10
	lbyt
	ldx i Lp7
	ldt Lp11
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp dt mgre sa
	jmp Ll13
	lda i Lp9
	aaa 1
	sta i Lp9
Ll13:
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	ldx i Lp1
	aax -1
	stx ,b -122
	ldx i Lp7
	aax 1
	stx ,b -121
	ldx ,b -122
	ldt Lp10
	lbyt
	ldx ,b -121
	ldt Lp11
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da mgre st
	jmp Ll15
	lda i Lp9
	aaa 1
	sta i Lp9
Ll15:
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	ldx i Lp1
	aax -1
	lda i Lp7
	sha 1
	sta ,b -122
	ldt Lp10
	lbyt
	ldx ,b -122
	ldt Lp11
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da ueq st
	jmp Ll17
	lda i Lp9
	aaa 1
	sta i Lp9
Ll17:
Ll16:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	ldx i Lp1
	aax -1
	lda i Lp6
	add i Lp7
	aaa 1
	sta ,b -122
	ldt Lp10
	lbyt
	ldx ,b -122
	ldt Lp11
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da eql st
	jmp Ll19
	lda i Lp31
	aaa 1
	sta i Lp31
	jmp Lk1
Lp21:	.word Lt3
Lp25:	.word Lt4
Lp27:	.word Lt5
Lp29:	.word Lt6
Lp31:	.word Lv9
Lk1:
Ll19:
Ll18:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	lda i Lp35
	add i Lp36
	copy sa dx
	ldt Lp37
	lbyt
	ldx i Lp38
	ldt Lp39
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da mlst st
	jmp Ll21
	lda i Lp31
	aaa 1
	sta i Lp31
Ll21:
Ll20:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	lda i Lp35
	add i Lp36
	ldx i Lp38
	aax 1
	stx ,b -122
	copy sa dx
	ldt Lp37
	lbyt
	ldx ,b -122
	ldt Lp39
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp dt mlst sa
	jmp Ll23
	lda i Lp31
	aaa 1
	sta i Lp31
Ll23:
Ll22:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	lda i Lp35
	add i Lp36
	sta ,b -122
	lda i Lp38
	sha 1
	sta ,b -121
	ldx ,b -122
	ldt Lp37
	lbyt
	ldx ,b -121
	ldt Lp39
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp dt mgre sa
	jmp Ll25
	lda i Lp31
	aaa 1
	sta i Lp31
Ll25:
Ll24:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp45
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	lda i Lp35
	add i Lp36
	sta ,b -122
	lda i Lp36
	add i Lp38
	aaa 1
	sta ,b -121
	ldx ,b -122
	ldt Lp37
	lbyt
	ldx ,b -121
	ldt Lp39
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da mgre st
	jmp Ll27
	lda i Lp31
	aaa 1
	sta i Lp31
Ll27:
Ll26:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	jmp Lk2
Lp32:	.word Lt7
Lp33:	.word _5UTI4
Lp34:	.word _5ERET
Lp35:	.word Lv5
Lp36:	.word Lv6
Lp37:	.word Lv2
Lp38:	.word Lv7
Lp39:	.word Lv1
Lp41:	.word Lt8
Lp43:	.word Lt9
Lp45:	.word Lt10
Lk2:
	ldt Lp47
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	lda i Lp35
	add i Lp36
	aaa -1
	copy sa dx
	ldt Lp37
	lbyt
	ldx i Lp38
	ldt Lp39
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da ueq st
	jmp Ll29
	lda i Lp48
	aaa 1
	sta i Lp48
Ll29:
Ll28:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp52
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	lda i Lp35
	add i Lp36
	aaa -1
	ldx i Lp38
	aax 1
	stx ,b -122
	copy sa dx
	ldt Lp37
	lbyt
	ldx ,b -122
	ldt Lp39
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da eql st
	jmp Ll31
	lda i Lp48
	aaa 1
	sta i Lp48
Ll31:
Ll30:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp54
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	lda i Lp35
	add i Lp36
	aaa -1
	sta ,b -122
	lda i Lp38
	sha 1
	sta ,b -121
	ldx ,b -122
	ldt Lp37
	lbyt
	ldx ,b -121
	ldt Lp39
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da mlst st
	jmp Ll33
	lda i Lp48
	aaa 1
	sta i Lp48
Ll33:
Ll32:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp56
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	lda i Lp35
	add i Lp36
	aaa -1
	sta ,b -122
	lda i Lp36
	add i Lp38
	aaa 1
	sta ,b -121
	ldx ,b -122
	ldt Lp37
	lbyt
	ldx ,b -121
	ldt Lp39
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp dt mlst sa
	jmp Ll35
	lda i Lp48
	aaa 1
	sta i Lp48
Ll35:
Ll34:
	saa 1
	jmp Lk3
Lp47:	.word Lt11
Lp48:	.word Lv9
Lp52:	.word Lt12
Lp54:	.word Lt13
Lp56:	.word Lt14
Lk3:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp58
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	ldx i Lp61
	ldt Lp62
	lbyt
	sat 67
	skp da eql st
	jmp Ll37
	lda i Lp48
	aaa 1
	sta i Lp48
Ll37:
Ll36:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	lda i Lp61
	add i Lp65
	copy sa dx
	ldt Lp62
	lbyt
	sat 70
	skp da eql st
	jmp Ll39
	lda i Lp48
	aaa 1
	sta i Lp48
Ll39:
Ll38:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp67
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	ldx i Lp61
	ldt Lp62
	lbyt
	ldt i Lp68
	skp da eql st
	jmp Ll41
	lda i Lp48
	aaa 1
	sta i Lp48
Ll41:
Ll40:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp70
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	lda i Lp68
	ldx i Lp61
	ldt Lp62
	lbyt
	copy sa dt
	lda i Lp68
	skp da eql st
	jmp Ll43
	lda i Lp48
	aaa 1
	sta i Lp48
Ll43:
Ll42:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp72
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	lda i Lp61
	add i Lp65
	sta ,b -122
	lda i Lp68
	ldx ,b -122
	ldt Lp62
	lbyt
	copy sa dt
	lda i Lp68
	skp da eql st
	jmp Ll45
	lda i Lp48
	aaa 1
	sta i Lp48
Ll45:
Ll44:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp74
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	lda i Lp68
	aaa 1
	ldx i Lp61
	jmp Lk4
Lp58:	.word Lt15
Lp59:	.word _5UTI4
Lp60:	.word _5ERET
Lp61:	.word Lv5
Lp62:	.word Lv2
Lp64:	.word Lt16
Lp65:	.word Lv6
Lp67:	.word Lt17
Lp68:	.word Lv8
Lp70:	.word Lt18
Lp72:	.word Lt19
Lp74:	.word Lt20
Lk4:
	ldt Lp62
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp dt mlst sa
	jmp Ll47
	lda i Lp76
	aaa 1
	sta i Lp76
Ll47:
Ll46:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp77
	stf ,x 7
	lda i Lp76
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	lda i Lp68
	aaa 1
	copy sa dt
	ldx i Lp61
	stt ,b -122
	ldt Lp62
	lbyt
	ldt ,b -122
	skp da mlst st
	jmp Ll49
	lda i Lp76
	aaa 1
	sta i Lp76
Ll49:
Ll48:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp81
	stf ,x 7
	lda i Lp76
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	ldx i Lp61
	aax -1
	lda i Lp68
	aaa -4
	copy sa dt
	stt ,b -122
	ldt Lp62
	lbyt
	ldt ,b -122
	skp da ueq st
	jmp Ll51
	lda i Lp76
	aaa 1
	sta i Lp76
Ll51:
Ll50:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp83
	stf ,x 7
	lda i Lp76
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	lda i Lp61
	add i Lp65
	sta ,b -122
	lda i Lp68
	aaa 1
	copy sa dt
	ldx ,b -122
	stt ,b -121
	ldt Lp62
	lbyt
	ldt ,b -121
	skp da mlst st
	jmp Ll53
	lda i Lp76
	aaa 1
	sta i Lp76
Ll53:
Ll52:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp85
	stf ,x 7
	lda i Lp76
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	lda i Lp68
	aaa 1
	sta ,b -122
	lda i Lp61
	add i Lp65
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	ldt Lp62
	lbyt
	copy sa dt
	lda ,b -122
	skp dt mlst sa
	jmp Ll55
	lda i Lp76
	aaa 1
	sta i Lp76
Ll55:
Ll54:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp87
	stf ,x 7
	lda i Lp76
	.word 0154760
	std ,x 10
	jmp Lk5
Lp76:	.word Lv9
Lp77:	.word Lt21
Lp81:	.word Lt22
Lp83:	.word Lt23
Lp85:	.word Lt24
Lp87:	.word Lt25
Lk5:
	jpl i Lp88
	jpl i Lp89
	saa 67
	ldx i Lp90
	ldt Lp91
	lbyt
	copy sa dt
	saa 67
	skp da eql st
	jmp Ll57
	lda i Lp76
	aaa 1
	sta i Lp76
Ll57:
Ll56:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp93
	stf ,x 7
	lda i Lp76
	.word 0154760
	std ,x 10
	jpl i Lp88
	jpl i Lp89
	ldx i Lp90
	lda ,x i Lp94
	ldx i Lp95
	ldt ,x i Lp96
	skp dt gre sa
	jmp Ll59
	lda i Lp76
	aaa 1
	sta i Lp76
Ll59:
Ll58:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp98
	stf ,x 7
	lda i Lp76
	.word 0154760
	std ,x 10
	jpl i Lp88
	jpl i Lp89
	lda i Lp90
	add i Lp99
	ldx i Lp95
	aax 1
	stx ,b -122
	copy sa dx
	lda ,x i Lp94
	ldx ,b -122
	ldt ,x i Lp96
	skp da gre st
	jmp Ll61
	lda i Lp76
	aaa 1
	sta i Lp76
Ll61:
Ll60:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp101
	stf ,x 7
	lda i Lp76
	.word 0154760
	std ,x 10
	jpl i Lp88
	jpl i Lp89
	lda i Lp90
	add i Lp99
	aaa -1
	ldx i Lp95
	aax 1
	stx ,b -122
	copy sa dx
	lda ,x i Lp94
	ldx ,b -122
	ldt ,x i Lp96
	skp da ueq st
	jmp Ll63
	lda i Lp76
	aaa 1
	sta i Lp76
Ll63:
Ll62:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp103
	stf ,x 7
	lda i Lp76
	.word 0154760
	std ,x 10
	jpl i Lp88
	jpl i Lp89
	ldx i Lp90
	aax -1
	lda i Lp95
	sha 1
	sta ,b -122
	lda ,x i Lp94
	ldx ,b -122
	ldt ,x i Lp96
	skp da eql st
	jmp Ll65
	lda i Lp76
	aaa 1
	sta i Lp76
Ll65:
Ll64:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp105
	stf ,x 7
	lda i Lp76
	.word 0154760
	std ,x 10
	jmp Lk6
Lp88:	.word _5UTI4
Lp89:	.word _5ERET
Lp90:	.word Lv5
Lp91:	.word Lv2
Lp93:	.word Lt26
Lp94:	.word Lv3
Lp95:	.word Lv7
Lp96:	.word Lv4
Lp98:	.word Lt27
Lp99:	.word Lv6
Lp101:	.word Lt28
Lp103:	.word Lt29
Lp105:	.word Lt30
Lk6:
	jpl i Lp88
	jpl i Lp89
	lda i Lp90
	add i Lp99
	sta ,b -122
	lda i Lp95
	sha 1
	sta ,b -121
	ldx ,b -122
	lda ,x i Lp94
	ldx ,b -121
	ldt ,x i Lp96
	skp da lst st
	jmp Ll67
	lda i Lp109
	aaa 1
	sta i Lp109
Ll67:
Ll66:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp110
	stf ,x 7
	lda i Lp109
	.word 0154760
	std ,x 10
	jpl i Lp88
	jpl i Lp89
	lda i Lp95
	sha 1
	sta ,b -122
	ldx i Lp90
	lda ,x i Lp94
	ldx ,b -122
	ldt ,x i Lp96
	skp dt lst sa
	jmp Ll69
	lda i Lp109
	aaa 1
	sta i Lp109
Ll69:
Ll68:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp112
	stf ,x 7
	lda i Lp109
	.word 0154760
	std ,x 10
	jpl i Lp88
	jpl i Lp89
	lda i Lp90
	add i Lp99
	copy sa dx
	lda ,x i Lp94
	ldx i Lp95
	ldt ,x i Lp96
	skp dt gre sa
	jmp Ll71
	lda i Lp109
	aaa 1
	sta i Lp109
Ll71:
Ll70:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp114
	stf ,x 7
	lda i Lp109
	.word 0154760
	std ,x 10
	jpl i Lp88
	jpl i Lp89
	ldx i Lp90
	aax -1
	stx ,b -122
	ldx i Lp95
	aax 1
	stx ,b -121
	ldx ,b -122
	lda ,x i Lp94
	ldx ,b -121
	ldt ,x i Lp96
	skp da gre st
	jmp Ll73
	lda i Lp109
	aaa 1
	sta i Lp109
Ll73:
Ll72:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp116
	stf ,x 7
	lda i Lp109
	.word 0154760
	std ,x 10
	jpl i Lp88
	jpl i Lp89
	lda i Lp90
	add i Lp99
	ldx i Lp95
	aax 1
	stx ,b -122
	copy sa dx
	lda ,x i Lp94
	ldx ,b -122
	ldt Lp91
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da mlst st
	jmp Ll75
	lda i Lp109
	aaa 1
	sta i Lp109
Ll75:
Ll74:
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk7
Lp109:	.word Lv9
Lp110:	.word Lt31
Lp112:	.word Lt32
Lp114:	.word Lt33
Lp116:	.word Lt34
Lk7:
	saa 1
	swap cld sa dd
	ldt Lp118
	stf ,x 7
	lda i Lp109
	.word 0154760
	std ,x 10
	jpl i Lp119
	jpl i Lp120
	lda i Lp121
	add i Lp122
	ldx i Lp123
	aax 1
	stx ,b -122
	copy sa dx
	ldt Lp124
	lbyt
	ldx ,b -122
	ldt ,x i Lp125
	skp dt mlst sa
	jmp Ll77
	lda i Lp109
	aaa 1
	sta i Lp109
Ll77:
Ll76:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp127
	stf ,x 7
	lda i Lp109
	.word 0154760
	std ,x 10
	jpl i Lp119
	jpl i Lp120
	ldx i Lp121
	lda ,x i Lp125
	ldx i Lp123
	ldt Lp124
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da mlst st
	jmp Ll79
	lda i Lp109
	aaa 1
	sta i Lp109
Ll79:
Ll78:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp129
	stf ,x 7
	lda i Lp109
	.word 0154760
	std ,x 10
	jpl i Lp119
	jpl i Lp120
	jpl i Lp130
Lp118:	.word Lt35
Lp119:	.word _5UTI4
Lp120:	.word _5ERET
Lp121:	.word Lv5
Lp122:	.word Lv6
Lp123:	.word Lv7
Lp124:	.word Lv2
Lp125:	.word Lv3
Lp127:	.word Lt36
Lp129:	.word Lt37
Lp130:	.word _5QUIT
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
Lt24:
	.word 0x4934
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
Lt31:
	.word 0x4934
Lt32:
	.word 0x4934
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
