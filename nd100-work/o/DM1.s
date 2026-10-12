# module DM1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# I
	.space 1
Lv3:			# J
	.space 1
Lv4:			# M
	.space 12
Lv5:			# M1
	.space 12
Lv6:			# BA
	.word 0xffff
	.word 0x0002
	.word 0xfffd
	.word 0x0004
	.word 0xfffb
Lv7:			# HA
	.word 0x0001
	.word 0xfffe
	.word 0x0003
	.word 0xfffc
	.word 0x0005
Lv8:			# FA
	.space 3
Lv9:			# PA
	.space 3
Lv10:			# LA
	.space 6
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 7
	sax 6
	sta ,x i Lp1
	sax 6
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
	saa 1
	sta i Lp6
	saa 2
	sta i Lp7
	lda i Lp6
	sha 2
	add i Lp7
	copy sa dx
	lda ,x i Lp1
	aaa 1
	sta ,b -122
	lda i Lp7
	sha 2
	add i Lp6
	sta ,b -121
	lda ,b -122
	ldx ,b -121
	sta ,x i Lp1
	sax 9
	lda ,x i Lp1
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	lda i Lp2
	sax 16
	sta ,x i Lp9
	lda i Lp6
	aaa 2
	sha 2
	sta ,b -122
	lda i Lp7
	aaa 2
	add ,b -122
	copy sa dx
	lda ,x i Lp9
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
	jpl i Lp4
	jpl i Lp5
	lda i Lp6
	sha 2
	add i Lp7
	copy sa dx
	lda ,x i Lp9
	sta i Lp2
	sax -2
	lda ,x i Lp11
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
	ldx i Lp6
	lda ,x i Lp11
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
	saa 9
	ldx i Lp6
	sta ,x i Lp11
	sax 3
	lda ,x i Lp14
	sta i Lp2
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv4
Lp2:	.word Lv1
Lp3:	.word Lt0
Lp4:	.word _5UTI4
Lp5:	.word _5ERET
Lp6:	.word Lv2
Lp7:	.word Lv3
Lp8:	.word Lt1
Lp9:	.word Lv5-5
Lp10:	.word Lt2
Lp11:	.word Lv6+2
Lp12:	.word Lt3
Lp13:	.word Lt4
Lp14:	.word Lv7
Lk0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	lda i Lp2
	ldx i Lp7
	sta ,x i Lp14
	saa 1
	sax 2
	sta ,x i Lp18
	ldx i Lp7
	lda ,x i Lp18
	jaz Ll1
	saa 5
	sta i Lp2
Ll1:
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
	lda Lp2
	sax 1
	sta ,x i Lp21
	ldx i Lp6
	ldx ,x i Lp21
	lda ,x 0
	aaa 1
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	saa 3
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	jpl i Lp24
Lp15:	.word Lt5
Lp16:	.word _5UTI4
Lp17:	.word _5ERET
Lp18:	.word Lv8-1
Lp20:	.word Lt6
Lp21:	.word Lv9
Lp22:	.word Lt7
Lp23:	.word Lt8
Lp24:	.word _5QUIT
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
