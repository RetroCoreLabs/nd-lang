# module MX1: ND-100 code for nd100-as, written by plancc
	.text
Lv8:			# STACK
	.space 301
Lv9:			# I
	.space 1
Lv10:			# J
	.space 1
Lv11:			# K
	.space 1
Lv12:			# Q
	.space 2
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv8
	.word 301
	.word 0
	.word 0
	saa 1
	sta i Lp1
	saa 1
	sta i Lp2
	jpl i Lp3
	jpl i Lp4
	sax 2
	ldd ,x i Lp5
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 32
	ldd ,x i Lp5
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax -2
	ldd ,x i Lp10
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 4
	ldd ,x i Lp10
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 17
	ldt Lp13
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	ldx Lp16
	ldt Lp13
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 3
	ldt Lp18
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 11
	ldt Lp18
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv9
Lp2:	.word Lv10
Lp3:	.word _FILL
Lp4:	.word _5ERET
Lp5:	.word _LFOUR
Lp6:	.word Lv12
Lp7:	.word Lt0
Lp8:	.word _5UTI4
Lp9:	.word Lt1
Lp10:	.word _NFOUR
Lp11:	.word Lt2
Lp12:	.word Lt3
Lp13:	.word _BTWO
Lp14:	.word Lv11
Lp15:	.word Lt4
Lp16:	.word 272
Lp17:	.word Lt5
Lp18:	.word _BTHREE
Lp19:	.word Lt6
Lk0:
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 8
	ldt Lp23
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 15
	ldt Lp23
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 1
	ldt Lp26
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 4
	ldt Lp26
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 1
	ldt Lp29
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	sax 6
	ldt Lp29
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp4
	lda i Lp1
	sha 4
	add i Lp2
	copy sa dx
	ldt Lp13
	lbyt
	sta i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp39
	jpl i Lp40
	lda i Lp33
	mpy Lp34
	jmp Lk1
Lp20:	.word Lt7
Lp21:	.word _5UTI4
Lp22:	.word _5ERET
Lp23:	.word _BFOUR
Lp24:	.word Lt8
Lp25:	.word Lt9
Lp26:	.word _BONE
Lp27:	.word Lt10
Lp28:	.word Lt11
Lp29:	.word _BFIVE
Lp30:	.word Lt12
Lp31:	.word Lt13
Lp32:	.word Lt14
Lp33:	.word Lv9
Lp34:	.word 3
Lk1:
	add i Lp35
	copy sa dx
	ldt Lp36
	lbyt
	sta i Lp37
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	lda i Lp37
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	sax 0
	lda ,x i Lp42
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp21
	jpl i Lp22
	jpl i Lp43
Lp35:	.word Lv10
Lp36:	.word _BTHREE
Lp37:	.word Lv11
Lp38:	.word Lt15
Lp39:	.word _5UTI4
Lp40:	.word _5ERET
Lp41:	.word Lt16
Lp42:	.word _MARK
Lp43:	.word _5QUIT
Lt0:
	.word 0x4938
Lt1:
	.word 0x4938
Lt2:
	.word 0x4938
Lt3:
	.word 0x4938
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
