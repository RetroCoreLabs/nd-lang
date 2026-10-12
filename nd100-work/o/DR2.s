# module DR2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# Y
	.space 1
Lv3:			# R1
	.space 3
Lv4:			# R2
	.space 3
Lv5:			# RP
	.space 1
Lv6:			# RQ
	.space 1
Lv7:			# IP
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
	lda Lp1
	sta i Lp2
	saa 5
	ldx i Lp2
	sta ,x 0
	saa 6
	sta ,x 2
	lda ,x 2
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
	ldx Lp1
	lda ,x 0
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldx i Lp2
	lda ,x 0
	add ,x 2
	sta ,x 1
	lda ,x 1
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda Lp9
	sta i Lp10
	ldx i Lp2
	lda ,x 1
	ldx i Lp10
	sta ,x 1
	lda ,x 1
	aaa 1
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
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sta i Lp10
	copy sa dx
	lda ,x 2
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	stz i Lp10
	lda i Lp10
	jaf Ll1
	saa 1
	sta i Lp11
	jmp Ll0
Ll1:
	saa 2
	sta i Lp11
Ll0:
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
	jpl i Lp19
	jpl i Lp20
	lda i Lp2
	jaz Ll3
	saa 3
	sta i Lp11
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv3
Lp2:	.word Lv5
Lp3:	.word Lv1
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word Lt1
Lp8:	.word Lt2
Lp9:	.word Lv4
Lp10:	.word Lv6
Lp11:	.word Lv2
Lp12:	.word Lt3
Lp13:	.word Lt4
Lp16:	.word Lt5
Lk0:
Ll3:
Ll2:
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
	jpl i Lp5
	jpl i Lp6
	lda Lp3
	sta i Lp21
	saa 9
	ldx i Lp21
	sta ,x 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldx i Lp21
	lda ,x 0
	aaa 1
	sta i Lp11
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
	jpl i Lp5
	jpl i Lp6
	lda Lp1
	aaa 2
	sta i Lp21
	copy sa dx
	lda ,x 0
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldx i Lp2
	stz ,x 0
	ldf i Lp1
	stf i Lp9
	ldx Lp9
	lda ,x 2
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldx i Lp2
	ldf ,x 0
	stf i Lp9
	jpl i Lp26
Lp18:	.word Lt6
Lp19:	.word _5UTI4
Lp20:	.word _5ERET
Lp21:	.word Lv7
Lp22:	.word Lt7
Lp23:	.word Lt8
Lp24:	.word Lt9
Lp25:	.word Lt10
Lp26:	.word _5QUIT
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
