# module EL8: ND-100 code for nd100-as, written by plancc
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
	ldx i Lp7
	aax 1
	ldt ,x i Lp3
	skp da lst st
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
	ldt Lp11
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp7
	sha 1
	sta ,b -122
	lda i Lp8
	ldx ,b -122
	ldt ,x i Lp3
	skp da lst st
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
	ldt Lp15
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp8
	aaa 1
	ldx i Lp7
	aax 1
	ldt ,x i Lp3
	skp da lst st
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
	ldt Lp17
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp8
	aaa 1
	sta ,b -122
	lda i Lp7
	sha 1
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	ldt ,x i Lp3
	skp da lst st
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
	ldt Lp19
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp1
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
Lp11:	.word Lt0
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp15:	.word Lt1
Lp17:	.word Lt2
Lp19:	.word Lt3
Lk0:
	add i Lp6
	copy sa dx
	lda ,x i Lp3
	ldt i Lp8
	skp da lst st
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
	ldt Lp21
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	ldx i Lp1
	aax -1
	lda ,x i Lp3
	ldt i Lp8
	skp da lst st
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
	ldt Lp25
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	ldx i Lp1
	aax -1
	lda i Lp8
	aaa 1
	copy sa dt
	lda ,x i Lp3
	skp da lst st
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
	ldt Lp27
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp1
	add i Lp6
	sta ,b -122
	lda i Lp8
	aaa 1
	copy sa dt
	ldx ,b -122
	lda ,x i Lp3
	skp da lst st
	jmp Ll19
	lda i Lp9
	aaa 1
	sta i Lp9
Ll19:
Ll18:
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
	jpl i Lp12
	jpl i Lp13
	lda i Lp8
	aaa 1
	copy sa dt
	ldx i Lp1
	lda ,x i Lp3
	skp da lst st
	jmp Ll21
	lda i Lp9
	aaa 1
	sta i Lp9
Ll21:
Ll20:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp1
	add i Lp6
	copy sa dx
	lda ,x i Lp32
	sat 15
	skp da eql st
	jmp Ll23
	lda i Lp9
	aaa 1
	sta i Lp34
Ll23:
Ll22:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	jmp Lk1
Lp21:	.word Lt4
Lp25:	.word Lt5
Lp27:	.word Lt6
Lp29:	.word Lt7
Lp31:	.word Lt8
Lp32:	.word Lv3
Lp34:	.word Lv9
Lp35:	.word Lt9
Lk1:
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	ldx i Lp38
	aax -1
	lda ,x i Lp32
	sat 3
	skp da eql st
	jmp Ll25
	lda i Lp34
	aaa 1
	sta i Lp34
Ll25:
Ll24:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	ldx i Lp41
	aax 1
	saa 12
	ldt ,x i Lp32
	skp da eql st
	jmp Ll27
	lda i Lp34
	aaa 1
	sta i Lp34
Ll27:
Ll26:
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
	jpl i Lp36
	jpl i Lp37
	lda i Lp41
	sha 1
	sta ,b -122
	saa 24
	ldx ,b -122
	ldt ,x i Lp32
	skp da eql st
	jmp Ll29
	lda i Lp34
	aaa 1
	sta i Lp34
Ll29:
Ll28:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp45
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	ldx i Lp41
	aax 1
	lda i Lp46
	ldt Lp47
	lbyt
	copy sa dt
	lda i Lp46
	skp dt mlst sa
	jmp Ll31
	lda i Lp34
	aaa 1
	sta i Lp34
Ll31:
Ll30:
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
	jpl i Lp36
	jpl i Lp37
	lda i Lp38
	add i Lp50
	copy sa dx
	ldt Lp47
	lbyt
	ldt i Lp46
	skp dt mlst sa
	jmp Ll33
	lda i Lp34
	aaa 1
	sta i Lp34
Ll33:
Ll32:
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
	jpl i Lp36
	jpl i Lp37
	ldx i Lp38
	aax -1
	ldt Lp47
	lbyt
	ldt i Lp46
	skp da mlst st
	jmp Ll35
	lda i Lp34
	aaa 1
	sta i Lp54
	jmp Lk2
Lp36:	.word _5UTI4
Lp37:	.word _5ERET
Lp38:	.word Lv5
Lp40:	.word Lt10
Lp41:	.word Lv7
Lp43:	.word Lt11
Lp45:	.word Lt12
Lp46:	.word Lv8
Lp47:	.word Lv2
Lp49:	.word Lt13
Lp50:	.word Lv6
Lp52:	.word Lt14
Lp54:	.word Lv9
Lk2:
Ll35:
Ll34:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp55
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	ldx i Lp38
	aax -1
	ldt Lp47
	lbyt
	sat 66
	skp da eql st
	jmp Ll37
	lda i Lp54
	aaa 1
	sta i Lp54
Ll37:
Ll36:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp59
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	lda i Lp46
	aaa 1
	ldx i Lp41
	aax 1
	ldt Lp47
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp dt mlst sa
	jmp Ll39
	lda i Lp54
	aaa 1
	sta i Lp54
Ll39:
Ll38:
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
	jpl i Lp36
	jpl i Lp37
	ldx i Lp41
	aax 1
	lda i Lp46
	sub ,x i Lp62
	sta i Lp54
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp63
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	lda i Lp41
	sha 1
	sta ,b -122
	lda i Lp46
	ldx ,b -122
	sub ,x i Lp62
	sta i Lp54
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
	jpl i Lp36
	jpl i Lp37
	lda i Lp41
	sha 1
	copy sa dx
	lda ,x i Lp62
	add i Lp46
	sta i Lp54
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp65
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	ldx i Lp41
	aax 1
	lda ,x i Lp62
	add i Lp46
	sta i Lp54
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp66
	stf ,x 7
	lda i Lp54
	.word 0154760
	std ,x 10
	jmp Lk3
Lp55:	.word Lt15
Lp59:	.word Lt16
Lp61:	.word Lt17
Lp62:	.word Lv3
Lp63:	.word Lt18
Lp64:	.word Lt19
Lp65:	.word Lt20
Lp66:	.word Lt21
Lk3:
	jpl i Lp67
	jpl i Lp68
	ldx i Lp69
	aax 1
	lda ,x i Lp62
	mpy i Lp70
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp72
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	lda i Lp69
	sha 1
	copy sa dx
	lda ,x i Lp62
	mpy i Lp70
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp73
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	lda i Lp74
	add i Lp75
	copy sa dx
	lda ,x i Lp62
	sub i Lp70
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp76
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	ldx i Lp74
	aax -1
	lda ,x i Lp62
	sub i Lp70
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp77
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	lda i Lp70
	aaa 1
	sta ,b -122
	lda i Lp69
	sha 1
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	sub ,x i Lp62
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp78
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	lda i Lp70
	aaa 1
	ldx i Lp69
	aax 1
	sub ,x i Lp62
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp79
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	ldx i Lp74
	aax -1
	lda i Lp70
	aaa 1
	add ,x i Lp62
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp80
	jmp Lk4
Lp67:	.word _5UTI4
Lp68:	.word _5ERET
Lp69:	.word Lv7
Lp70:	.word Lv8
Lp71:	.word Lv9
Lp72:	.word Lt22
Lp73:	.word Lt23
Lp74:	.word Lv5
Lp75:	.word Lv6
Lp76:	.word Lt24
Lp77:	.word Lt25
Lp78:	.word Lt26
Lp79:	.word Lt27
Lp80:	.word Lt28
Lk4:
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	lda i Lp74
	add i Lp75
	sta ,b -122
	lda i Lp70
	aaa 1
	ldx ,b -122
	mpy ,x i Lp83
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp84
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	lda i Lp74
	add i Lp75
	sta ,b -122
	lda i Lp70
	aaa 1
	sta ,b -121
	ldx ,b -122
	lda ,x i Lp83
	sub ,b -121
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp85
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	lda i Lp70
	aaa 1
	sta ,b -122
	ldx i Lp74
	lda ,x i Lp83
	sub ,b -122
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp86
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	lda i Lp70
	aaa 1
	ldx i Lp74
	ldt Lp87
	sta ,b -122
	lbyt
	add ,b -122
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp88
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	lda i Lp70
	aaa 1
	sta ,b -122
	lda i Lp74
	add i Lp75
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	ldt Lp87
	lbyt
	add ,b -122
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp89
	stf ,x 7
	lda i Lp71
	.word 0154760
	std ,x 10
	jpl i Lp67
	jpl i Lp68
	ldx i Lp74
	ldt Lp87
	lbyt
	add i Lp70
	sta i Lp71
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp90
	stf ,x 7
	lda i Lp91
	.word 0154760
	std ,x 10
	jmp Lk5
Lp83:	.word Lv3
Lp84:	.word Lt29
Lp85:	.word Lt30
Lp86:	.word Lt31
Lp87:	.word Lv2
Lp88:	.word Lt32
Lp89:	.word Lt33
Lp90:	.word Lt34
Lp91:	.word Lv9
Lk5:
	jpl i Lp92
	jpl i Lp93
	lda i Lp94
	add i Lp95
	copy sa dx
	ldt Lp87
	lbyt
	add i Lp96
	sta i Lp91
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp97
	stf ,x 7
	lda i Lp91
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	ldx i Lp94
	aax -1
	ldt Lp87
	lbyt
	add i Lp96
	sta i Lp91
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp98
	stf ,x 7
	lda i Lp91
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	saa 5
	ldx i Lp94
	ldt Lp87
	lbyt
	copy cm1 ad1 sa da
	aaa 5
	sta i Lp91
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp99
	stf ,x 7
	lda i Lp91
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	lda i Lp94
	add i Lp95
	sta ,b -122
	lda i Lp96
	ldx ,b -122
	ldt Lp87
	lbyt
	copy cm1 ad1 sa da
	add i Lp96
	sta i Lp91
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp100
	stf ,x 7
	lda i Lp91
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	ldx i Lp94
	aax -1
	lda i Lp96
	ldt Lp87
	lbyt
	copy cm1 ad1 sa da
	add i Lp96
	sta i Lp91
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp101
	stf ,x 7
	lda i Lp91
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	lda i Lp94
	add i Lp95
	copy sa dx
	ldt Lp87
	lbyt
	mpy i Lp96
	sta i Lp91
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp102
	stf ,x 7
	lda i Lp91
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	ldx i Lp94
	ldt Lp87
	lbyt
	ldx i Lp103
	ldt Lp104
	jmp Lk6
Lp92:	.word _5UTI4
Lp93:	.word _5ERET
Lp94:	.word Lv5
Lp95:	.word Lv6
Lp96:	.word Lv8
Lp97:	.word Lt35
Lp98:	.word Lt36
Lp99:	.word Lt37
Lp100:	.word Lt38
Lp101:	.word Lt39
Lp102:	.word Lt40
Lp103:	.word Lv7
Lp104:	.word Lv1
Lk6:
	sta ,b -122
	lbyt
	add ,b -122
	ldx i Lp95
	ldt Lp105
	sta ,b -122
	lbyt
	add ,b -122
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp107
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	ldx i Lp94
	ldt Lp105
	lbyt
	sha 8
	aax 1
	ldt Lp104
	sta ,b -122
	lbyt
	add ,b -122
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp110
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	lda i Lp94
	add i Lp95
	copy sa dx
	ldt Lp105
	lbyt
	add i Lp96
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp111
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	ldx i Lp94
	aax -1
	ldt Lp105
	lbyt
	mpy i Lp96
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp112
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	ldx i Lp94
	ldt Lp105
	lbyt
	aaa 1
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp113
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	lda i Lp94
	add i Lp95
	copy sa dx
	ldt Lp105
	lbyt
	aaa -1
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp114
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp92
	jpl i Lp93
	ldx i Lp103
	aax 1
	lda i Lp96
	.word 0154760
	ldt ,x i Lp115
	rdiv st
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	jmp Lk7
Lp105:	.word Lv2
Lp106:	.word Lv9
Lp107:	.word Lt41
Lp110:	.word Lt42
Lp111:	.word Lt43
Lp112:	.word Lt44
Lp113:	.word Lt45
Lp114:	.word Lt46
Lp115:	.word Lv3
Lk7:
	ldt Lp116
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp119
	add i Lp120
	copy sa dx
	lda ,x i Lp115
	.word 0154760
	ldt i Lp121
	rdiv st
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp122
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp119
	add i Lp120
	copy sa dx
	ldt Lp105
	lbyt
	swap cld sa dd
	sat 7
	rdiv st
	copy sd da
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp123
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp121
	aaa 1
	.word 0154760
	ldx i Lp119
	ldt Lp105
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	rdiv st
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp124
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp125
	sha 1
	sta ,b -122
	ldx i Lp119
	lda ,x i Lp115
	.word 0154760
	ldx ,b -122
	ldt ,x i Lp126
	rdiv st
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp127
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	lda i Lp119
	add i Lp120
	ldx i Lp125
	aax 1
	stx ,b -122
	copy sa dx
	lda ,x i Lp115
	.word 0154760
	ldx ,b -122
	ldt ,x i Lp126
	rdiv st
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp128
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp117
	jpl i Lp118
	jpl i Lp129
Lp116:	.word Lt47
Lp117:	.word _5UTI4
Lp118:	.word _5ERET
Lp119:	.word Lv5
Lp120:	.word Lv6
Lp121:	.word Lv8
Lp122:	.word Lt48
Lp123:	.word Lt49
Lp124:	.word Lt50
Lp125:	.word Lv7
Lp126:	.word Lv4
Lp127:	.word Lt51
Lp128:	.word Lt52
Lp129:	.word _5QUIT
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
	.word 0x4936
Lt19:
	.word 0x4936
Lt20:
	.word 0x4936
Lt21:
	.word 0x4936
Lt22:
	.word 0x4936
Lt23:
	.word 0x4936
Lt24:
	.word 0x4936
Lt25:
	.word 0x4936
Lt26:
	.word 0x4936
Lt27:
	.word 0x4936
Lt28:
	.word 0x4936
Lt29:
	.word 0x4936
Lt30:
	.word 0x4936
Lt31:
	.word 0x4936
Lt32:
	.word 0x4936
Lt33:
	.word 0x4936
Lt34:
	.word 0x4936
Lt35:
	.word 0x4936
Lt36:
	.word 0x4936
Lt37:
	.word 0x4936
Lt38:
	.word 0x4936
Lt39:
	.word 0x4936
Lt40:
	.word 0x4936
Lt41:
	.word 0x4936
Lt42:
	.word 0x4936
Lt43:
	.word 0x4936
Lt44:
	.word 0x4936
Lt45:
	.word 0x4936
Lt46:
	.word 0x4936
Lt47:
	.word 0x4936
Lt48:
	.word 0x4936
Lt49:
	.word 0x4936
Lt50:
	.word 0x4936
Lt51:
	.word 0x4936
Lt52:
	.word 0x4936
