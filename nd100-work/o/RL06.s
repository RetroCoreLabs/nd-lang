# module RL06: ND-100 code for nd100-as, written by plancc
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
Lv5:			# G
	.space 1
Lv6:			# K
	.space 1
Lr0:			# RW
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	saa 5
	sta ,b -122
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# V
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 1
	lda i Lp3
	add ,b -122
	aaa 1
	sta i Lp3
	jpl i Lp4
Lp2:	.word _5ENTR
Lp3:	.word Lv6
Lp4:	.word _5LEAV
Lr2:			# R1
Ll4:
	copy ad1 sl dx
	jpl i Lp5
	.word 4
	stz ,b -120
	stz ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	stz ,b -120
	ldx ,b -126
	stz ,x 6
	jpl i Lp9
	jpl i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	jpl i Lp12
	jpl i Lp8
	ldx ,b -126
	lda ,x 6
	sta i Lp13
	lda ,b -122
	jaf Ll3
	saa 1
	jpl i Lp15
Ll3:
Ll2:
	saa 3
	sta ,x 6
	jpl i Lp9
	jpl i Lp8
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
	jpl i Lp7
	jpl i Lp8
	saa 2
	jpl i Lp15
Lp5:	.word _5ENTR
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5ERET
Lp9:	.word Lr1
Lp10:	.word Lt1
Lp11:	.word Lv6
Lp12:	.word Lr0
Lp13:	.word Lv5
Lp15:	.word _5LEAV
Lp16:	.word Lt2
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
	jpl i Lp17
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp18
	lda i Lp18
	aaa 1
	sta i Lp19
	stz i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	saa 7
	sta i Lp18
	lda Lp24
	sta i Lp19
	.word 0154760
	ldt i Lp18
	rdiv st
	sta i Lp20
	copy st da
	aaa 2
	sta i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	lda i Lp19
	.word 0154760
	ldt i Lp18
	rdiv st
	sta i Lp20
	copy st da
	aaa -1
	sta i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	lda i Lp19
	.word 0154760
	ldt i Lp18
	rdiv st
	sta i Lp20
	copy st da
	sta i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	lda i Lp19
	.word 0154760
	ldt i Lp18
	rdiv st
	sta i Lp20
	saa 1
	radd st da
	sta i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp30
	jpl i Lp23
	sta i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	jpl i Lp32
	jmp Lk3
Lp17:	.word _5INIT
Lp18:	.word Lv1
Lp19:	.word Lv2
Lp20:	.word Lv3
Lp21:	.word Lt3
Lp22:	.word _5UTI4
Lp23:	.word _5ERET
Lp24:	.word 300
Lp25:	.word Lv4
Lp26:	.word Lt4
Lp27:	.word Lt5
Lp28:	.word Lt6
Lp29:	.word Lt7
Lp30:	.word Lr2
Lp31:	.word Lt8
Lp32:	.word _5QUIT
Lk3:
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
