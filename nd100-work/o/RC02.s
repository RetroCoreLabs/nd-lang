# module RC02: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
	.space 1
Lv4:			# D
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 7
	sta i Lp1
	lda Lp2
	sta i Lp3
	.word 0154760
	ldt i Lp1
	rdiv st
	sta i Lp4
	radd st da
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
	jpl i Lp15
	jpl i Lp16
	lda i Lp3
	.word 0154760
	ldt i Lp1
	rdiv st
	sta i Lp4
	rsub st da
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp3
	.word 0154760
	ldt i Lp1
	rdiv st
	sta i Lp4
	copy ad1 st da
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp3
	.word 0154760
	ldt i Lp1
	rdiv st
	sta i Lp4
	mpy i Lp1
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp3
	sta i Lp4
	sha 1
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp3
	sta i Lp4
	aaa -5
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp3
	sta i Lp4
	mpy i Lp1
	add i Lp4
	sta i Lp5
	saa 1
	ldx ,b -126
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 300
Lp3:	.word Lv2
Lp4:	.word Lv3
Lp5:	.word Lv4
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5ERET
Lp9:	.word Lt1
Lp10:	.word Lt2
Lp11:	.word Lt3
Lp12:	.word Lt4
Lp13:	.word Lt5
Lk0:
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	jpl i Lp17
Lp14:	.word Lt6
Lp15:	.word _5UTI4
Lp16:	.word _5ERET
Lp17:	.word _5QUIT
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
