# module MA1: ND-100 code for nd100-as, written by plancc
	.text
Lv4:			# STACK
	.space 301
Lv5:			# K
	.space 1
Lv6:			# I
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 1
	.word Lv4
	.word 301
	.word 0
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp3
	jpl i Lp4
	lda i Lp2
	aaa 1
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp3
	jpl i Lp4
	lda i Lp5
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl i Lp4
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp3
	jpl i Lp4
	jpl i Lp10
	jpl i Lp4
	ldx ,b -126
	lda ,x 6
	sta i Lp8
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp23
	jpl i Lp21
	sax 0
	stz ,x i Lp12
	saa 3
	sax 1
	sta ,x i Lp12
	saa 6
	sax 2
	sta ,x i Lp12
	saa 4
	sta i Lp13
	saa 9
	sax 3
	sta ,x i Lp12
	lda i Lp13
	mpy Lp14
	ldx i Lp13
	sta ,x i Lp12
	sax 2
	lda ,x i Lp12
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp23
	jpl i Lp21
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	jpl i Lp17
	jpl i Lp21
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp23
	jpl i Lp21
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lt0
Lp2:	.word _GV
Lp3:	.word _5UTI4
Lp4:	.word _5ERET
Lp5:	.word _GW
Lp6:	.word Lt1
Lp7:	.word _ADDONE
Lp8:	.word Lv5
Lp9:	.word Lt2
Lp10:	.word _SETIT
Lp11:	.word Lt3
Lp12:	.word _GARR
Lp13:	.word Lv6
Lp14:	.word 3
Lp15:	.word Lt4
Lp16:	.word Lt5
Lp17:	.word _TOTAL
Lk0:
	saa 0
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	saa 5
	swap cld sa dd
	ldt Lp19
	stf ,x 10
	jpl i Lp20
	jpl i Lp4
	sax 1
	ldt Lp19
	lbyt
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp3
	jpl i Lp4
	saa 88
	sax 2
	ldt Lp19
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	saa 5
	swap cld sa dd
	ldt Lp19
	stf ,x 10
	jpl i Lp20
	jpl i Lp4
	jpl i Lp25
Lp18:	.word Lt6
Lp19:	.word _GBS
Lp20:	.word _5UTBY
Lp21:	.word _5ERET
Lp22:	.word Lt7
Lp23:	.word _5UTI4
Lp24:	.word Lt8
Lp25:	.word _5QUIT
Lt0:
	.word 0x4938
Lt1:
	.word 0x4938
Lt2:
	.word 0x4938
Lt3:
	.word 0x4938
Lt4:
	.word 0x4938
Lt5:
	.word 0x4938
Lt6:
	.word 0x4100
Lt7:
	.word 0x4938
Lt8:
	.word 0x4100
