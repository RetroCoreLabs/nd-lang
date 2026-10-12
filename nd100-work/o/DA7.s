# module DA7: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# I
	.space 1
Lv2:			# J
	.space 1
Lv3:			# X
	.space 1
Lv4:			# IA
	.word 0x000a
	.word 0x0014
	.word 0x001e
	.word 0x0028
	.word 0x0032
Lv5:			# BIG
	.space 300
Lv6:			# S
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.word 0x696a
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
	saa 2
	sta i Lp1
	saa 1
	sta i Lp2
	lda i Lp1
	sha 1
	copy sa dx
	lda ,x i Lp3
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	add i Lp2
	copy sa dx
	lda ,x i Lp3
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp4
	aaa 1
	sta ,b -122
	lda i Lp1
	sha 1
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	sta ,x i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	sax 4
	lda ,x i Lp3
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp4
	aaa 1
	sta ,b -122
	lda i Lp1
	add i Lp2
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	sta ,x i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	sax 3
	lda ,x i Lp3
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	saa 7
	ldx Lp11
	sta ,x i Lp12
	ldx Lp13
	lda ,x i Lp12
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx i Lp1
	lda ,x i Lp3
	add i Lp4
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv2
Lp3:	.word Lv4-1
Lp4:	.word Lv3
Lp5:	.word Lt0
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word Lt1
Lp9:	.word Lt2
Lp10:	.word Lt3
Lp11:	.word 200
Lp12:	.word Lv5
Lp13:	.word 200
Lp14:	.word Lt4
Lp15:	.word Lt5
Lk0:
	jpl i Lp6
	jpl i Lp7
	lda i Lp4
	ldx i Lp1
	sub ,x i Lp3
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx i Lp1
	lda ,x i Lp3
	mpy i Lp4
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp4
	.word 0154760
	ldx i Lp1
	ldt ,x i Lp3
	rdiv st
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx i Lp1
	ldt Lp21
	lbyt
	add i Lp4
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx i Lp1
	ldt Lp21
	lbyt
	aaa 1
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx i Lp1
	ldt Lp21
	lbyt
	add Lp24
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx i Lp2
	ldt Lp21
	lbyt
	aaa 1
	ldx i Lp1
	ldt Lp21
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp21
	stf ,x 10
	jpl i Lp35
	jpl i Lp32
	lda i Lp28
	jmp Lk1
Lp17:	.word _5ERET
Lp18:	.word Lt6
Lp19:	.word Lt7
Lp20:	.word Lt8
Lp21:	.word Lv6
Lp22:	.word Lt9
Lp23:	.word Lt10
Lp24:	.word 200
Lp25:	.word Lt11
Lp26:	.word Lt12
Lp27:	.word _5UTBY
Lp28:	.word Lv1
Lk1:
	sha 1
	copy sa dx
	ldt Lp21
	lbyt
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
	jpl i Lp17
	lda i Lp28
	add i Lp33
	sta ,b -122
	lda i Lp29
	ldx ,b -122
	ldt Lp21
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp21
	stf ,x 10
	jpl i Lp27
	jpl i Lp17
	ldx i Lp28
	lda ,x i Lp36
	ldx i Lp33
	sta ,x i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	sax 1
	lda ,x i Lp36
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp31
	jpl i Lp17
	ldx i Lp28
	ldt Lp21
	lbyt
	sat 97
	skp dt mlst sa
	jmp Ll1
	saa 1
	sta i Lp29
	jmp Ll0
Ll1:
	saa 2
	sta i Lp29
Ll0:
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
	jpl i Lp17
	jpl i Lp41
Lp29:	.word Lv3
Lp30:	.word Lt13
Lp31:	.word _5UTI4
Lp32:	.word _5ERET
Lp33:	.word Lv2
Lp34:	.word Lt14
Lp35:	.word _5UTBY
Lp36:	.word Lv4-1
Lp37:	.word Lt15
Lp40:	.word Lt16
Lp41:	.word _5QUIT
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
	.word 0x4131
	.word 0x3000
Lt13:
	.word 0x4936
Lt14:
	.word 0x4131
	.word 0x3000
Lt15:
	.word 0x4936
Lt16:
	.word 0x4936
