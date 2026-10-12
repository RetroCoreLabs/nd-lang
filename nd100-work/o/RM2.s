# module RM2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# ST
	.space 1
Lv2:			# G
	.space 1
Lr0:			# WR
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	lda i Lp1
	sta ,b -122
	jpl i Lp2
Lp0:	.word _5ENTR
Lp1:	.word Lv2
Lp2:	.word _5LEAV
Lr1:			# SHOW
Ll1:
	copy ad1 sl dx
	jpl i Lp3
	.word 4
	lda ,b -120
	add ,b -119
	sta i Lp4
	jpl i Lp5
Lp3:	.word _5ENTR
Lp4:	.word Lv2
Lp5:	.word _5LEAV
Lr2:			# CHK
Ll4:
	copy ad1 sl dx
	jpl i Lp6
	.word 0
	jpl i Lp7
	jpl i Lp8
	ldx ,b -126
	lda ,x 6
	sta i Lp9
	jaz Ll3
	sat 11
	skp da gre st
	jmp Ll5
	sat 16
	skp dt lst sa
	jmp Ll3
Ll5:
	saa 2
	swap cld sa dd
	ldt Lp12
	stf ,x 6
	lda i Lp9
	sta ,x 9
	jpl i Lp13
	jpl i Lp8
Ll3:
Ll2:
	jpl i Lp14
Lp6:	.word _5ENTR
Lp7:	.word Lr0
Lp8:	.word _5ERET
Lp9:	.word Lv1
Lp12:	.word Lt0
Lp13:	.word Lr1
Lp14:	.word _5LEAV
Lt0:
	.word 0x6162
	.word 0x6300
Lr3:			# CHK2
Ll8:
	copy ad1 sl dx
	jpl i Lp15
	.word 0
	jpl i Lp16
	jpl i Lp17
	ldx ,b -126
	lda ,x 6
	sta i Lp18
	jaz Ll9
	sat 11
	skp dt lst sa
	jmp Ll7
	sat 16
	skp da lst st
	jmp Ll7
Ll9:
	saa 3
	swap cld sa dd
	ldt Lp21
	stf ,x 6
	lda i Lp18
	sta ,x 9
	jpl i Lp22
	jpl i Lp17
Ll7:
Ll6:
	jpl i Lp23
Lp15:	.word _5ENTR
Lp16:	.word Lr0
Lp17:	.word _5ERET
Lp18:	.word Lv1
Lp21:	.word Lt1
Lp22:	.word Lr1
Lp23:	.word _5LEAV
Lt1:
	.word 0x6162
	.word 0x6364
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp24
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 20
	sta i Lp25
	jpl i Lp26
	jpl i Lp27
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
	jpl i Lp29
	jpl i Lp27
	saa 13
	sta i Lp25
	jpl i Lp26
	jpl i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp27
	jpl i Lp31
	jpl i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp25
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp27
	jpl i Lp33
Lp24:	.word _5INIT
Lp25:	.word Lv2
Lp26:	.word Lr2
Lp27:	.word _5ERET
Lp28:	.word Lt2
Lp29:	.word _5UTI4
Lp30:	.word Lt3
Lp31:	.word Lr3
Lp32:	.word Lt4
Lp33:	.word _5QUIT
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
