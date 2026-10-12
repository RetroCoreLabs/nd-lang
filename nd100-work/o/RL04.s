# module RL04: ND-100 code for nd100-as, written by plancc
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
	stz ,b -121
	lda ,b -121
	aaa 1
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
	sta ,b -121
	stz ,b -120
	aaa 2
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
	lda ,b -122
	sta ,b -121
	stz ,b -121
	lda ,b -121
	aaa 3
	sta ,b -120
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda ,b -120
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	jpl i Lp6
Lp0:	.word _5ENTR
Lp1:	.word Lt0
Lp2:	.word _5UTI4
Lp3:	.word _5ERET
Lp4:	.word Lt1
Lp5:	.word Lt2
Lp6:	.word _5LEAV
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp7
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 5
	sta i Lp8
	stz i Lp9
	aaa 1
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	saa 5
	sta i Lp8
	stz i Lp8
	lda i Lp8
	aaa 1
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	saa 7
	sta i Lp8
	lda Lp15
	sta i Lp9
	.word 0154760
	ldt i Lp8
	rdiv st
	sta i Lp10
	stz i Lp16
	lda i Lp9
	.word 0154760
	rdiv st
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp9
	.word 0154760
	ldt i Lp8
	rdiv st
	sta i Lp16
	stz i Lp8
	ldt i Lp8
	skp da lst st
	jmp Ll2
	saa 1
	sta i Lp10
Ll2:
Ll1:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	stz i Lp8
	stz i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp21
	jpl i Lp13
	jpl i Lp22
Lp7:	.word _5INIT
Lp8:	.word Lv1
Lp9:	.word Lv2
Lp10:	.word Lv3
Lp11:	.word Lt3
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp14:	.word Lt4
Lp15:	.word 300
Lp16:	.word Lv4
Lp17:	.word Lt5
Lp19:	.word Lt6
Lp20:	.word Lt7
Lp21:	.word Lr0
Lp22:	.word _5QUIT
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
