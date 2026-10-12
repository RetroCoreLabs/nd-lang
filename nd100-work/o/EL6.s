# module EL6: ND-100 code for nd100-as, written by plancc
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
	add ,b -122
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda i Lp1
	add i Lp6
	aaa -1
	ldx i Lp7
	aax 1
	stx ,b -122
	copy sa dx
	ldt Lp10
	lbyt
	ldx ,b -122
	ldt Lp11
	sta ,b -122
	lbyt
	add ,b -122
	sta i Lp9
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
	jpl i Lp13
	jpl i Lp14
	lda i Lp1
	add i Lp6
	sta ,b -122
	lda i Lp7
	sha 1
	sta ,b -121
	ldx ,b -122
	ldt Lp10
	lbyt
	ldx ,b -121
	ldt Lp11
	sta ,b -122
	lbyt
	add ,b -122
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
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
	add ,b -122
	sta i Lp9
	saa 1
	ldx ,b -126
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
Lp12:	.word Lt0
Lp13:	.word _5UTI4
Lp14:	.word _5ERET
Lp15:	.word Lt1
Lp16:	.word Lt2
Lk0:
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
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
	add ,b -122
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda i Lp1
	add i Lp6
	copy sa dx
	ldt Lp10
	lbyt
	ldx i Lp7
	ldt Lp11
	sta ,b -122
	lbyt
	add ,b -122
	sta i Lp9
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
	jpl i Lp13
	jpl i Lp14
	ldx i Lp1
	aax -1
	ldt Lp10
	lbyt
	ldx i Lp7
	ldt Lp11
	sta ,b -122
	lbyt
	add ,b -122
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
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
	add ,b -122
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	ldx i Lp1
	ldt Lp10
	lbyt
	ldx i Lp7
	ldt Lp11
	sta ,b -122
	lbyt
	copy cm1 ad1 sa da
	add ,b -122
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda i Lp26
	add i Lp27
	jmp Lk1
Lp17:	.word Lt3
Lp20:	.word Lt4
Lp21:	.word Lt5
Lp22:	.word Lt6
Lp23:	.word Lt7
Lp24:	.word Lt8
Lp25:	.word Lv9
Lp26:	.word Lv5
Lp27:	.word Lv6
Lk1:
	aaa -1
	ldx i Lp28
	aax 1
	stx ,b -122
	copy sa dx
	ldt Lp29
	lbyt
	ldx ,b -122
	ldt Lp30
	sta ,b -122
	lbyt
	copy cm1 ad1 sa da
	add ,b -122
	sta i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp26
	add i Lp27
	sta ,b -122
	lda i Lp28
	sha 1
	sta ,b -121
	ldx ,b -122
	ldt Lp29
	lbyt
	ldx ,b -121
	ldt Lp30
	sta ,b -122
	lbyt
	copy cm1 ad1 sa da
	add ,b -122
	sta i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	ldx i Lp26
	aax -1
	stx ,b -122
	ldx i Lp28
	aax 1
	stx ,b -121
	ldx ,b -122
	ldt Lp29
	lbyt
	ldx ,b -121
	ldt Lp30
	sta ,b -122
	lbyt
	copy cm1 ad1 sa da
	add ,b -122
	sta i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp28
	sha 1
	sta ,b -122
	ldx i Lp26
	ldt Lp29
	lbyt
	ldx ,b -122
	ldt Lp30
	sta ,b -122
	lbyt
	copy cm1 ad1 sa da
	add ,b -122
	sta i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp26
	add i Lp27
	copy sa dx
	ldt Lp29
	lbyt
	ldx i Lp28
	ldt Lp30
	sta ,b -122
	lbyt
	copy cm1 ad1 sa da
	add ,b -122
	sta i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	jmp Lk2
Lp28:	.word Lv7
Lp29:	.word Lv2
Lp30:	.word Lv1
Lp31:	.word Lt9
Lp32:	.word _5UTI4
Lp33:	.word _5ERET
Lp34:	.word Lt10
Lp35:	.word Lt11
Lp36:	.word Lt12
Lp37:	.word Lt13
Lk2:
	stf ,x 7
	lda i Lp38
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	ldx i Lp41
	aax -1
	ldt Lp29
	lbyt
	ldx i Lp28
	ldt Lp30
	sta ,b -122
	lbyt
	copy cm1 ad1 sa da
	add ,b -122
	sta i Lp38
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp38
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	ldx i Lp28
	aax 1
	stx ,b -122
	ldx i Lp41
	ldt Lp29
	lbyt
	ldx ,b -122
	ldt Lp30
	sta ,b -122
	lbyt
	copy cm1 ad1 sa da
	add ,b -122
	sta i Lp38
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	lda i Lp38
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	ldx i Lp41
	ldt Lp29
	lbyt
	ldx i Lp28
	ldt Lp30
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp38
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp44
	stf ,x 7
	lda i Lp38
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp41
	add i Lp45
	aaa -1
	ldx i Lp28
	aax 1
	stx ,b -122
	copy sa dx
	ldt Lp29
	lbyt
	ldx ,b -122
	ldt Lp30
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp38
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp46
	stf ,x 7
	lda i Lp38
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp41
	add i Lp45
	sta ,b -122
	lda i Lp28
	sha 1
	sta ,b -121
	ldx ,b -122
	ldt Lp29
	lbyt
	ldx ,b -121
	ldt Lp30
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp38
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp47
	stf ,x 7
	lda i Lp38
	jmp Lk3
Lp38:	.word Lv9
Lp41:	.word Lv5
Lp42:	.word Lt14
Lp43:	.word Lt15
Lp44:	.word Lt16
Lp45:	.word Lv6
Lp46:	.word Lt17
Lp47:	.word Lt18
Lk3:
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	ldx i Lp41
	aax -1
	stx ,b -122
	ldx i Lp50
	aax 1
	stx ,b -121
	ldx ,b -122
	ldt Lp51
	lbyt
	ldx ,b -121
	ldt Lp52
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp38
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp53
	stf ,x 7
	lda i Lp38
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	lda i Lp50
	sha 1
	sta ,b -122
	ldx i Lp41
	ldt Lp51
	lbyt
	ldx ,b -122
	ldt Lp52
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp38
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp54
	stf ,x 7
	lda i Lp38
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	lda i Lp41
	add i Lp45
	copy sa dx
	ldt Lp51
	lbyt
	ldx i Lp50
	ldt Lp52
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp38
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp55
	stf ,x 7
	lda i Lp38
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	ldx i Lp41
	aax -1
	ldt Lp51
	lbyt
	ldx i Lp50
	ldt Lp52
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp38
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp56
	stf ,x 7
	lda i Lp38
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	ldx i Lp50
	aax 1
	stx ,b -122
	ldx i Lp41
	ldt Lp51
	lbyt
	ldx ,b -122
	ldt Lp52
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp38
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp57
	stf ,x 7
	lda i Lp38
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	ldx i Lp59
	lda ,x i Lp60
	jmp Lk4
Lp48:	.word _5UTI4
Lp49:	.word _5ERET
Lp50:	.word Lv7
Lp51:	.word Lv2
Lp52:	.word Lv1
Lp53:	.word Lt19
Lp54:	.word Lt20
Lp55:	.word Lt21
Lp56:	.word Lt22
Lp57:	.word Lt23
Lp58:	.word Lv9
Lp59:	.word Lv5
Lp60:	.word Lv3
Lk4:
	ldx i Lp50
	add ,x i Lp61
	sta i Lp58
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp62
	stf ,x 7
	lda i Lp58
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	lda i Lp59
	add i Lp65
	aaa -1
	ldx i Lp50
	aax 1
	stx ,b -122
	copy sa dx
	lda ,x i Lp60
	ldx ,b -122
	add ,x i Lp61
	sta i Lp58
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp66
	stf ,x 7
	lda i Lp58
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	lda i Lp59
	add i Lp65
	sta ,b -122
	lda i Lp50
	sha 1
	sta ,b -121
	ldx ,b -122
	lda ,x i Lp60
	ldx ,b -121
	add ,x i Lp61
	sta i Lp58
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp67
	stf ,x 7
	lda i Lp58
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	ldx i Lp59
	aax -1
	stx ,b -122
	ldx i Lp50
	aax 1
	stx ,b -121
	ldx ,b -122
	lda ,x i Lp60
	ldx ,b -121
	add ,x i Lp61
	sta i Lp58
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp68
	stf ,x 7
	lda i Lp58
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	lda i Lp50
	sha 1
	sta ,b -122
	ldx i Lp59
	lda ,x i Lp60
	ldx ,b -122
	add ,x i Lp61
	sta i Lp58
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp69
	stf ,x 7
	lda i Lp58
	.word 0154760
	std ,x 10
	jpl i Lp48
	jpl i Lp49
	lda i Lp59
	add i Lp65
	copy sa dx
	lda ,x i Lp60
	ldx i Lp50
	add ,x i Lp61
	sta i Lp58
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp70
	stf ,x 7
	lda i Lp58
	.word 0154760
	std ,x 10
	jpl i Lp63
	jpl i Lp64
	ldx i Lp59
	lda ,x i Lp60
	jmp Lk5
Lp61:	.word Lv4
Lp62:	.word Lt24
Lp63:	.word _5UTI4
Lp64:	.word _5ERET
Lp65:	.word Lv6
Lp66:	.word Lt25
Lp67:	.word Lt26
Lp68:	.word Lt27
Lp69:	.word Lt28
Lp70:	.word Lt29
Lk5:
	ldx i Lp71
	sub ,x i Lp61
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp73
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp63
	jpl i Lp64
	lda i Lp76
	add i Lp65
	aaa -1
	ldx i Lp71
	aax 1
	stx ,b -122
	copy sa dx
	lda ,x i Lp77
	ldx ,b -122
	sub ,x i Lp61
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp78
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp63
	jpl i Lp64
	lda i Lp76
	add i Lp65
	sta ,b -122
	lda i Lp71
	sha 1
	sta ,b -121
	ldx ,b -122
	lda ,x i Lp77
	ldx ,b -121
	sub ,x i Lp61
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp79
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp63
	jpl i Lp64
	ldx i Lp76
	aax -1
	stx ,b -122
	ldx i Lp71
	aax 1
	stx ,b -121
	ldx ,b -122
	lda ,x i Lp77
	ldx ,b -121
	sub ,x i Lp61
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp80
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp63
	jpl i Lp64
	lda i Lp71
	sha 1
	sta ,b -122
	ldx i Lp76
	lda ,x i Lp77
	ldx ,b -122
	sub ,x i Lp61
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp81
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp63
	jpl i Lp64
	lda i Lp76
	add i Lp65
	copy sa dx
	lda ,x i Lp77
	ldx i Lp71
	sub ,x i Lp61
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp82
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp74
	jpl i Lp75
	ldx i Lp76
	jmp Lk6
Lp71:	.word Lv7
Lp72:	.word Lv9
Lp73:	.word Lt30
Lp74:	.word _5UTI4
Lp75:	.word _5ERET
Lp76:	.word Lv5
Lp77:	.word Lv3
Lp78:	.word Lt31
Lp79:	.word Lt32
Lp80:	.word Lt33
Lp81:	.word Lt34
Lp82:	.word Lt35
Lk6:
	lda ,x i Lp77
	ldx i Lp71
	mpy ,x i Lp83
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp84
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp74
	jpl i Lp75
	lda i Lp76
	add i Lp87
	aaa -1
	ldx i Lp71
	aax 1
	stx ,b -122
	copy sa dx
	lda ,x i Lp77
	ldx ,b -122
	mpy ,x i Lp83
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp88
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp74
	jpl i Lp75
	lda i Lp76
	add i Lp87
	sta ,b -122
	lda i Lp71
	sha 1
	sta ,b -121
	ldx ,b -122
	lda ,x i Lp77
	ldx ,b -121
	mpy ,x i Lp83
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp89
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp74
	jpl i Lp75
	ldx i Lp76
	aax -1
	stx ,b -122
	ldx i Lp71
	aax 1
	stx ,b -121
	ldx ,b -122
	lda ,x i Lp77
	ldx ,b -121
	mpy ,x i Lp83
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp90
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp74
	jpl i Lp75
	lda i Lp71
	sha 1
	sta ,b -122
	ldx i Lp76
	lda ,x i Lp77
	ldx ,b -122
	mpy ,x i Lp83
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp91
	stf ,x 7
	lda i Lp72
	.word 0154760
	std ,x 10
	jpl i Lp74
	jpl i Lp75
	lda i Lp76
	add i Lp87
	copy sa dx
	lda ,x i Lp77
	ldx i Lp71
	mpy ,x i Lp83
	sta i Lp72
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp92
	stf ,x 7
	lda i Lp93
	.word 0154760
	std ,x 10
	jpl i Lp85
	jpl i Lp86
	lda i Lp94
	ldx i Lp95
	jmp Lk7
Lp83:	.word Lv4
Lp84:	.word Lt36
Lp85:	.word _5UTI4
Lp86:	.word _5ERET
Lp87:	.word Lv6
Lp88:	.word Lt37
Lp89:	.word Lt38
Lp90:	.word Lt39
Lp91:	.word Lt40
Lp92:	.word Lt41
Lp93:	.word Lv9
Lp94:	.word Lv8
Lp95:	.word Lv5
Lk7:
	ldt Lp96
	lbyt
	copy cm1 ad1 sa da
	add i Lp94
	sta i Lp93
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp97
	stf ,x 7
	lda i Lp93
	.word 0154760
	std ,x 10
	jpl i Lp85
	jpl i Lp86
	ldx i Lp95
	ldt Lp96
	lbyt
	mpy i Lp94
	sta i Lp93
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp100
	stf ,x 7
	lda i Lp93
	.word 0154760
	std ,x 10
	jpl i Lp85
	jpl i Lp86
	lda i Lp94
	aaa 1
	ldx i Lp95
	ldt Lp96
	sta ,b -122
	lbyt
	copy cm1 ad1 sa da
	add ,b -122
	sta i Lp93
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp101
	stf ,x 7
	lda i Lp93
	.word 0154760
	std ,x 10
	jpl i Lp85
	jpl i Lp86
	lda i Lp94
	aaa 1
	sta ,b -122
	lda i Lp95
	add i Lp87
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	ldt Lp96
	lbyt
	copy cm1 ad1 sa da
	add ,b -122
	sta i Lp93
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp102
	stf ,x 7
	lda i Lp93
	.word 0154760
	std ,x 10
	jpl i Lp85
	jpl i Lp86
	lda i Lp94
	aaa 1
	ldx i Lp95
	aax -1
	ldt Lp96
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp93
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp103
	stf ,x 7
	lda i Lp93
	.word 0154760
	std ,x 10
	jpl i Lp85
	jpl i Lp86
	ldx i Lp95
	ldt Lp96
	lbyt
	sub i Lp94
	sta i Lp93
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp104
	stf ,x 7
	lda i Lp93
	.word 0154760
	std ,x 10
	jpl i Lp85
	jpl i Lp86
	lda i Lp95
	add i Lp105
	sta ,b -122
	lda i Lp94
	aaa 1
	sta ,b -121
	jmp Lk8
Lp96:	.word Lv2
Lp97:	.word Lt42
Lp100:	.word Lt43
Lp101:	.word Lt44
Lp102:	.word Lt45
Lp103:	.word Lt46
Lp104:	.word Lt47
Lp105:	.word Lv6
Lk8:
	ldx ,b -122
	ldt Lp96
	lbyt
	sub ,b -121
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
	jpl i Lp108
	jpl i Lp109
	ldx i Lp110
	ldt Lp96
	lbyt
	swap cld sa dd
	ldx i Lp111
	ldt Lp112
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
	ldt Lp113
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp108
	jpl i Lp109
	lda i Lp110
	add i Lp105
	ldx i Lp111
	aax 1
	stx ,b -122
	copy sa dx
	ldt Lp96
	lbyt
	swap cld sa dd
	ldx ,b -122
	ldt Lp112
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
	ldt Lp114
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp108
	jpl i Lp109
	ldx i Lp110
	ldt Lp96
	lbyt
	swap cld sa dd
	ldx i Lp111
	ldt Lp112
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	rdiv st
	copy sd da
	sta i Lp106
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp115
	stf ,x 7
	lda i Lp106
	.word 0154760
	std ,x 10
	jpl i Lp108
	jpl i Lp109
	jpl i Lp116
Lp106:	.word Lv9
Lp107:	.word Lt48
Lp108:	.word _5UTI4
Lp109:	.word _5ERET
Lp110:	.word Lv5
Lp111:	.word Lv7
Lp112:	.word Lv1
Lp113:	.word Lt49
Lp114:	.word Lt50
Lp115:	.word Lt51
Lp116:	.word _5QUIT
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
Lt12:
	.word 0x4936
Lt13:
	.word 0x4936
Lt14:
	.word 0x4936
Lt15:
	.word 0x4936
Lt16:
	.word 0x4936
Lt17:
	.word 0x4936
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
