# module HN4: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# CNT
	.space 1
Lv4:			# X
	.space 1
Lr0:			# MAYFAIL
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	sat 5
	skp dt lst sa
	jmp Ll1
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -122
	aaa 1
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word _5ERET
Lp3:	.word _5LEAV
Lr1:			# WR
Ll3:
	copy ad1 sl dx
	jpl i Lp4
	.word 1
	saa 77
	sta ,b -122
	jpl i Lp5
Lp4:	.word _5ENTR
Lp5:	.word _5LEAV
Lr2:			# KEEPA
Ll6:
	copy ad1 sl dx
	jpl i Lp6
	.word 2
	lda ,b -122
	sta i Lp7
	jmp Ll4
Ll5:
	copy sl dx
	stx ,b -121
	sta ,b -123
	lda i Lp9
	aaa 1
	sta i Lp9
	jmp i ,b -121
Ll4:
	lda i Lp7
	aaa 1
	sta i Lp10
	jpl i Lp11
Lp6:	.word _5ENTR
Lp7:	.word Lv1
Lp9:	.word Lv3
Lp10:	.word Lv2
Lp11:	.word _5LEAV
Lr3:			# KEEPT
Ll9:
	copy ad1 sl dx
	jpl i Lp12
	.word 2
	lda i Lp13
	.word 0154760
	ldt i Lp14
	rdiv st
	sta i Lp15
	jmp Ll7
Ll8:
	copy sl dx
	stx ,b -121
	sta ,b -123
	lda i Lp17
	aaa 1
	sta i Lp17
	jmp i ,b -121
Ll7:
	lda i Lp15
	add i Lp14
	sta i Lp13
	jpl i Lp18
Lp12:	.word _5ENTR
Lp13:	.word Lv1
Lp14:	.word Lv2
Lp15:	.word Lv4
Lp17:	.word Lv3
Lp18:	.word _5LEAV
Lr4:			# KEEPZ
Ll12:
	copy ad1 sl dx
	jpl i Lp19
	.word 1
	stz i Lp20
	jmp Ll10
Ll11:
	copy sl dx
	stx ,b -122
	sta ,b -123
	lda i Lp22
	aaa 1
	sta i Lp22
	jmp i ,b -122
Ll10:
	lda i Lp20
	sta i Lp23
	jpl i Lp24
Lp19:	.word _5ENTR
Lp20:	.word Lv1
Lp22:	.word Lv3
Lp23:	.word Lv2
Lp24:	.word _5LEAV
Lr5:			# KEEPX
Ll15:
	copy ad1 sl dx
	jpl i Lp25
	.word 1
	jpl i Lp26
	jpl i Lp27
	ldx ,b -126
	lda ,x 6
	sta i Lp28
	jmp Ll13
Ll14:
	copy sl dx
	stx ,b -122
	sta ,b -123
	lda i Lp30
	aaa 1
	sta i Lp30
	jmp i ,b -122
Ll13:
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp31
	jpl Ll14
	sta i Lp32
	jpl i Lp33
Lp25:	.word _5ENTR
Lp26:	.word Lr1
Lp27:	.word _5ERET
Lp28:	.word Lv1
Lp30:	.word Lv3
Lp31:	.word Lr0
Lp32:	.word Lv2
Lp33:	.word _5LEAV
Lr6:			# ENTRYA
Ll18:
	copy ad1 sl dx
	jpl i Lp34
	.word 1
	jmp Ll16
Ll17:
	copy sl dx
	stx ,b -122
	sta ,b -123
	aaa 1
	sta i Lp36
	jmp i ,b -122
Ll16:
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp37
	jpl Ll17
	sta i Lp38
	jpl i Lp39
Lp34:	.word _5ENTR
Lp36:	.word Lv2
Lp37:	.word Lr0
Lp38:	.word Lv1
Lp39:	.word _5LEAV
Lr7:			# ENTRYX
Ll21:
	copy ad1 sl dx
	jpl i Lp40
	.word 1
	jmp Ll19
Ll20:
	copy sl dx
	stx ,b -122
	sta ,b -123
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp42
	jpl i Lp43
	sta i Lp44
	jmp i ,b -122
Ll19:
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp42
	jpl Ll20
	sta i Lp45
	jpl i Lp46
Lp40:	.word _5ENTR
Lp42:	.word Lr0
Lp43:	.word _5ERET
Lp44:	.word Lv2
Lp45:	.word Lv1
Lp46:	.word _5LEAV
Lr8:			# BEHIND
Ll24:
	copy ad1 sl dx
	jpl i Lp47
	.word 2
	jmp Ll22
Ll23:
	copy sl dx
	stx ,b -121
	sta ,b -123
	lda i Lp49
	aaa 1
	sta i Lp49
	jmp i ,b -121
Ll22:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp50
	jpl Ll23
	sta i Lp51
	aaa 1
	sta i Lp52
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp50
	jpl Ll23
	sta i Lp53
	lda i Lp49
	aaa 2
	sta i Lp49
	jpl i Lp54
Lp47:	.word _5ENTR
Lp49:	.word Lv3
Lp50:	.word Lr0
Lp51:	.word Lv1
Lp52:	.word Lv2
Lp53:	.word Lv4
Lp54:	.word _5LEAV
Lr9:			# WAITS
Ll29:
	copy ad1 sl dx
	jpl i Lp55
	.word 5
	lda i Lp56
	aaa 1
	sta ,b -121
	lda i Lp57
	aaa -2
	sta ,b -120
	lda ,b -121
	sub ,b -120
	sta ,b -122
	jmp Ll25
Ll26:
	copy sl dx
	stx ,b -121
	sta ,b -123
	lda i Lp59
	aaa 1
	sta i Lp59
	jmp i ,b -121
Ll25:
	lda i Lp56
	aaa 3
	sta ,b -120
	lda i Lp57
	aaa -4
	sta ,b -119
	lda ,b -120
	sub ,b -119
	sta i Lp60
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp61
	jpl Ll26
	sta i Lp56
	jmp Ll27
Ll28:
	copy sl dx
	stx ,b -120
	sta ,b -123
	lda i Lp59
	aaa 2
	sta i Lp59
	jmp i ,b -120
Ll27:
	lda i Lp56
	aaa 5
	sta ,b -119
	lda i Lp57
	aaa -6
	sta ,b -118
	lda ,b -119
	sub ,b -118
	sta i Lp60
	jpl i Lp63
Lp55:	.word _5ENTR
Lp56:	.word Lv1
Lp57:	.word Lv2
Lp59:	.word Lv3
Lp60:	.word Lv4
Lp61:	.word Lr0
Lp63:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp64
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp65
	saa 9
	sta i Lp66
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp67
	jpl i Lp68
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp69
	stf ,x 7
	lda i Lp66
	.word 0154760
	std ,x 10
	jpl i Lp70
	jpl i Lp68
	saa 40
	sta i Lp71
	saa 8
	sta i Lp66
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp72
	jpl i Lp68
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
	jpl i Lp70
	jpl i Lp68
	jpl i Lp74
	jpl i Lp68
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp75
	stf ,x 7
	lda i Lp66
	.word 0154760
	std ,x 10
	jpl i Lp70
	jpl i Lp68
	jpl i Lp76
	jpl i Lp68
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
	jpl i Lp70
	jpl i Lp68
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp78
	stf ,x 7
	lda i Lp66
	.word 0154760
	std ,x 10
	jpl i Lp85
	jpl i Lp86
	jpl i Lp79
	jpl i Lp86
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp80
	stf ,x 7
	lda i Lp66
	.word 0154760
	std ,x 10
	jpl i Lp85
	jpl i Lp86
	jpl i Lp81
	jpl i Lp86
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp82
	stf ,x 7
	lda i Lp66
	.word 0154760
	std ,x 10
	jpl i Lp85
	jpl i Lp86
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp87
	jpl i Lp86
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	jmp Lk10
Lp64:	.word _5INIT
Lp65:	.word Lv3
Lp66:	.word Lv2
Lp67:	.word Lr2
Lp68:	.word _5ERET
Lp69:	.word Lt0
Lp70:	.word _5UTI4
Lp71:	.word Lv1
Lp72:	.word Lr3
Lp73:	.word Lt1
Lp74:	.word Lr4
Lp75:	.word Lt2
Lp76:	.word Lr5
Lp77:	.word Lt3
Lp78:	.word Lt4
Lp79:	.word Lr6
Lp80:	.word Lt5
Lp81:	.word Lr7
Lp82:	.word Lt6
Lp83:	.word Lr8
Lk10:
	swap cld sa dd
	ldt Lp84
	stf ,x 7
	lda i Lp66
	.word 0154760
	std ,x 10
	jpl i Lp70
	jpl i Lp68
	saa 8
	ldx ,b -126
	sta ,x 6
	jpl i Lp83
	jpl i Lp68
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp88
	stf ,x 7
	lda i Lp66
	.word 0154760
	std ,x 10
	jpl i Lp70
	jpl i Lp68
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp89
	stf ,x 7
	lda i Lp65
	.word 0154760
	std ,x 10
	jpl i Lp70
	jpl i Lp68
	jpl i Lp90
	jpl i Lp68
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp91
	stf ,x 7
	lda i Lp92
	.word 0154760
	std ,x 10
	jpl i Lp70
	jpl i Lp68
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp93
	stf ,x 7
	lda i Lp65
	.word 0154760
	std ,x 10
	jpl i Lp70
	jpl i Lp68
	jpl i Lp94
Lp84:	.word Lt7
Lp85:	.word _5UTI4
Lp86:	.word _5ERET
Lp87:	.word Lr8
Lp88:	.word Lt8
Lp89:	.word Lt9
Lp90:	.word Lr9
Lp91:	.word Lt10
Lp92:	.word Lv4
Lp93:	.word Lt11
Lp94:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
Lt3:
	.word 0x4936
Lt4:
	.word 0x4936
Lt5:
	.word 0x4936
Lt6:
	.word 0x4936
Lt7:
	.word 0x4936
Lt8:
	.word 0x4936
Lt9:
	.word 0x4936
Lt10:
	.word 0x4936
Lt11:
	.word 0x4936
