# module EL1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# I
	.space 1
Lv2:			# K
	.space 1
Lv3:			# N
	.space 1
Lv4:			# IA
	.space 10
Lv5:			# IB
	.space 10
Lv6:			# SA
	.space 5
Lv7:			# SB
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.word 0x696a
Lr0:			# NOP
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp2
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp3
Ll3:
	lda i Lp3
	mpy Lp4
	ldx i Lp3
	sta ,x i Lp5
	copy ad1 sx da
	sta i Lp3
	sat 4
	skp dx eql st
	jmp Ll3
Ll4:
Ll1:
Ll2:
	stz i Lp3
Ll7:
	ldx i Lp3
	lda ,x i Lp5
	sta ,x i Lp6
	copy ad1 sx da
	sta i Lp3
	sat 4
	skp dx eql st
	jmp Ll7
Ll8:
Ll5:
Ll6:
	saa 3
	sta i Lp7
	copy sa dx
	lda ,x i Lp5
	sta i Lp8
	add ,x i Lp6
	sta i Lp8
	copy ad1 sx da
	sta i Lp7
	copy sa dx
	lda ,x i Lp5
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp9
	jpl i Lp10
	ldx i Lp7
	lda ,x i Lp6
	sta i Lp8
	skp lst sa
	jmp Ll10
	saa 1
	sta ,x i Lp5
Ll10:
Ll9:
	lda ,x i Lp6
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	stz i Lp3
Ll13:
	ldx i Lp3
	ldt Lp14
	lbyt
	ldt Lp15
	sbyt
	copy ad1 sx da
	sta i Lp3
	sat 3
	skp dx eql st
	jmp Ll13
Ll14:
Ll11:
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	sax 4
	lda ,x i Lp6
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp13
	jpl i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp15
	stf ,x 10
	jpl i Lp18
	jpl i Lp10
	jpl i Lp19
Lp2:	.word _5INIT
Lp3:	.word Lv1
Lp4:	.word 3
Lp5:	.word Lv4
Lp6:	.word Lv5
Lp7:	.word Lv3
Lp8:	.word Lv2
Lp9:	.word Lr0
Lp10:	.word _5ERET
Lp12:	.word Lt0
Lp13:	.word _5UTI4
Lp14:	.word Lv7
Lp15:	.word Lv6
Lp16:	.word Lt1
Lp17:	.word Lt2
Lp18:	.word _5UTBY
Lp19:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4100
