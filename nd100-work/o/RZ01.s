# module RZ01: ND-100 code for nd100-as, written by plancc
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
Lv5:			# K
	.space 1
Lr0:			# V
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	lda i Lp1
	add ,b -122
	aaa 1
	sta i Lp1
	jpl i Lp2
Lp0:	.word _5ENTR
Lp1:	.word Lv5
Lp2:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp3
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp4
	stz i Lp5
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
	jpl i Lp7
	jpl i Lp8
	stz i Lp4
	stz i Lp5
	lda i Lp4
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
	jpl i Lp7
	jpl i Lp8
	stz i Lp4
	stz i Lp5
	lda i Lp4
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	stz i Lp4
	saa 5
	sta i Lp5
	stz i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	stz i Lp4
	ldx ,b -126
	stz ,x 6
	jpl i Lp13
	jpl i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp15
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp22
	saa 7
	sta i Lp16
	stz i Lp4
	skp lst sa
	jmp Ll2
	saa 1
	sta i Lp9
Ll2:
Ll1:
	lda i Lp4
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp22
	stz i Lp4
	saa 5
	sta i Lp4
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp22
	saa 5
	sta i Lp4
	jmp Lk1
Lp3:	.word _5INIT
Lp4:	.word Lv1
Lp5:	.word Lv2
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5ERET
Lp9:	.word Lv3
Lp10:	.word Lt1
Lp11:	.word Lt2
Lp12:	.word Lt3
Lp13:	.word Lr0
Lp14:	.word Lt4
Lp15:	.word Lv5
Lp16:	.word Lv4
Lp18:	.word Lt5
Lp19:	.word Lt6
Lk1:
	stz i Lp4
	stz i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	stz i Lp4
	stz i Lp5
	stz i Lp9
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
	jpl i Lp7
	jpl i Lp8
	stz i Lp4
	lda i Lp16
	add i Lp4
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
	jpl i Lp7
	jpl i Lp8
	stz i Lp4
	lda i Lp4
	jaf Ll4
	saa 3
	sta i Lp9
Ll4:
Ll3:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	jpl i Lp27
Lp20:	.word Lt7
Lp21:	.word _5UTI4
Lp22:	.word _5ERET
Lp23:	.word Lt8
Lp24:	.word Lt9
Lp26:	.word Lt10
Lp27:	.word _5QUIT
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
