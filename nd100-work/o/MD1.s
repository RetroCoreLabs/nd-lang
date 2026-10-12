# module MD1: ND-100 code for nd100-as, written by plancc
	.text
Lv9:			# STACK
	.space 301
Lv10:			# K
	.space 1
Lv11:			# I
	.space 1
Lv12:			# J
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 1
	.word Lv9
	.word 301
	.word 0
	.word 0
	lda i Lp1
	sta i Lp2
	aaa 1
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp3
	.word 0154760
	ldt i Lp1
	rdiv st
	sta i Lp7
	radd st da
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
	jpl i Lp5
	jpl i Lp6
	saa 11
	sta i Lp7
	sax 11
	lda ,x i Lp10
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldx i Lp7
	lda ,x i Lp10
	aaa 1
	sta i Lp3
	sax 12
	sta ,x i Lp10
	sax 12
	lda ,x i Lp10
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 3
	sta i Lp7
	sax 3
	ldt Lp13
	lbyt
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldx i Lp7
	aax 1
	ldt Lp13
	lbyt
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jpl i Lp16
	jpl i Lp6
	ldx i Lp17
	lda ,x 1
	aaa 1
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word _SV
Lp2:	.word _GQ
Lp3:	.word Lv10
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word Lv11
Lp8:	.word Lv12
Lp9:	.word Lt1
Lp10:	.word _HI10
Lp11:	.word Lt2
Lp12:	.word Lt3
Lp13:	.word _BT2
Lp14:	.word Lt4
Lp15:	.word Lt5
Lp16:	.word _SETP
Lp17:	.word _PTR
Lk0:
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	sta i Lp7
	saa 2
	sta i Lp8
	saa 9
	sax 9
	sta ,x i Lp21
	lda i Lp7
	aaa 1
	mpy Lp22
	sta ,b -122
	lda i Lp8
	aaa 1
	add ,b -122
	copy sa dx
	lda ,x i Lp21
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	sax -2
	lda ,x i Lp24
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldx i Lp7
	lda ,x i Lp24
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jpl i Lp27
	jpl i Lp6
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp29
	jpl i Lp6
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	saa 3
	swap cld sa dd
	ldt Lp32
	stf ,x 10
	jpl i Lp33
	jpl i Lp6
	jpl i Lp34
Lp18:	.word Lt6
Lp21:	.word _M2D
Lp22:	.word 3
Lp23:	.word Lt7
Lp24:	.word _NEG
Lp25:	.word Lt8
Lp26:	.word Lt9
Lp27:	.word _USER
Lp28:	.word Lt10
Lp29:	.word _SELF
Lp30:	.word Lt11
Lp31:	.word Lt12
Lp32:	.word _BT0
Lp33:	.word _5UTBY
Lp34:	.word _5QUIT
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
	.word 0x4100
