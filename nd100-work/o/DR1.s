# module DR1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# I
	.space 1
Lv3:			# R1
	.space 5
Lv4:			# R2
	.word 0x0005
	.word 0xfffd
	.word 0x0001
	.word 0x0041
	.word 0x012c
Lv5:			# Y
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
	ldx Lp1
	sta ,x 0
	lda i Lp2
	sta ,x 4
	lda ,x 0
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
	ldx Lp6
	lda ,x 4
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	ldx Lp6
	lda ,x 1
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
	ldx Lp6
	lda ,x 3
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
	jpl i Lp16
	jpl i Lp17
	ldx Lp1
	lda ,x 0
	ldx Lp6
	add ,x 0
	ldx Lp1
	sta ,x 4
	lda ,x 4
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
	ldx Lp1
	stz ,x 1
	ldx Lp6
	lda ,x 4
	ldx Lp1
	sub ,x 0
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
	ldx Lp6
	lda ,x 2
	jaz Ll1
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
	ldt Lp15
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv3
Lp2:	.word Lv1
Lp3:	.word Lt0
Lp4:	.word _5UTI4
Lp5:	.word _5ERET
Lp6:	.word Lv4
Lp7:	.word Lv5
Lp8:	.word Lt1
Lp9:	.word Lt2
Lp10:	.word Lt3
Lp11:	.word Lt4
Lp12:	.word Lt5
Lp15:	.word Lt6
Lk0:
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	ldx Lp6
	lda ,x 4
	ldx Lp1
	ldt ,x 0
	skp dt lst sa
	jmp Ll3
	saa 3
	sta i Lp2
Ll3:
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	lda i Lp2
	aaa 1
	ldx Lp1
	sta ,x 0
	sta ,x 4
	lda ,x 4
	sha 1
	sta i Lp2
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
Lp16:	.word _5UTI4
Lp17:	.word _5ERET
Lp19:	.word Lt7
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
