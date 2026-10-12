# module DA10: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# M1
	.space 1
Lv2:			# B1
	.space 3
Lv3:			# M2
	.space 1
Lv4:			# B6
	.word 0x0078
	.word 0x797a
Lv5:			# M3
	.space 1
Lv6:			# C2
	.space 7
Lv7:			# M4
	.space 1
Lv8:			# C3
	.space 4
Lv9:			# M5
	.space 1
Lv10:			# B7
	.space 3
Lv11:			# M6
	.space 1
Lv12:			# I
	.space 1
Lv13:			# J
	.space 1
Lv14:			# K
	.space 1
Lr0:			# AT
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 5
	ldx ,b -119
	ldt ,b -122
	lbyt
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# LO
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 4
	lda ,b -121
	mpy Lp3
	add ,b -120
	jpl i Lp4
Lp2:	.word _5ENTR
Lp3:	.word 100
Lp4:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp5
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	sta i Lp6
	saa 2
	sta i Lp7
	saa 3
	sta i Lp8
	saa 4
	sta i Lp9
	saa 5
	sta i Lp10
	saa 6
	sta i Lp11
	saa 2
	sta i Lp12
	saa 3
	sta i Lp13
	saa 97
	sax 1
	ldt Lp14
	sbyt
	saa 98
	sax 4
	ldt Lp14
	sbyt
	saa 99
	ldx i Lp12
	ldt Lp14
	sbyt
	aax 1
	saa 100
	ldt Lp14
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	saa 4
	copy sa dd
	saa 1
	ldt Lp14
	stf ,x 10
	jpl i Lp16
	jpl i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	saa 3
	copy sa dd
	saa 1
	ldt Lp19
	stf ,x 10
	jpl i Lp16
	jpl i Lp17
	ldx i Lp12
	ldt Lp19
	lbyt
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp17
	saa 101
	sax 5
	ldt Lp23
	sbyt
	saa 102
	sax 16
	ldt Lp23
	sbyt
	lda i Lp12
	sha 2
	add i Lp13
	sta ,b -122
	saa 103
	ldx ,b -122
	ldt Lp23
	sbyt
	sax 5
	ldt Lp23
	lbyt
	sax 16
	ldt Lp23
	sta ,b -122
	lbyt
	add ,b -122
	sta ,b -122
	lda i Lp12
	sha 2
	add i Lp13
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	ldt Lp23
	lbyt
	add ,b -122
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	jmp Lk2
Lp5:	.word _5INIT
Lp6:	.word Lv1
Lp7:	.word Lv3
Lp8:	.word Lv5
Lp9:	.word Lv7
Lp10:	.word Lv9
Lp11:	.word Lv11
Lp12:	.word Lv12
Lp13:	.word Lv13
Lp14:	.word Lv2
Lp15:	.word Lt0
Lp16:	.word _5UTBY
Lp17:	.word _5ERET
Lp18:	.word Lt1
Lp19:	.word Lv4
Lp20:	.word Lv14
Lp21:	.word Lt2
Lp22:	.word _5UTI4
Lp23:	.word Lv6-2
Lp24:	.word Lt3
Lk2:
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp17
	saa 104
	sax 1
	ldt Lp27
	sbyt
	saa 105
	sax 6
	ldt Lp27
	sbyt
	sax 1
	ldt Lp27
	lbyt
	sax 6
	ldt Lp27
	sta ,b -122
	lbyt
	add ,b -122
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp17
	saa 106
	sax 3
	ldt Lp29
	sbyt
	saa 107
	sax 7
	ldt Lp29
	sbyt
	ldx i Lp13
	aax 1
	saa 108
	ldt Lp29
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	saa 7
	copy sa dd
	saa 3
	ldt Lp29
	stf ,x 10
	jpl i Lp16
	jpl i Lp17
	saa 4
	copy sa dd
	saa 1
	ldt Lp14
	ldx ,b -126
	stf ,x 6
	saa 4
	sta ,x 9
	jpl i Lp32
	jpl i Lp17
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp17
	saa 7
	copy sa dd
	saa 3
	ldt Lp29
	ldx ,b -126
	stf ,x 6
	saa 7
	sta ,x 9
	jpl i Lp32
	jpl i Lp17
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp17
	saa 4
	copy sa dd
	saa 1
	ldt Lp14
	ldx ,b -126
	stf ,x 6
	jpl i Lp40
	jpl i Lp17
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	lda i Lp37
	.word 0154760
	std ,x 10
	jmp Lk3
Lp27:	.word Lv8
Lp28:	.word Lt4
Lp29:	.word Lv10-1
Lp30:	.word Lt5
Lp32:	.word Lr0
Lp33:	.word Lt6
Lp34:	.word Lt7
Lp35:	.word Lr1
Lp36:	.word Lt8
Lp37:	.word Lv14
Lk3:
	jpl i Lp38
	jpl i Lp39
	saa 7
	copy sa dd
	saa 3
	ldt Lp29
	ldx ,b -126
	stf ,x 6
	jpl i Lp35
	jpl i Lp39
	sta i Lp37
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	lda i Lp37
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp43
	add i Lp44
	add i Lp45
	add i Lp46
	add i Lp47
	add i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	jpl i Lp49
Lp38:	.word _5UTI4
Lp39:	.word _5ERET
Lp40:	.word Lr1
Lp41:	.word Lt9
Lp42:	.word Lt10
Lp43:	.word Lv1
Lp44:	.word Lv3
Lp45:	.word Lv5
Lp46:	.word Lv7
Lp47:	.word Lv9
Lp48:	.word Lv11
Lp49:	.word _5QUIT
Lt0:
	.word 0x4134
Lt1:
	.word 0x4133
Lt2:
	.word 0x4934
Lt3:
	.word 0x4934
Lt4:
	.word 0x4934
Lt5:
	.word 0x4135
Lt6:
	.word 0x4934
Lt7:
	.word 0x4934
Lt8:
	.word 0x4935
Lt9:
	.word 0x4935
Lt10:
	.word 0x4934
