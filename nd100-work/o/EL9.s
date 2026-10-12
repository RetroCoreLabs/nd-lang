# module EL9: ND-100 code for nd100-as, written by plancc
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
	aaa -60
	sta ,b -122
	ldx i Lp1
	lda ,x i Lp3
	.word 0154760
	ldt ,b -122
	rdiv st
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	lda i Lp1
	add i Lp6
	sta ,b -122
	lda i Lp8
	aaa -60
	sta ,b -121
	ldx ,b -122
	ldt Lp13
	lbyt
	swap cld sa dd
	ldt ,b -121
	rdiv st
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp12
	ldx i Lp1
	aax -1
	lda i Lp8
	aaa -66
	sta ,b -122
	lda ,x i Lp3
	.word 0154760
	ldt ,b -122
	rdiv st
	copy sd da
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
	jpl i Lp11
	jpl i Lp12
	lda i Lp8
	aaa 1
	sta ,b -122
	lda i Lp7
	sha 1
	sta ,b -121
	lda ,b -122
	.word 0154760
	ldx ,b -121
	ldt ,x i Lp3
	rdiv st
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
Lp10:	.word Lt0
Lp11:	.word _5UTI4
Lp12:	.word _5ERET
Lp13:	.word Lv2
Lp14:	.word Lt1
Lp15:	.word Lt2
Lp16:	.word Lt3
Lk0:
	jpl i Lp11
	jpl i Lp12
	lda i Lp8
	aaa 1
	ldx i Lp7
	aax 1
	.word 0154760
	ldt ,x i Lp3
	rdiv st
	sta i Lp9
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
	jpl i Lp11
	jpl i Lp12
	ldx i Lp1
	aax -1
	stx ,b -122
	ldx i Lp7
	ldt Lp20
	lbyt
	aaa 1
	ldx ,b -122
	ldt Lp13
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
	jpl i Lp11
	jpl i Lp12
	ldx i Lp1
	aax -1
	stx ,b -122
	ldx i Lp7
	lda ,x i Lp5
	aaa 1
	sta ,b -121
	ldx ,b -122
	lda ,x i Lp3
	sub ,b -121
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
	jpl i Lp11
	jpl i Lp12
	lda i Lp1
	add i Lp6
	ldx i Lp7
	aax 1
	sta ,b -122
	ldt Lp20
	lbyt
	sha 1
	ldx ,b -122
	ldt Lp13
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
	jpl i Lp11
	jpl i Lp12
	ldx i Lp1
	aax -1
	stx ,b -122
	ldx i Lp7
	aax 1
	lda ,x i Lp5
	sha 1
	ldx ,b -122
	add ,x i Lp3
	sta i Lp9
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
	jpl i Lp11
	jpl i Lp12
	ldx i Lp25
	aax -1
	stx ,b -122
	ldx i Lp26
	lda ,x i Lp27
	aaa 1
	jmp Lk1
Lp19:	.word Lt4
Lp20:	.word Lv1
Lp21:	.word Lt5
Lp22:	.word Lt6
Lp23:	.word Lt7
Lp24:	.word Lt8
Lp25:	.word Lv5
Lp26:	.word Lv7
Lp27:	.word Lv4
Lk1:
	ldx ,b -122
	mpy ,x i Lp28
	sta i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	ldx i Lp25
	aax -1
	lda i Lp33
	aaa 1
	sta ,b -122
	ldt Lp34
	lbyt
	sub ,b -122
	sta i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	lda i Lp33
	aaa 1
	ldx i Lp25
	mpy ,x i Lp28
	sta i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	lda i Lp25
	add i Lp37
	sta ,b -122
	lda i Lp33
	aaa 1
	ldx ,b -122
	add ,x i Lp28
	sta i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	ldx i Lp25
	aax -1
	lda i Lp33
	aaa 1
	ldt Lp34
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp39
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	lda i Lp25
	add i Lp37
	sta ,b -122
	lda i Lp33
	aaa 1
	ldx ,b -122
	ldt Lp34
	sta ,b -122
	lbyt
	mpy ,b -122
	sta i Lp29
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	ldx i Lp25
	aax -1
	stx ,b -122
	ldx i Lp37
	lda ,x i Lp27
	aaa 1
	copy sa dt
	ldx ,b -122
	jmp Lk2
Lp28:	.word Lv3
Lp29:	.word Lv9
Lp30:	.word Lt9
Lp31:	.word _5UTI4
Lp32:	.word _5ERET
Lp33:	.word Lv8
Lp34:	.word Lv2
Lp35:	.word Lt10
Lp36:	.word Lt11
Lp37:	.word Lv6
Lp38:	.word Lt12
Lp39:	.word Lt13
Lp40:	.word Lt14
Lk2:
	lda ,x i Lp28
	skp da lst st
	jmp Ll5
	lda i Lp29
	aaa 1
	sta i Lp29
Ll5:
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	ldx i Lp45
	aax -1
	stx ,b -122
	ldx i Lp46
	lda ,x i Lp28
	sha 1
	sta ,b -121
	ldx ,b -122
	ldt Lp34
	lbyt
	ldx ,b -121
	ldt Lp47
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da eql st
	jmp Ll7
	lda i Lp29
	aaa 1
	sta i Lp29
Ll7:
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	ldx i Lp45
	ldx ,x i Lp28
	ldt Lp34
	lbyt
	ldx i Lp46
	ldx ,x i Lp28
	ldt Lp47
	sta ,b -122
	lbyt
	copy sa dt
	lda ,b -122
	skp da eql st
	jmp Ll9
	lda i Lp29
	aaa 1
	sta i Lp29
Ll9:
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp51
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	ldx i Lp45
	aax -1
	lda ,x i Lp28
	ldx i Lp46
	ldx ,x i Lp28
	ldt ,x i Lp52
	skp da lst st
	jmp Ll11
	lda i Lp29
	aaa 1
	sta i Lp29
Ll11:
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp54
	stf ,x 7
	lda i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	ldx i Lp45
	aax -1
	stx ,b -122
	ldx i Lp46
	ldt Lp47
	lbyt
	aaa 1
	copy sa dt
	ldx ,b -122
	stt ,b -121
	ldt Lp34
	lbyt
	ldt ,b -121
	skp da mlst st
	jmp Ll13
	lda i Lp56
	aaa 1
	sta i Lp56
Ll13:
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp57
	jmp Lk3
Lp42:	.word Lt15
Lp45:	.word Lv5
Lp46:	.word Lv7
Lp47:	.word Lv1
Lp49:	.word Lt16
Lp51:	.word Lt17
Lp52:	.word Lv4
Lp54:	.word Lt18
Lp56:	.word Lv9
Lp57:	.word Lt19
Lk3:
	stf ,x 7
	lda i Lp56
	.word 0154760
	std ,x 10
	jpl i Lp58
	jpl i Lp59
	ldx i Lp46
	ldx ,x i Lp52
	aax -50
	lda ,x i Lp60
	ldx i Lp45
	ldx ,x i Lp60
	ldt ,x i Lp52
	skp dt lst sa
	jmp Ll15
	lda i Lp56
	aaa 1
	sta i Lp56
Ll15:
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp62
	stf ,x 7
	lda i Lp56
	.word 0154760
	std ,x 10
	jpl i Lp58
	jpl i Lp59
	jpl i Lp63
Lp58:	.word _5UTI4
Lp59:	.word _5ERET
Lp60:	.word Lv3
Lp62:	.word Lt20
Lp63:	.word _5QUIT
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
