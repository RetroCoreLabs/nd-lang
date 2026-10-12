# module CP2: ND-100 code for nd100-as, written by plancc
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
	ldt Lp2
	skp da eql st
	jmp Ll3
	saa 2
	sta i Lp6
Ll3:
Ll2:
	lda i Lp4
	ldt Lp7
	skp da eql st
	jmp Ll5
	saa 3
	sta i Lp9
Ll5:
Ll4:
	lda i Lp6
	ldt Lp7
	skp da eql st
	jmp Ll7
	saa 4
	sta i Lp9
Ll7:
Ll6:
	lda Lp7
	add i Lp1
	sta i Lp4
	lda i Lp1
	add Lp7
	sta i Lp6
	lda Lp7
	sta i Lp9
	lda Lp2
	sta i Lp4
	ldt Lp11
	skp dt lst sa
	jmp Ll9
	saa 5
	sta i Lp6
Ll9:
Ll8:
	lda i Lp6
	ldt Lp13
	skp dt lst sa
	jmp Ll11
	saa 6
	sta i Lp9
Ll11:
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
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
	jpl i Lp16
	jpl i Lp17
	jpl i Lp21
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 16896
Lp4:	.word Lv2
Lp6:	.word Lv3
Lp7:	.word 300
Lp9:	.word Lv4
Lp11:	.word 20000
Lp13:	.word 20000
Lp15:	.word Lt0
Lp16:	.word _5UTI4
Lp17:	.word _5ERET
Lp18:	.word Lt1
Lp19:	.word Lt2
Lp20:	.word Lt3
Lp21:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
