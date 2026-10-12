# module CE1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# WD
	.word 0x4845
	.word 0x4c4c
	.word 0x4f21
Lv2:			# LN
	.word 0x6865
	.word 0x6c4c
	.word 0x4f21
Lr0:			# UPP
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	sat 96
	skp dt lst sa
	jmp Ll1
	aaa -32
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -122
	jpl i Lp2
Lp0:	.word _5ENTR
Lp2:	.word _5LEAV
Lr1:			# FIRSTDIFF
Ll9:
	copy ad1 sl dx
	jpl i Lp3
	.word 10
	stz ,b -114
	lda ,b -114
	ldt ,b -116
	skp dt gre sa
	jmp Ll6
Ll5:
	ldx ,b -114
	ldt ,b -122
	lbyt
	ldx ,b -126
	sta ,x 6
	jpl i Lp5
	jpl i Lp6
	ldx ,b -114
	ldt ,b -119
	sta ,b -113
	lbyt
	copy sa dt
	lda ,b -113
	skp da ueq st
	jmp Ll8
	copy sx da
	jpl i Lp8
Ll8:
Ll7:
	ldx ,b -114
	copy ad1 sx da
	sta ,b -114
	ldt ,b -116
	skp dx eql st
	jmp Ll5
Ll6:
Ll3:
Ll4:
	saa -1
	jpl i Lp8
Lp3:	.word _5ENTR
Lp5:	.word Lr0
Lp6:	.word _5ERET
Lp8:	.word _5LEAV
Lr2:			# FIRSTSAME
Ll16:
	copy ad1 sl dx
	jpl i Lp9
	.word 10
	stz ,b -114
	lda ,b -114
	ldt ,b -116
	skp dt gre sa
	jmp Ll13
Ll12:
	ldx ,b -114
	ldt ,b -122
	lbyt
	ldx ,b -126
	sta ,x 6
	jpl i Lp11
	jpl i Lp12
	ldx ,b -114
	ldt ,b -119
	sta ,b -113
	lbyt
	copy sa dt
	lda ,b -113
	skp da eql st
	jmp Ll15
	copy sx da
	jpl i Lp14
Ll15:
Ll14:
	ldx ,b -114
	copy ad1 sx da
	sta ,b -114
	ldt ,b -116
	skp dx eql st
	jmp Ll12
Ll13:
Ll10:
Ll11:
	saa -1
	jpl i Lp14
Lp9:	.word _5ENTR
Lp11:	.word Lr0
Lp12:	.word _5ERET
Lp14:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp15
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 5
	swap cld sa dd
	ldt Lp17
	ldx ,b -126
	stf ,x 6
	saa 5
	swap cld sa dd
	ldt Lp18
	stf ,x 9
	saa 5
	sta ,x 12
	jpl i Lp19
	jpl i Lp27
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp28
	jpl i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 5
	swap cld sa dd
	ldt Lp17
	ldx ,b -126
	stf ,x 6
	saa 5
	swap cld sa dd
	ldt Lp18
	stf ,x 9
	saa 5
	sta ,x 12
	jpl i Lp26
	jpl i Lp27
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp28
	jpl i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 5
	swap cld sa dd
	ldt Lp18
	ldx ,b -126
	stf ,x 6
	saa 5
	swap cld sa dd
	ldt Lp18
	stf ,x 9
	saa 5
	sta ,x 12
	jpl i Lp19
	jpl i Lp27
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp28
	jpl i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 5
	swap cld sa dd
	ldt Lp17
	ldx ,b -126
	stf ,x 6
	saa 5
	swap cld sa dd
	ldt Lp17
	stf ,x 9
	jmp Lk3
Lp15:	.word _5INIT
Lp16:	.word Lt0
Lp17:	.word Lv2
Lp18:	.word Lv1
Lp19:	.word Lr1
Lp20:	.word _5ERET
Lp21:	.word _5UTI4
Lp22:	.word Lt1
Lp23:	.word Lr2
Lp24:	.word Lt2
Lp25:	.word Lt3
Lk3:
	saa 5
	sta ,x 12
	jpl i Lp23
	jpl i Lp20
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp21
	jpl i Lp20
	jpl i Lp29
Lp26:	.word Lr2
Lp27:	.word _5ERET
Lp28:	.word _5UTI4
Lp29:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
