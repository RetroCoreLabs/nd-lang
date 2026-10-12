# module KG9: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# L4
	.space 2
Lv4:			# IA
	.space 7
Lv5:			# BY
	.space 155
Lr0:			# SUB
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	lda ,b -122
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	jpl i Lp5
Lp0:	.word _5ENTR
Lp1:	.word Lt0
Lp2:	.word _5UTI4
Lp3:	.word _5ERET
Lp4:	.word Lt1
Lp5:	.word _5LEAV
Lt0:
	.word 0x4931
	.word 0x3200
Lt1:
	.word 0x4931
	.word 0x3200
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp6
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	sta i Lp7
	aaa 8
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	saa 6
	add i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp7
	aaa 4
	aaa 2
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	saa 0
	add i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jmp Lk1
Lp6:	.word _5INIT
Lp7:	.word Lv1
Lp8:	.word Lv2
Lp9:	.word Lt2
Lp10:	.word _5UTI4
Lp11:	.word _5ERET
Lp12:	.word Lt3
Lp13:	.word Lt4
Lp14:	.word Lt5
Lp15:	.word Lt6
Lp16:	.word Lt7
Lp17:	.word Lt8
Lp18:	.word Lt9
Lk1:
	jpl i Lp10
	jpl i Lp11
	saa 14
	add i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp7
	aaa -6
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	ldd i Lp23
	ldt Lp24+1
	radd st dd
	radd adc da
	add Lp24
	std i Lp23
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	ldd i Lp23
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	saa 7
	sax 2
	sta ,x i Lp26
	sax 2
	lda ,x i Lp26
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	saa 65
	ldx Lp28
	ldt Lp29
	sbyt
	ldx Lp30
	ldt Lp29
	lbyt
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	saa 78
	ldx ,b -126
	sta ,x 6
	lda Lp32
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	jpl i Lp33
	jpl i Lp11
	saa 8
	ldx ,b -126
	sta ,x 6
	lda Lp32
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	jpl i Lp33
	jpl i Lp11
	jpl i Lp34
Lp21:	.word Lt10
Lp22:	.word Lt11
Lp23:	.word Lv3
Lp24:	.word 1
	.word 24464
Lp25:	.word Lt12
Lp26:	.word Lv4
Lp27:	.word Lt13
Lp28:	.word 308
Lp29:	.word Lv5
Lp30:	.word 308
Lp31:	.word Lt14
Lp32:	.word 309
Lp33:	.word Lr0
Lp34:	.word _5QUIT
Lt2:
	.word 0x4931
	.word 0x3200
Lt3:
	.word 0x4931
	.word 0x3200
Lt4:
	.word 0x4931
	.word 0x3200
Lt5:
	.word 0x4931
	.word 0x3200
Lt6:
	.word 0x4931
	.word 0x3200
Lt7:
	.word 0x4931
	.word 0x3200
Lt8:
	.word 0x4931
	.word 0x3200
Lt9:
	.word 0x4931
	.word 0x3200
Lt10:
	.word 0x4931
	.word 0x3200
Lt11:
	.word 0x4931
	.word 0x3200
Lt12:
	.word 0x4931
	.word 0x3200
Lt13:
	.word 0x4931
	.word 0x3200
Lt14:
	.word 0x4931
	.word 0x3200
