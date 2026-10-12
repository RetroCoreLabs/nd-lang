# module NW30: ND-100 code for nd100-as, written by plancc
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
Lv5:			# W
	.space 1
Lv6:			# H1
	.space 1
Lv7:			# H2
	.space 1
Lv8:			# W4
	.space 2
Lv9:			# B1
	.space 1
Lv10:			# B2
	.space 1
Lv11:			# U1
	.space 1
Lv12:			# C1
	.space 1
Lv13:			# C2
	.space 1
Lv14:			# C3
	.space 1
Lr0:			# P
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	lda ,b -122
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	jpl i Lp4
Lp0:	.word _5ENTR
Lp1:	.word Lt0
Lp2:	.word _5UTI4
Lp3:	.word _5ERET
Lp4:	.word _5LEAV
Lt0:
	.word 0x4936
Lr1:			# ZERO
Ll3:
	copy ad1 sl dx
	jpl i Lp5
	.word 0
	lda i Lp6
	sta i Lp6
	lda i Lp7
	sta i Lp7
	lda i Lp8
	sta i Lp8
	lda i Lp6
	sta i Lp9
	lda i Lp6
	sta i Lp6
	mpy Lp10
	sta i Lp9
	lda i Lp6
	ora Lp11
	sta i Lp9
	lda i Lp6
	add i Lp9
	sta i Lp6
	ldt i Lp9
	skp da lst st
	jmp Ll2
	saa 1
	sta i Lp13
Ll2:
Ll1:
	saa 0
	add i Lp6
	sta i Lp9
	jpl i Lp14
Lp5:	.word _5ENTR
Lp6:	.word Lv6
Lp7:	.word Lv9
Lp8:	.word Lv11
Lp9:	.word Lv7
Lp10:	.word 0
Lp11:	.word 0
Lp13:	.word Lv5
Lp14:	.word _5LEAV
Lr2:			# WIDE
Ll4:
	copy ad1 sl dx
	jpl i Lp15
	.word 0
	lda Lp16
	sta i Lp17
	lda Lp18
	sta i Lp19
	lda i Lp17
	add i Lp19
	.word 0154760
	std i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	ldd i Lp20
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	lda i Lp17
	add i Lp19
	.word 0154760
	std i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	ldd i Lp20
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	saa 0
	add i Lp17
	add i Lp19
	.word 0154760
	std i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	ldd i Lp20
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	jpl i Lp26
Lp15:	.word _5ENTR
Lp16:	.word 30000
Lp17:	.word Lv6
Lp18:	.word 30000
Lp19:	.word Lv7
Lp20:	.word Lv8
Lp21:	.word Lt1
Lp22:	.word _5UTI4
Lp23:	.word _5ERET
Lp24:	.word Lt2
Lp25:	.word Lt3
Lp26:	.word _5LEAV
Lt1:
	.word 0x4931
	.word 0x3100
Lt2:
	.word 0x4931
	.word 0x3100
Lt3:
	.word 0x4931
	.word 0x3100
Lr3:			# NAMED
Ll9:
	copy ad1 sl dx
	jpl i Lp27
	.word 0
	saa 5
	sta i Lp28
	sta i Lp29
	saa 5
	sta i Lp30
	sta i Lp31
	lda i Lp32
	sat 5
	skp da eql st
	jmp Ll6
	saa 2
	sta i Lp32
Ll6:
Ll5:
	saa 2
	sta i Lp34
	sta i Lp35
	lda i Lp36
	sat 2
	skp da eql st
	jmp Ll8
	saa 3
	sta i Lp32
Ll8:
Ll7:
	saa 1
	sta i Lp34
	sta i Lp35
	saa 1
	sta i Lp36
	jpl i Lp38
Lp27:	.word _5ENTR
Lp28:	.word Lv1
Lp29:	.word Lv2
Lp30:	.word Lv3
Lp31:	.word Lv4
Lp32:	.word Lv5
Lp34:	.word Lv12
Lp35:	.word Lv13
Lp36:	.word Lv14
Lp38:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp39
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 5
	sta i Lp40
	saa 9
	sta i Lp41
	saa 3
	sta i Lp42
	lda Lp43
	sta i Lp44
	jpl i Lp45
	jpl i Lp46
	lda i Lp40
	ldx ,b -126
	sta ,x 6
	jpl i Lp47
	jpl i Lp46
	lda i Lp41
	ldx ,b -126
	sta ,x 6
	jpl i Lp47
	jpl i Lp46
	lda i Lp42
	ldx ,b -126
	sta ,x 6
	jpl i Lp47
	jpl i Lp46
	lda i Lp44
	ldx ,b -126
	sta ,x 6
	jpl i Lp47
	jpl i Lp46
	lda i Lp48
	ldx ,b -126
	sta ,x 6
	jpl i Lp47
	jpl i Lp46
	saa 2
	sta i Lp49
	saa 5
	sta i Lp48
	jpl i Lp50
	jpl i Lp46
	lda i Lp51
	ldx ,b -126
	sta ,x 6
	jpl i Lp47
	jpl i Lp46
	lda i Lp52
	ldx ,b -126
	sta ,x 6
	jpl i Lp47
	jpl i Lp46
	lda i Lp48
	ldx ,b -126
	sta ,x 6
	jpl i Lp47
	jpl i Lp46
	lda i Lp49
	sat 1
	skp da eql st
	jmp Ll11
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp47
	jpl i Lp46
Ll11:
Ll10:
	jpl i Lp54
	jpl i Lp46
	jpl i Lp55
Lp39:	.word _5INIT
Lp40:	.word Lv6
Lp41:	.word Lv7
Lp42:	.word Lv9
Lp43:	.word 200
Lp44:	.word Lv11
Lp45:	.word Lr1
Lp46:	.word _5ERET
Lp47:	.word Lr0
Lp48:	.word Lv5
Lp49:	.word Lv14
Lp50:	.word Lr3
Lp51:	.word Lv1
Lp52:	.word Lv4
Lp54:	.word Lr2
Lp55:	.word _5QUIT
