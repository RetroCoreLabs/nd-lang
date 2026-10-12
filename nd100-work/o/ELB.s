# module ELB: ND-100 code for nd100-as, written by plancc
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
	aax -1
	lda i Lp1
	mpy Lp10
	sta ,b -122
	ldt Lp11
	lbyt
	ldx ,b -122
	ldt Lp12
	sbyt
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
	ldx i Lp1
	aax 1
	lda i Lp6
	add i Lp7
	sta ,b -122
	ldt Lp11
	lbyt
	ldx ,b -122
	ldt Lp12
	sbyt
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
	jpl i Lp14
	jpl i Lp15
	ldx i Lp1
	aax -1
	lda i Lp1
	sha 1
	sta ,b -122
	lda ,x i Lp5
	ldx ,b -122
	sta ,x i Lp3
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
	ldx i Lp1
	aax -1
	lda i Lp6
	add i Lp7
	sta ,b -122
	ldt Lp11
	lbyt
	ldx ,b -122
	sta ,x i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	ldx i Lp7
	aax 1
	lda i Lp1
	mpy Lp19
	sta ,b -122
	lda ,x i Lp5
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
Lp10:	.word 5
Lp11:	.word Lv2
Lp12:	.word Lv1
Lp13:	.word Lt0
Lp14:	.word _5UTI4
Lp15:	.word _5ERET
Lp16:	.word Lt1
Lp17:	.word Lt2
Lp18:	.word Lt3
Lp19:	.word 5
Lk0:
	ldt Lp12
	sbyt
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
	jpl i Lp14
	jpl i Lp15
	ldx i Lp1
	aax -1
	stx ,b -122
	ldx i Lp7
	lda ,x i Lp3
	sha 1
	sta ,b -121
	ldx ,b -122
	ldt Lp11
	lbyt
	ldx ,b -121
	ldt Lp12
	sbyt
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
	jpl i Lp14
	jpl i Lp15
	ldx i Lp1
	aax -1
	stx ,b -122
	ldx i Lp7
	ldx ,x i Lp3
	aax 1
	stx ,b -121
	ldx ,b -122
	ldt Lp11
	lbyt
	ldx ,b -121
	ldt Lp12
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda i Lp1
	add i Lp6
	sta ,b -122
	ldx i Lp7
	lda ,x i Lp3
	sha 1
	sta ,b -121
	ldx ,b -122
	ldt Lp11
	lbyt
	ldx ,b -121
	ldt Lp12
	sbyt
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
	lda i Lp8
	aaa 1
	sta ,b -122
	ldx i Lp7
	lda ,x i Lp3
	sha 1
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	ldt Lp12
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	saa 29
	swap cld sa dd
	ldt Lp28
	stf ,x 10
	jpl i Lp29
	jpl i Lp34
	stz i Lp30
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	jmp Lk1
Lp20:	.word Lt4
Lp22:	.word _5ERET
Lp23:	.word Lt5
Lp24:	.word Lt6
Lp25:	.word Lt7
Lp26:	.word Lt8
Lp27:	.word Lt9
Lp28:	.word Lv1
Lp29:	.word _5UTBY
Lp30:	.word Lv5
Lk1:
	ldt Lp31
	stf ,x 7
	ldx i Lp30
	lda ,x i Lp32
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp33
	jpl i Lp22
	ldx i Lp30
	copy ad1 sx da
	sta i Lp30
	sat 9
	skp dx eql st
	jmp Ll6
Ll7:
Ll4:
Ll5:
	jpl i Lp35
Lp31:	.word Lt10
Lp32:	.word Lv3
Lp33:	.word _5UTI4
Lp34:	.word _5ERET
Lp35:	.word _5QUIT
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
	.word 0x4133
	.word 0x3000
Lt10:
	.word 0x4934
