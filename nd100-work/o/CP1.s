# module CP1: ND-100 code for nd100-as, written by plancc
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
	sta i Lp1
	ldt Lp2
	skp da eql st
	jmp Ll1
	saa 1
	sta i Lp4
Ll1:
Ll0:
	lda i Lp1
	ldt Lp5
	skp da eql st
	jmp Ll3
	saa 2
	sta i Lp7
Ll3:
Ll2:
	lda i Lp4
	ldt Lp8
	skp da eql st
	jmp Ll5
	saa 3
	sta i Lp10
Ll5:
Ll4:
	lda i Lp7
	ldt Lp11
	skp da eql st
	jmp Ll7
	saa 4
	sta i Lp10
Ll7:
Ll6:
	lda i Lp4
	ldt Lp13
	skp dt lst sa
	jmp Ll9
	saa 5
	sta i Lp7
Ll9:
Ll8:
	lda i Lp7
	ldt Lp15
	skp dt lst sa
	jmp Ll11
	saa 6
	sta i Lp10
Ll11:
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	jpl i Lp23
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 16896
Lp4:	.word Lv2
Lp5:	.word 16896
Lp7:	.word Lv3
Lp8:	.word 300
Lp10:	.word Lv4
Lp11:	.word 300
Lp13:	.word 20000
Lp15:	.word 20000
Lp17:	.word Lt0
Lp18:	.word _5UTI4
Lp19:	.word _5ERET
Lp20:	.word Lt1
Lp21:	.word Lt2
Lp22:	.word Lt3
Lp23:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
