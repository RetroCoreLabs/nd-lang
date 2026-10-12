# module DA1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# I
	.space 1
Lv2:			# J
	.space 1
Lv3:			# X
	.space 1
Lv4:			# IA
	.word 0x000a
	.word 0x0014
	.word 0x001e
	.word 0x0028
	.word 0x0032
Lv5:			# IZ
	.space 5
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
	lda ,x i Lp1
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp3
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	saa 2
	sta i Lp6
	copy sa dx
	lda ,x i Lp1
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	saa 5
	ldx i Lp6
	sta ,x i Lp1
	saa 7
	sax 0
	sta ,x i Lp8
	lda i Lp2
	sax 4
	sta ,x i Lp8
	ldx i Lp6
	aax 1
	lda ,x i Lp1
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	ldx i Lp6
	lda ,x i Lp1
	sax 4
	add ,x i Lp8
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	saa 3
	sta i Lp11
	copy sa dx
	lda ,x i Lp1
	ldx i Lp6
	sta ,x i Lp8
	ldx i Lp11
	lda ,x i Lp8
	aaa 1
	ldx i Lp6
	sta ,x i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	sax 2
	lda ,x i Lp8
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda i Lp2
	aaa 1
	ldx i Lp11
	aax -1
	sta ,x i Lp1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	sax 2
	lda ,x i Lp1
	.word 0154760
	ldx ,b -126
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv4-1
Lp2:	.word Lv3
Lp3:	.word Lt0
Lp4:	.word _5UTI4
Lp5:	.word _5ERET
Lp6:	.word Lv1
Lp7:	.word Lt1
Lp8:	.word Lv5
Lp9:	.word Lt2
Lp10:	.word Lt3
Lp11:	.word Lv2
Lp12:	.word Lt4
Lp13:	.word Lt5
Lk0:
	jpl i Lp4
	jpl i Lp5
	ldx i Lp6
	stz ,x i Lp8
	sax 1
	stz ,x i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	sax 2
	lda ,x i Lp8
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	sax 2
	ldx ,x i Lp1
	aax -16
	lda ,x i Lp1
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	ldx i Lp6
	lda ,x i Lp1
	sax 4
	ldt ,x i Lp8
	skp dt lst sa
	jmp Ll1
	saa 1
	sta i Lp2
	jmp Ll0
Ll1:
	saa 2
	sta i Lp2
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	jpl i Lp21
Lp14:	.word _5UTI4
Lp15:	.word _5ERET
Lp16:	.word Lt6
Lp17:	.word Lt7
Lp20:	.word Lt8
Lp21:	.word _5QUIT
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
