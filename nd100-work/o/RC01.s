# module RC01: ND-100 code for nd100-as, written by plancc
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
Lr0:			# R1
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	lda ,b -122
	sta ,b -121
	radd sa da
	sta ,b -120
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	lda ,b -120
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	lda ,b -122
	radd sa da
	sta ,b -120
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	lda ,b -120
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
	.word 0x4936
Lt1:
	.word 0x4936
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
	saa 7
	sta i Lp7
	lda Lp8
	sta i Lp9
	sta i Lp10
	radd sa da
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda i Lp7
	radd sa da
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda i Lp9
	sta i Lp10
	rsub sa da
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp7
	rsub sa da
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp9
	sta i Lp10
	radd sa da
	add i Lp10
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp9
	sta i Lp10
	aaa 5
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp9
	sta i Lp10
	add Lp20
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp9
	sta i Lp10
	mpy Lp22
	sta i Lp11
	jmp Lk1
Lp6:	.word _5INIT
Lp7:	.word Lv1
Lp8:	.word 300
Lp9:	.word Lv2
Lp10:	.word Lv3
Lp11:	.word Lv4
Lp12:	.word Lt2
Lp13:	.word _5UTI4
Lp14:	.word _5ERET
Lp15:	.word Lt3
Lp16:	.word Lt4
Lp17:	.word Lt5
Lp18:	.word Lt6
Lp19:	.word Lt7
Lp20:	.word 300
Lp21:	.word Lt8
Lp22:	.word 5
Lk1:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda i Lp9
	sta i Lp10
	add i Lp7
	add i Lp10
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp27
	jpl i Lp14
	jpl i Lp28
Lp23:	.word Lt9
Lp24:	.word _5UTI4
Lp25:	.word _5ERET
Lp26:	.word Lt10
Lp27:	.word Lr0
Lp28:	.word _5QUIT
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
