# module HN3: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# CNT
	.space 1
Lv4:			# I
	.space 1
Lv5:			# A4
	.space 2
Lv6:			# B4
	.space 2
Lv7:			# BS
	.space 3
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
Lr1:			# ERRFIRST
Ll5:
	copy ad1 sl dx
	jpl i Lp4
	.word 1
	jmp Ll3
Ll4:
	copy sl dx
	stx ,b -122
	sta ,b -123
	sta i Lp6
	jmp i ,b -122
Ll3:
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl Ll4
	sta i Lp8
	jpl i Lp9
Lp4:	.word _5ENTR
Lp6:	.word Lv2
Lp7:	.word Lr0
Lp8:	.word Lv1
Lp9:	.word _5LEAV
Lr2:			# INSIDE
Ll10:
	copy ad1 sl dx
	jpl i Lp10
	.word 2
	jmp Ll6
Ll7:
	copy sl dx
	stx ,b -121
	sta ,b -123
	sat 7
	skp da ueq st
	jmp Ll9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	saa 2
	swap cld sa dd
	ldt Lp14
	stf ,x 10
	jpl i Lp15
	jpl i Lp16
Ll9:
Ll8:
	stz i Lp17
	jmp i ,b -121
Ll6:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp18
	jpl Ll7
	sta i Lp17
	jpl i Lp19
Lp10:	.word _5ENTR
Lp13:	.word Lt0
Lp14:	.word Lt1
Lp15:	.word _5UTBY
Lp16:	.word _5ERET
Lp17:	.word Lv1
Lp18:	.word Lr0
Lp19:	.word _5LEAV
Lt0:
	.word 0x4133
Lt1:
	.word 0x6261
	.word 0x6400
Lr3:			# EMPTY
Ll13:
	copy ad1 sl dx
	jpl i Lp20
	.word 1
	jmp Ll11
Ll12:
	copy sl dx
	stx ,b -122
	sta ,b -123
	jmp i ,b -122
Ll11:
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp22
	jpl Ll12
	sta i Lp23
	jpl i Lp24
Lp20:	.word _5ENTR
Lp22:	.word Lr0
Lp23:	.word Lv1
Lp24:	.word _5LEAV
Lr4:			# UNDER
Ll16:
	copy ad1 sl dx
	jpl i Lp25
	.word 1
	jmp Ll14
Ll15:
	copy sl dx
	stx ,b -122
	sta ,b -123
	lda i Lp27
	aaa 1
	sta i Lp27
	jmp i ,b -122
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp30
	jpl Ll15
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	saa 2
	swap cld sa dd
	ldt Lp32
	stf ,x 10
	jpl i Lp33
	jpl Ll15
	saa 5
	swap cld sa dd
	ldt Lp34
	ldx ,b -126
	stf ,x 6
	saa 5
	swap cld sa dd
	ldt Lp35
	stf ,x 9
	ldd Lp36
	jpl i Lp37
	jpl i Lp38
	ldd i Lp39
	ldx ,b -126
	std ,x 6
	ldd i Lp40
	jpl i Lp41
	jpl Ll15
	std i Lp40
	ldd i Lp39
	ldx ,b -126
	std ,x 6
	ldd i Lp40
	jpl i Lp42
	jpl Ll15
	std i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	ldd i Lp40
	std ,x 10
	jpl i Lp30
	jpl Ll15
	jpl i Lp44
Lp25:	.word _5ENTR
Lp27:	.word Lv3
Lp28:	.word Lt2
Lp29:	.word Lv1
Lp30:	.word _5UTI4
Lp31:	.word Lt3
Lp32:	.word Lt4
Lp33:	.word _5UTBY
Lp34:	.word Lt5
Lp35:	.word Lv7
Lp36:	.word 1
	.word 1
Lp37:	.word _5MOVE
Lp38:	.word _5ERET
Lp39:	.word Lv6
Lp40:	.word Lv5
Lp41:	.word _5IMU
Lp42:	.word _5IDV
Lp43:	.word Lt6
Lp44:	.word _5LEAV
Lt2:
	.word 0x4936
Lt3:
	.word 0x4133
Lt4:
	.word 0x7478
	.word 0x7400
Lt5:
	.word 0x6162
	.word 0x6364
	.word 0x6566
Lt6:
	.word 0x4938
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp45
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp46
	stz i Lp47
	jpl i Lp48
	jpl i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp50
	stf ,x 7
	lda i Lp51
	.word 0154760
	std ,x 10
	jpl i Lp52
	jpl i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp53
	stf ,x 7
	lda i Lp47
	.word 0154760
	std ,x 10
	jpl i Lp52
	jpl i Lp49
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp54
	jpl i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp55
	stf ,x 7
	lda i Lp51
	.word 0154760
	std ,x 10
	jpl i Lp52
	jpl i Lp49
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp54
	jpl i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp56
	stf ,x 7
	lda i Lp51
	.word 0154760
	std ,x 10
	jpl i Lp52
	jpl i Lp49
	jpl i Lp57
	jpl i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp58
	stf ,x 7
	lda i Lp51
	.word 0154760
	std ,x 10
	jpl i Lp73
	jpl i Lp49
	ldd Lp59
	std i Lp60
	ldd Lp61
	std i Lp62
	saa 3
	sta i Lp51
	jpl i Lp63
	jpl i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	saa 5
	swap cld sa dd
	ldt Lp65
	stf ,x 10
	jpl i Lp66
	jpl i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp67
	stf ,x 7
	lda i Lp46
	.word 0154760
	std ,x 10
	jpl i Lp73
	jpl i Lp49
	saa 1
	sta i Lp68
Ll17:
	lda i Lp68
	sat 4
	skp da lst st
	jmp Ll18
	jmp Ll19
Ll20:
	copy sl dx
	stx ,b -122
	jmp Lk5
Lp45:	.word _5INIT
Lp46:	.word Lv3
Lp47:	.word Lv2
Lp48:	.word Lr1
Lp49:	.word _5ERET
Lp50:	.word Lt7
Lp51:	.word Lv1
Lp52:	.word _5UTI4
Lp53:	.word Lt8
Lp54:	.word Lr2
Lp55:	.word Lt9
Lp56:	.word Lt10
Lp57:	.word Lr3
Lp58:	.word Lt11
Lp59:	.word 0
	.word 5
Lp60:	.word Lv5
Lp61:	.word 0
	.word 7
Lp62:	.word Lv6
Lp63:	.word Lr4
Lp64:	.word Lt12
Lp65:	.word Lv7
Lp66:	.word _5UTBY
Lp67:	.word Lt13
Lp68:	.word Lv4
Lk5:
	sta ,b -123
	lda i Lp46
	aaa 100
	sta i Lp46
	jmp i ,b -122
Ll19:
	lda i Lp68
	aaa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp71
	jpl Ll20
	sta i Lp51
	lda i Lp68
	aaa 1
	sta i Lp68
	jmp Ll17
Ll18:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp72
	stf ,x 7
	lda i Lp46
	.word 0154760
	std ,x 10
	jpl i Lp52
	jpl Ll20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp74
	stf ,x 7
	lda i Lp51
	.word 0154760
	std ,x 10
	jpl i Lp52
	jpl Ll20
	jpl i Lp75
Lp71:	.word Lr0
Lp72:	.word Lt14
Lp73:	.word _5UTI4
Lp74:	.word Lt15
Lp75:	.word _5QUIT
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
Lt12:
	.word 0x4136
Lt13:
	.word 0x4936
Lt14:
	.word 0x4936
Lt15:
	.word 0x4936
