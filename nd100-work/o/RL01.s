# module RL01: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# K
	.space 1
Lr0:			# R1
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	lda ,b -122
	sta ,b -120
	aaa 1
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	lda ,b -122
	sta ,b -120
	lda ,b -122
	aaa 2
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	saa 5
	sta ,b -120
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda ,b -121
	sta ,b -119
	add ,b -120
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda ,b -121
	sta ,b -119
	lda ,b -120
	sub ,b -119
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda ,b -121
	sta ,b -119
	mpy ,b -120
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda ,b -121
	sta ,b -119
	lda ,b -120
	.word 0154760
	ldt ,b -119
	rdiv st
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp14
	lda ,b -121
	sta i Lp6
	add ,b -120
	sta i Lp11
	saa 1
	ldx ,b -126
	jmp Lk0
Lp0:	.word _5ENTR
Lp1:	.word Lt0
Lp2:	.word _5UTI4
Lp3:	.word _5ERET
Lp4:	.word Lt1
Lp5:	.word Lt2
Lp6:	.word Lv1
Lp7:	.word Lt3
Lp8:	.word Lt4
Lp9:	.word Lt5
Lp10:	.word Lt6
Lp11:	.word Lv2
Lk0:
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	lda ,b -121
	sta ,b -119
	add i Lp6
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
	jpl i Lp2
	jpl i Lp3
	jpl i Lp16
Lp12:	.word Lt7
Lp13:	.word _5UTI4
Lp14:	.word _5ERET
Lp15:	.word Lt8
Lp16:	.word _5LEAV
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
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp17
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 40
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	jpl i Lp18
	jpl i Lp19
	jpl i Lp20
Lp17:	.word _5INIT
Lp18:	.word Lr0
Lp19:	.word _5ERET
Lp20:	.word _5QUIT
