# module EL7: ND-100 code for nd100-as, written by plancc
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
Lr0:			# CMP
Ll16:
	copy ad1 sl dx
	jpl i Lp0
	.word 9
	stz ,b -116
	saa 1
	sta ,b -115
	lda ,b -122
	add ,b -121
	aaa -1
	ldx ,b -121
	aax -1
	stx ,b -114
	copy sa dx
	ldt Lp1
	lbyt
	ldx ,b -114
	ldt Lp2
	sta ,b -114
	lbyt
	copy sa dt
	lda ,b -114
	skp da ueq st
	jmp Ll1
	lda ,b -116
	aaa 1
	sta ,b -116
Ll1:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	lda ,b -116
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda ,b -122
	add ,b -121
	aaa -1
	ldx ,b -121
	aax -1
	stx ,b -114
	copy sa dx
	ldt ,b -120
	lbyt
	ldx ,b -114
	ldt Lp2
	sta ,b -114
	lbyt
	copy sa dt
	lda ,b -114
	skp da ueq st
	jmp Ll3
	lda ,b -116
	aaa 1
	sta ,b -116
Ll3:
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda ,b -116
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda ,b -122
	add ,b -115
	copy sa dx
	ldt ,b -120
	lbyt
	ldx ,b -121
	ldt ,b -120
	sta ,b -114
	lbyt
	copy sa dt
	lda ,b -114
	skp da eql st
	jmp Ll5
	lda ,b -116
	aaa 1
	sta ,b -116
Ll5:
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda ,b -116
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda ,b -121
	add ,b -115
	sta ,b -114
	ldx ,b -122
	ldt Lp1
	lbyt
	ldx ,b -114
	ldt ,b -120
	sta ,b -114
	lbyt
	copy sa dt
	lda ,b -114
	skp da mlst st
	jmp Ll7
	lda ,b -116
	aaa 1
	sta ,b -116
Ll7:
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda ,b -116
	.word 0154760
	std ,x 10
	jmp Lk0
Lp0:	.word _5ENTR
Lp1:	.word Lv2
Lp2:	.word Lv1
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp8:	.word Lt1
Lp10:	.word Lt2
Lp12:	.word Lt3
Lk0:
	jpl i Lp5
	jpl i Lp6
	ldx ,b -115
	aax -1
	lda ,b -122
	sha 1
	sta ,b -114
	ldt ,b -120
	lbyt
	ldx ,b -114
	ldt Lp2
	sta ,b -114
	lbyt
	copy sa dt
	lda ,b -114
	skp da eql st
	jmp Ll9
	lda ,b -116
	aaa 1
	sta ,b -116
Ll9:
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda ,b -116
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	sta ,b -115
	ldt ,b -121
	skp dt gre sa
	jmp Ll13
Ll12:
	lda ,b -122
	add ,b -115
	aaa -1
	ldx ,b -115
	aax -1
	stx ,b -114
	copy sa dx
	ldt Lp1
	lbyt
	ldx ,b -114
	ldt ,b -120
	sta ,b -114
	lbyt
	copy sa dt
	lda ,b -114
	skp da ueq st
	jmp Ll15
	lda ,b -116
	aaa 1
	sta ,b -116
Ll15:
Ll14:
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -121
	skp dx eql st
	jmp Ll12
Ll13:
Ll10:
Ll11:
	ldx ,b -121
	aax 1
	stx ,b -114
	ldx ,b -122
	ldt ,b -120
	lbyt
	ldx ,b -114
	ldt ,b -120
	sta ,b -114
	lbyt
	add ,b -114
	sta ,b -115
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda ,b -115
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda ,b -122
	add ,b -121
	ldx ,b -115
	aax -1
	stx ,b -114
	copy sa dx
	ldt ,b -120
	lbyt
	ldx ,b -114
	ldt Lp2
	sta ,b -114
	lbyt
	copy cm1 ad1 sa da
	add ,b -114
	sta ,b -115
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda ,b -115
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda ,b -116
	jpl i Lp21
Lp16:	.word Lt4
Lp19:	.word Lt5
Lp20:	.word Lt6
Lp21:	.word _5LEAV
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
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp22
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp23
Ll19:
	lda i Lp23
	mpy Lp24
	ldx i Lp23
	sta ,x i Lp25
	copy sx da
	mpy Lp26
	sta ,b -122
	saa 60
	sub ,b -122
	ldx i Lp23
	sta ,x i Lp27
	copy ad1 sx da
	sta i Lp23
	sat 19
	skp dx eql st
	jmp Ll19
Ll20:
Ll17:
Ll18:
	saa 2
	sta i Lp23
	saa 3
	sta i Lp28
	saa 4
	sta i Lp29
	saa 70
	sta i Lp30
	stz i Lp31
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	saa 29
	swap cld sa dd
	ldt Lp32
	stf ,x 8
	jpl i Lp33
	jpl i Lp34
	sta i Lp31
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp34
	jpl i Lp37
Lp22:	.word _5INIT
Lp23:	.word Lv5
Lp24:	.word 3
Lp25:	.word Lv3
Lp26:	.word 3
Lp27:	.word Lv4
Lp28:	.word Lv6
Lp29:	.word Lv7
Lp30:	.word Lv8
Lp31:	.word Lv9
Lp32:	.word Lv1
Lp33:	.word Lr0
Lp34:	.word _5ERET
Lp35:	.word Lt7
Lp36:	.word _5UTI4
Lp37:	.word _5QUIT
Lt7:
	.word 0x4934
