# module DK1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# Y
	.space 1
Lv3:			# IA
	.word 0x000a
	.word 0x0014
	.word 0x001e
	.word 0x0028
	.word 0x0032
	.word 0x003c
Lv4:			# SV
	.word 0x0003
Lv5:			# SW
	.word 0x012c
Lv6:			# SB
	.word 0x6162
	.word 0x6364
	.word 0x6566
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
	jpl i Lp18
	jpl i Lp19
	sax 4
	lda ,x i Lp1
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
	jpl i Lp18
	jpl i Lp19
	lda i Lp2
	aaa 3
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
	jpl i Lp18
	jpl i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp12
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	sax 3
	ldt Lp13
	lbyt
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	saa 3
	sax 3
	sta ,x i Lp1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	sax 3
	lda ,x i Lp1
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	lda Lp16
	sax 2
	sta ,x i Lp1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	sax 2
	lda ,x i Lp1
	.word 0154760
	ldx ,b -126
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv3
Lp2:	.word Lv1
Lp3:	.word Lt0
Lp4:	.word _5UTI4
Lp5:	.word _5ERET
Lp6:	.word Lv2
Lp7:	.word Lt1
Lp8:	.word Lt2
Lp9:	.word Lt3
Lp10:	.word Lv4
Lp11:	.word Lt4
Lp12:	.word Lv5
Lp13:	.word Lv6
Lp14:	.word Lt5
Lp15:	.word Lt6
Lp16:	.word 300
Lp17:	.word Lt7
Lk0:
	jpl i Lp4
	jpl i Lp5
	jpl i Lp20
Lp18:	.word _5UTI4
Lp19:	.word _5ERET
Lp20:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
Lt5:
	.word 0x4937
Lt6:
	.word 0x4937
Lt7:
	.word 0x4937
