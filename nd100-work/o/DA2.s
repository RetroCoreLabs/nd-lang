# module DA2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# I
	.space 1
Lv2:			# X
	.space 1
Lv3:			# CH
	.space 1
Lv4:			# S
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.word 0x696a
Lv5:			# T
	.space 2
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
	sax 3
	ldt Lp1
	lbyt
	sta i Lp2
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
	saa 4
	sta i Lp7
	copy sa dx
	ldt Lp1
	lbyt
	sta i Lp2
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
	ldx i Lp7
	aax 1
	ldt Lp1
	lbyt
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp2
	sax 0
	ldt Lp1
	sbyt
	saa 65
	sax 1
	ldt Lp1
	sbyt
	saa 66
	ldx i Lp7
	ldt Lp1
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp1
	stf ,x 10
	jpl i Lp11
	jpl i Lp16
	saa 120
	sax 0
	ldt Lp12
	sbyt
	saa 121
	sax 1
	ldt Lp12
	sbyt
	sax 2
	ldt Lp1
	lbyt
	sax 2
	ldt Lp12
	sbyt
	sax 3
	ldt Lp12
	saa 0
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	saa 3
	swap cld sa dd
	ldt Lp12
	stf ,x 10
	jpl i Lp11
	jpl i Lp16
	ldx i Lp7
	aax -3
	ldt Lp12
	lbyt
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv4
Lp2:	.word Lv3
Lp3:	.word Lv2
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word Lv1
Lp8:	.word Lt1
Lp9:	.word Lt2
Lp10:	.word Lt3
Lp11:	.word _5UTBY
Lp12:	.word Lv5
Lp13:	.word Lt4
Lk0:
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldx i Lp7
	ldt Lp1
	lbyt
	sat 66
	skp da eql st
	jmp Ll1
	saa 1
	sta i Lp3
	jmp Ll0
Ll1:
	saa 2
	sta i Lp3
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jpl i Lp20
Lp14:	.word Lt5
Lp15:	.word _5UTI4
Lp16:	.word _5ERET
Lp19:	.word Lt6
Lp20:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
Lt3:
	.word 0x4131
	.word 0x3000
Lt4:
	.word 0x4133
Lt5:
	.word 0x4936
Lt6:
	.word 0x4936
